/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

package io.qt.tools.ant;

import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

/**
 * Minimal tar (ustar with PAX headers for long paths) to transfer files to and from a remote
 * <code>tar</code> through ssh, when no rsync is available.
 */
final class TarStream {
	private static final int BLOCK = 512;

	private TarStream() {}

	// ------------------------------------------------------------------ writing

	/** Writes a regular file entry (path relative, '/' separated) with mode and modification time. */
	static void writeFile(OutputStream out, String path, File file) throws IOException {
		long size = file.length();
		long mtime = file.lastModified()/1000;
		int mode = file.canExecute() ? 0755 : 0644;
		byte[] name = path.getBytes(StandardCharsets.UTF_8);
		if(name.length>100 || !isAscii(path)) {
			// PAX extended header carrying the full path
			byte[] record = paxRecord("path", path);
			out.write(header("././@PaxHeader", record.length, mtime, 0644, 'x'));
			out.write(record);
			pad(out, record.length);
			path = asciiTail(path);
		}
		out.write(header(path, size, mtime, mode, '0'));
		try(InputStream in = Files.newInputStream(file.toPath())){
			byte[] buffer = new byte[1<<16];
			long written = 0;
			int n;
			while((n = in.read(buffer))>0) {
				out.write(buffer, 0, n);
				written += n;
			}
			if(written!=size)
				throw new IOException("File changed while archiving: " + file);
		}
		pad(out, size);
	}

	/** Writes a regular file entry with the given content (path relative, '/' separated). */
	static void writeData(OutputStream out, String path, byte[] data) throws IOException {
		long mtime = System.currentTimeMillis()/1000;
		if(path.getBytes(StandardCharsets.UTF_8).length>100 || !isAscii(path)) {
			byte[] record = paxRecord("path", path);
			out.write(header("././@PaxHeader", record.length, mtime, 0644, 'x'));
			out.write(record);
			pad(out, record.length);
			path = asciiTail(path);
		}
		out.write(header(path, data.length, mtime, 0644, '0'));
		out.write(data);
		pad(out, data.length);
	}

	/** End of archive: two zero blocks. */
	static void finish(OutputStream out) throws IOException {
		out.write(new byte[BLOCK*2]);
		out.flush();
	}

	private static boolean isAscii(String text) {
		for(int i=0; i<text.length(); ++i) {
			if(text.charAt(i)>127)
				return false;
		}
		return true;
	}

	/** Short ASCII replacement name (the PAX path takes precedence). */
	private static String asciiTail(String path) {
		String name = path.substring(path.lastIndexOf('/')+1).replaceAll("[^\\x20-\\x7e]", "_");
		return name.length()>100 ? name.substring(name.length()-100) : name;
	}

	/** PAX record "<length> <key>=<value>\n", the length including itself. */
	private static byte[] paxRecord(String key, String value) {
		byte[] content = (" " + key + "=" + value + "\n").getBytes(StandardCharsets.UTF_8);
		int length = content.length;
		int digits = Integer.toString(length).length();
		while(Integer.toString(length + digits).length()!=digits)
			++digits;
		return ((length + digits) + new String(content, StandardCharsets.UTF_8)).getBytes(StandardCharsets.UTF_8);
	}

	private static byte[] header(String name, long size, long mtime, int mode, char type) {
		byte[] header = new byte[BLOCK];
		put(header, 0, 100, name.getBytes(StandardCharsets.UTF_8));
		putOctal(header, 100, 8, mode);
		putOctal(header, 108, 8, 0);
		putOctal(header, 116, 8, 0);
		putOctal(header, 124, 12, size);
		putOctal(header, 136, 12, mtime);
		for(int i=148; i<156; ++i)
			header[i] = ' ';
		header[156] = (byte)type;
		put(header, 257, 6, "ustar\0".getBytes(StandardCharsets.US_ASCII));
		put(header, 263, 2, "00".getBytes(StandardCharsets.US_ASCII));
		long checksum = 0;
		for(byte b : header)
			checksum += b & 0xff;
		putOctal(header, 148, 7, checksum);
		header[155] = ' ';
		return header;
	}

	private static void put(byte[] header, int offset, int length, byte[] value) {
		System.arraycopy(value, 0, header, offset, Math.min(length, value.length));
	}

	private static void putOctal(byte[] header, int offset, int length, long value) {
		String octal = Long.toOctalString(value);
		while(octal.length()<length-1)
			octal = "0" + octal;
		put(header, offset, length-1, octal.getBytes(StandardCharsets.US_ASCII));
		header[offset+length-1] = 0;
	}

	private static void pad(OutputStream out, long size) throws IOException {
		int rest = (int)(size % BLOCK);
		if(rest!=0)
			out.write(new byte[BLOCK-rest]);
	}

	// ------------------------------------------------------------------ reading

	/** Receives the regular files of a tar stream. */
	interface FileHandler {
		/** @return the file to write the entry to, or null to skip it */
		File target(String path);
	}

