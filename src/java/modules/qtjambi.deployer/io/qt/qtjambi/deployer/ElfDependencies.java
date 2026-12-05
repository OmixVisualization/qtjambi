/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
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
** $END_LICENSE$

**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.qtjambi.deployer;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * Reads the DT_NEEDED entries (names of the required shared libraries) of an ELF shared library,
 * 32 and 64 bit, little and big endian. Used to select the Qt libraries an Android app needs.
 */
final class ElfDependencies {
	private static final int PT_LOAD = 1;
	private static final int PT_DYNAMIC = 2;
	private static final long DT_NULL = 0;
	private static final long DT_NEEDED = 1;
	private static final long DT_STRTAB = 5;

	private ElfDependencies() {}

	/**
	 * Names of the libraries the given ELF file needs, in the order of the dynamic section.
	 * @throws IllegalArgumentException if the data is not a valid ELF file
	 */
	static List<String> neededLibraries(byte[] data) {
		if(data.length<52 || data[0]!=0x7f || data[1]!='E' || data[2]!='L' || data[3]!='F')
			throw new IllegalArgumentException("Not an ELF file");
		boolean is64 = data[4]==2;
		if(!is64 && data[4]!=1)
			throw new IllegalArgumentException("Unknown ELF class "+data[4]);
		ByteBuffer buffer = ByteBuffer.wrap(data).order(data[5]==2 ? ByteOrder.BIG_ENDIAN : ByteOrder.LITTLE_ENDIAN);
		long phoff = is64 ? buffer.getLong(0x20) : Integer.toUnsignedLong(buffer.getInt(0x1C));
		int phentsize = Short.toUnsignedInt(buffer.getShort(is64 ? 0x36 : 0x2A));
		int phnum = Short.toUnsignedInt(buffer.getShort(is64 ? 0x38 : 0x2C));
		List<long[]> loads = new ArrayList<>(); // {vaddr, offset, filesz}
		long dynamicOffset = -1, dynamicSize = 0;
		for(int i=0; i<phnum; ++i) {
			int ph = checkedOffset(phoff + (long)i*phentsize, is64 ? 56 : 32, data.length);
			int type = buffer.getInt(ph);
			long offset, vaddr, filesz;
			if(is64) {
				offset = buffer.getLong(ph+8);
				vaddr = buffer.getLong(ph+16);
				filesz = buffer.getLong(ph+32);
			}else {
				offset = Integer.toUnsignedLong(buffer.getInt(ph+4));
				vaddr = Integer.toUnsignedLong(buffer.getInt(ph+8));
				filesz = Integer.toUnsignedLong(buffer.getInt(ph+16));
			}
			if(type==PT_LOAD) {
				loads.add(new long[] {vaddr, offset, filesz});
			}else if(type==PT_DYNAMIC) {
				dynamicOffset = offset;
				dynamicSize = filesz;
			}
		}
		List<String> result = new ArrayList<>();
		if(dynamicOffset<0)
			return result; // statically linked
		int entrySize = is64 ? 16 : 8;
		List<Long> neededOffsets = new ArrayList<>();
		long strtab = -1;
		for(long pos = dynamicOffset; pos + entrySize <= dynamicOffset + dynamicSize; pos += entrySize) {
			int entry = checkedOffset(pos, entrySize, data.length);
			long tag = is64 ? buffer.getLong(entry) : buffer.getInt(entry);
			long value = is64 ? buffer.getLong(entry+8) : Integer.toUnsignedLong(buffer.getInt(entry+4));
			if(tag==DT_NULL)
				break;
			if(tag==DT_NEEDED)
				neededOffsets.add(value);
			else if(tag==DT_STRTAB)
				strtab = value;
		}
		if(neededOffsets.isEmpty())
			return result;
		if(strtab<0)
			throw new IllegalArgumentException("ELF file without string table");
		long strtabOffset = -1;
		for(long[] load : loads) {
			if(strtab>=load[0] && strtab<load[0]+load[2]) {
				strtabOffset = strtab - load[0] + load[1];
				break;
			}
		}
		if(strtabOffset<0)
			throw new IllegalArgumentException("ELF string table outside of the loaded segments");
		for(long offset : neededOffsets) {
			int start = checkedOffset(strtabOffset + offset, 1, data.length);
			int end = start;
			while(end<data.length && data[end]!=0)
				++end;
			result.add(new String(data, start, end-start, StandardCharsets.UTF_8));
		}
		return result;
	}

	private static int checkedOffset(long offset, int size, int length) {
		if(offset<0 || offset+size>length)
			throw new IllegalArgumentException("Truncated ELF file");
		return (int)offset;
	}
}