	/** Extracts the regular files of a tar stream (ustar, PAX and GNU long names), keeping modification times. */
	static int extract(InputStream in, FileHandler handler) throws IOException {
		byte[] header = new byte[BLOCK];
		String longName = null;
		Long paxMtime = null;
		int count = 0;
		while(true) {
			readFully(in, header);
			if(isZero(header))
				return count;
			String name = string(header, 0, 100);
			String prefix = string(header, 345, 155);
			if(!prefix.isEmpty() && header[257]=='u')
				name = prefix + "/" + name;
			long size = octal(header, 124, 12);
			long mtime = octal(header, 136, 12);
			int mode = (int)octal(header, 100, 8);
			char type = (char)header[156];
			if(type=='x' || type=='g') {
				byte[] data = readData(in, size);
				if(type=='x') {
					// records "<length> <key>=<value>\n", length in bytes including itself
					int pos = 0;
					while(pos<data.length) {
						int space = pos;
						while(space<data.length && data[space]!=' ')
							++space;
						if(space>=data.length)
							break;
						int end = pos + Integer.parseInt(new String(data, pos, space-pos, StandardCharsets.US_ASCII));
						if(end>data.length || end<=space+1)
							break;
						String entry = new String(data, space+1, end-1-(space+1), StandardCharsets.UTF_8);
						int eq = entry.indexOf('=');
						if(eq>0) {
							String key = entry.substring(0, eq);
							String value = entry.substring(eq+1);
							if(key.equals("path"))
								longName = value;
							else if(key.equals("mtime"))
								paxMtime = (long)Double.parseDouble(value);
						}
						pos = end;
					}
				}
				continue;
			}
			if(type=='L') { // GNU long name
				longName = new String(readData(in, size), StandardCharsets.UTF_8).replace("\0", "");
				continue;
			}
			if(longName!=null) {
				name = longName;
				longName = null;
			}
			if(paxMtime!=null) {
				mtime = paxMtime;
				paxMtime = null;
			}
			if(name.startsWith("./"))
				name = name.substring(2);
			if(type=='0' || type==0) {
				File file = handler.target(name);
				if(file!=null) {
					file.getParentFile().mkdirs();
					File tmp = new File(file.getParentFile(), file.getName() + ".part");
					try {
						try(OutputStream out = Files.newOutputStream(tmp.toPath())){
							copy(in, out, size);
						}
						skip(in, padding(size));
						Files.move(tmp.toPath(), file.toPath(), StandardCopyOption.REPLACE_EXISTING);
					} catch (IOException | RuntimeException e) {
						// no half-received file left behind (the target keeps its previous content)
						Files.deleteIfExists(tmp.toPath());
						throw e;
					}
					file.setLastModified(mtime*1000);
					if((mode & 0100)!=0)
						file.setExecutable(true);
					++count;
				}else {
					skip(in, size + padding(size));
				}
			}else {
				skip(in, size + padding(size));
			}
		}
	}

	private static long padding(long size) {
		long rest = size % BLOCK;
		return rest==0 ? 0 : BLOCK-rest;
	}

	private static byte[] readData(InputStream in, long size) throws IOException {
		byte[] data = new byte[(int)size];
		readFully(in, data);
		skip(in, padding(size));
		return data;
	}

	private static void readFully(InputStream in, byte[] buffer) throws IOException {
		int offset = 0;
		while(offset<buffer.length) {
			int n = in.read(buffer, offset, buffer.length-offset);
			if(n<0)
				throw new EOFException("Unexpected end of tar stream");
			offset += n;
		}
	}

	private static void copy(InputStream in, OutputStream out, long size) throws IOException {
		byte[] buffer = new byte[1<<16];
		while(size>0) {
			int n = in.read(buffer, 0, (int)Math.min(buffer.length, size));
			if(n<0)
				throw new EOFException("Unexpected end of tar stream");
			out.write(buffer, 0, n);
			size -= n;
		}
	}

	private static void skip(InputStream in, long size) throws IOException {
		byte[] buffer = new byte[8192];
		while(size>0) {
			int n = in.read(buffer, 0, (int)Math.min(buffer.length, size));
			if(n<0)
				throw new EOFException("Unexpected end of tar stream");
			size -= n;
		}
	}

	private static boolean isZero(byte[] block) {
		for(byte b : block) {
			if(b!=0)
				return false;
		}
		return true;
	}

	private static String string(byte[] header, int offset, int length) {
		int end = offset;
		while(end<offset+length && header[end]!=0)
			++end;
		return new String(header, offset, end-offset, StandardCharsets.UTF_8);
	}

	private static long octal(byte[] header, int offset, int length) {
		if((header[offset] & 0x80)!=0) { // base-256 encoding for large values
			long value = header[offset] & 0x7f;
			for(int i=1; i<length; ++i)
				value = (value<<8) | (header[offset+i] & 0xff);
			return value;
		}
		String text = string(header, offset, length).trim();
		return text.isEmpty() ? 0 : Long.parseLong(text, 8);
	}
}
