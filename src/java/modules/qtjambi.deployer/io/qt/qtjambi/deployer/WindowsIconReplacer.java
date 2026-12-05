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

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.logging.Level;
import java.util.logging.Logger;

/**
 * Replaces the application icon (first RT_GROUP_ICON resource and its RT_ICON images)
 * of a Windows PE executable by the images of an .ico file.
 * <p>
 * Pure Java, works on any host platform. All other resources (version, manifest, ...)
 * are preserved. The resource tree is rebuilt and written into the existing resource
 * section if it fits, otherwise into a new section appended to the image.
 */
final class WindowsIconReplacer {

	private static final int RT_ICON = 3;
	private static final int RT_GROUP_ICON = 14;
	private static final int IMAGE_DIRECTORY_ENTRY_RESOURCE = 2;
	private static final int IMAGE_DIRECTORY_ENTRY_SECURITY = 4;

	private WindowsIconReplacer() {}

	/** Resource identifier: either an Integer id or a String name. */
	private static final Comparator<Object> KEY_ORDER = (a, b) -> {
		if(a instanceof String) {
			if(b instanceof String)
				return ((String)a).toUpperCase().compareTo(((String)b).toUpperCase());
			return -1; // named entries precede id entries
		}
		if(b instanceof String)
			return 1;
		return Integer.compareUnsigned((Integer)a, (Integer)b);
	};

	private static final class Resource {
		final byte[] data;
		final int codePage;
		Resource(byte[] data, int codePage) {
			this.data = data;
			this.codePage = codePage;
		}
	}

	/** type -> name -> language -> resource */
	private static final class ResourceTree {
		int characteristics, timeDateStamp, version;
		final TreeMap<Object,TreeMap<Object,TreeMap<Object,Resource>>> types = new TreeMap<>(KEY_ORDER);
	}

	private static final class Section {
		int headerOffset, virtualSize, virtualAddress, sizeOfRawData, pointerToRawData;
	}

	private static final class PEImage {
		byte[] data;
		int peOffset, optOffset, numberOfSections, sectionTableOffset, dataDirOffset, numberOfRvaAndSizes;
		int sectionAlignment, fileAlignment, sizeOfHeaders;
		final List<Section> sections = new ArrayList<>();
	}

	static boolean isPE(byte[] data) {
		if(data.length<0x40 || data[0]!='M' || data[1]!='Z')
			return false;
		int pe = readLE32(data, 0x3c);
		return pe>0 && pe+24<=data.length && data[pe]=='P' && data[pe+1]=='E' && data[pe+2]==0 && data[pe+3]==0;
	}

	/**
	 * @param exe content of the executable
	 * @param ico content of the .ico file
	 * @return the new content of the executable
	 */
	static byte[] replaceIcon(byte[] exe, byte[] ico) {
		if(!isPE(exe))
			throw new IllegalArgumentException("Not a Windows PE executable.");
		List<byte[]> icoEntries = new ArrayList<>();
		List<byte[]> icoImages = new ArrayList<>();
		parseIco(ico, icoEntries, icoImages);

		PEImage pe = parsePE(exe);
		stripSignature(pe);
		int rsrcRVA = readLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8);
		int rsrcSize = readLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8 + 4);
		ResourceTree tree = new ResourceTree();
		if(rsrcRVA!=0 && rsrcSize!=0)
			parseResources(pe, rsrcRVA, tree);

		// replace the first group icon (the one shown by the Explorer) and the images it refers to
		TreeMap<Object,TreeMap<Object,Resource>> groups = tree.types.computeIfAbsent(RT_GROUP_ICON, k -> new TreeMap<>(KEY_ORDER));
		TreeMap<Object,TreeMap<Object,Resource>> icons = tree.types.computeIfAbsent(RT_ICON, k -> new TreeMap<>(KEY_ORDER));
		Object groupName = groups.isEmpty() ? Integer.valueOf(1) : groups.firstKey();
		Object language = Integer.valueOf(0);
		TreeMap<Object,Resource> oldGroup = groups.get(groupName);
		if(oldGroup!=null && !oldGroup.isEmpty()) {
			language = oldGroup.firstKey();
			for(Resource r : oldGroup.values()) {
				for(int id : groupIconIds(r.data)) {
					icons.remove(id);
				}
			}
		}
		Set<Integer> usedIds = new HashSet<>();
		for(Object key : icons.keySet()) {
			if(key instanceof Integer)
				usedIds.add((Integer)key);
		}
		ByteArrayOutputStream group = new ByteArrayOutputStream();
		writeLE16(group, 0);
		writeLE16(group, 1);
		writeLE16(group, icoEntries.size());
		int nextId = 1;
		for (int i = 0; i < icoEntries.size(); i++) {
			while(usedIds.contains(nextId))
				++nextId;
			int id = nextId++;
			TreeMap<Object,Resource> langs = new TreeMap<>(KEY_ORDER);
			langs.put(language, new Resource(icoImages.get(i), 0));
			icons.put(id, langs);
			// GRPICONDIRENTRY: the first 12 bytes of ICONDIRENTRY followed by the resource id
			group.write(icoEntries.get(i), 0, 12);
			writeLE16(group, id);
		}
		TreeMap<Object,Resource> newGroup = new TreeMap<>(KEY_ORDER);
		newGroup.put(language, new Resource(group.toByteArray(), 0));
		groups.put(groupName, newGroup);

		writeResources(pe, tree, rsrcRVA);
		updateChecksum(pe);
		return pe.data;
	}

	private static void parseIco(byte[] ico, List<byte[]> entries, List<byte[]> images) {
		if(ico.length<6 || readLE16(ico, 0)!=0 || readLE16(ico, 2)!=1)
			throw new IllegalArgumentException("Not an .ico file.");
		int count = readLE16(ico, 4);
		if(count==0 || 6+count*16>ico.length)
			throw new IllegalArgumentException("Corrupt .ico file.");
		for (int i = 0; i < count; i++) {
			int e = 6+i*16;
			int size = readLE32(ico, e+8);
			int offset = readLE32(ico, e+12);
			if(size<=0 || offset<0 || (long)offset+size>ico.length)
				throw new IllegalArgumentException("Corrupt .ico file: image "+i+" exceeds file size.");
			entries.add(Arrays.copyOfRange(ico, e, e+16));
			images.add(Arrays.copyOfRange(ico, offset, offset+size));
		}
	}

	private static List<Integer> groupIconIds(byte[] group) {
		List<Integer> ids = new ArrayList<>();
		if(group.length>=6) {
			int count = readLE16(group, 4);
			for (int i = 0; i < count && 6+i*14+14<=group.length; i++) {
				ids.add(readLE16(group, 6+i*14+12));
			}
		}
		return ids;
	}

	private static PEImage parsePE(byte[] data) {
		PEImage pe = new PEImage();
		pe.data = data;
		pe.peOffset = readLE32(data, 0x3c);
		pe.numberOfSections = readLE16(data, pe.peOffset+6);
		int sizeOfOptionalHeader = readLE16(data, pe.peOffset+20);
		pe.optOffset = pe.peOffset+24;
		int magic = readLE16(data, pe.optOffset);
		if(magic==0x10b) {
			pe.numberOfRvaAndSizes = readLE32(data, pe.optOffset+92);
			pe.dataDirOffset = pe.optOffset+96;
		}else if(magic==0x20b) {
			pe.numberOfRvaAndSizes = readLE32(data, pe.optOffset+108);
			pe.dataDirOffset = pe.optOffset+112;
		}else {
			throw new IllegalArgumentException("Unsupported PE optional header magic 0x"+Integer.toHexString(magic));
		}
		if(pe.numberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_SECURITY)
			throw new IllegalArgumentException("PE image without resource directory entry.");
		pe.sectionAlignment = readLE32(data, pe.optOffset+32);
		pe.fileAlignment = readLE32(data, pe.optOffset+36);
		pe.sizeOfHeaders = readLE32(data, pe.optOffset+60);
		pe.sectionTableOffset = pe.optOffset+sizeOfOptionalHeader;
		if(pe.sectionTableOffset+pe.numberOfSections*40>data.length)
			throw new IllegalArgumentException("Corrupt PE section table.");
		for (int i = 0; i < pe.numberOfSections; i++) {
			Section s = new Section();
			s.headerOffset = pe.sectionTableOffset+i*40;
			s.virtualSize = readLE32(data, s.headerOffset+8);
			s.virtualAddress = readLE32(data, s.headerOffset+12);
			s.sizeOfRawData = readLE32(data, s.headerOffset+16);
			s.pointerToRawData = readLE32(data, s.headerOffset+20);
			pe.sections.add(s);
		}
		return pe;
	}

	/** Any Authenticode signature becomes invalid by the modification; remove it. */
	private static void stripSignature(PEImage pe) {
		int certOffset = readLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_SECURITY*8);
		int certSize = readLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_SECURITY*8 + 4);
		if(certOffset!=0 && certSize!=0) {
			Logger.getLogger("io.qt").log(Level.WARNING, "Removing Authenticode signature of launcher executable. Please sign the generated executable again.");
			writeLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_SECURITY*8, 0);
			writeLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_SECURITY*8 + 4, 0);
			if((long)certOffset+certSize>=pe.data.length && certOffset<=pe.data.length)
				pe.data = Arrays.copyOf(pe.data, certOffset);
		}
	}

	private static int rvaToOffset(PEImage pe, int rva, int size) {
		for(Section s : pe.sections) {
			int extent = Math.max(s.virtualSize, s.sizeOfRawData);
			if(Integer.compareUnsigned(rva, s.virtualAddress)>=0 && (long)rva+size<=(long)s.virtualAddress+extent) {
				long offset = (long)s.pointerToRawData + (rva - s.virtualAddress);
				if(offset+size>pe.data.length || rva-s.virtualAddress+size>s.sizeOfRawData)
					throw new IllegalArgumentException("Resource data at RVA 0x"+Integer.toHexString(rva)+" is not backed by file data.");
				return (int)offset;
			}
		}
		throw new IllegalArgumentException("RVA 0x"+Integer.toHexString(rva)+" is not inside any section.");
	}

	private static void parseResources(PEImage pe, int rsrcRVA, ResourceTree tree) {
		byte[] d = pe.data;
		int base = rvaToOffset(pe, rsrcRVA, 16);
		tree.characteristics = readLE32(d, base);
		tree.timeDateStamp = readLE32(d, base+4);
		tree.version = readLE32(d, base+8);
		for(int[] typeEntry : directoryEntries(d, base, base)) {
			Object type = entryKey(d, base, typeEntry[0]);
			if((typeEntry[1] & 0x80000000)==0)
				throw new IllegalArgumentException("Unsupported resource tree layout (data at type level).");
			int nameDir = base + (typeEntry[1] & 0x7fffffff);
			TreeMap<Object,TreeMap<Object,Resource>> names = new TreeMap<>(KEY_ORDER);
			for(int[] nameEntry : directoryEntries(d, base, nameDir)) {
				Object name = entryKey(d, base, nameEntry[0]);
				if((nameEntry[1] & 0x80000000)==0)
					throw new IllegalArgumentException("Unsupported resource tree layout (data at name level).");
				int langDir = base + (nameEntry[1] & 0x7fffffff);
				TreeMap<Object,Resource> langs = new TreeMap<>(KEY_ORDER);
				for(int[] langEntry : directoryEntries(d, base, langDir)) {
					Object lang = entryKey(d, base, langEntry[0]);
					if((langEntry[1] & 0x80000000)!=0)
						throw new IllegalArgumentException("Unsupported resource tree layout (more than three levels).");
					int dataEntry = base + langEntry[1];
					if(dataEntry+16>d.length)
						throw new IllegalArgumentException("Corrupt resource data entry.");
					int dataRVA = readLE32(d, dataEntry);
					int dataSize = readLE32(d, dataEntry+4);
					int codePage = readLE32(d, dataEntry+8);
					int offset = dataSize==0 ? 0 : rvaToOffset(pe, dataRVA, dataSize);
					langs.put(lang, new Resource(Arrays.copyOfRange(d, offset, offset+dataSize), codePage));
				}
				names.put(name, langs);
			}
			tree.types.put(type, names);
		}
	}

	private static List<int[]> directoryEntries(byte[] d, int base, int dir) {
		if(dir+16>d.length)
			throw new IllegalArgumentException("Corrupt resource directory.");
		int count = readLE16(d, dir+12) + readLE16(d, dir+14);
		if(dir+16+count*8>d.length)
			throw new IllegalArgumentException("Corrupt resource directory.");
		List<int[]> entries = new ArrayList<>();
		for (int i = 0; i < count; i++) {
			entries.add(new int[] {readLE32(d, dir+16+i*8), readLE32(d, dir+16+i*8+4)});
		}
		return entries;
	}

	private static Object entryKey(byte[] d, int base, int name) {
		if((name & 0x80000000)!=0) {
			int offset = base + (name & 0x7fffffff);
			int length = readLE16(d, offset);
			if(offset+2+length*2>d.length)
				throw new IllegalArgumentException("Corrupt resource name.");
			return new String(d, offset+2, length*2, StandardCharsets.UTF_16LE);
		}
		return Integer.valueOf(name & 0xffff);
	}

	/** Serializes the tree for the given section RVA. */
	private static byte[] serialize(ResourceTree tree, int sectionRVA) {
		// layout: directories (all levels), name strings, data entries, data
		int dirSize = 0;
		int stringSize = 0;
		int dataEntryCount = 0;
		Set<String> names = new java.util.LinkedHashSet<>();
		dirSize += 16 + tree.types.size()*8;
		for(Map.Entry<Object,TreeMap<Object,TreeMap<Object,Resource>>> t : tree.types.entrySet()) {
			if(t.getKey() instanceof String) names.add((String)t.getKey());
			dirSize += 16 + t.getValue().size()*8;
			for(Map.Entry<Object,TreeMap<Object,Resource>> n : t.getValue().entrySet()) {
				if(n.getKey() instanceof String) names.add((String)n.getKey());
				dirSize += 16 + n.getValue().size()*8;
				for(Object l : n.getValue().keySet()) {
					if(l instanceof String) names.add((String)l);
					++dataEntryCount;
				}
			}
		}
		Map<String,Integer> nameOffsets = new java.util.HashMap<>();
		for(String name : names) {
			nameOffsets.put(name, dirSize + stringSize);
			stringSize += 2 + name.length()*2;
		}
		int dataEntriesOffset = align(dirSize + stringSize, 8);
		int dataOffset = align(dataEntriesOffset + dataEntryCount*16, 8);
		int total = dataOffset;
		for(TreeMap<Object,TreeMap<Object,Resource>> t : tree.types.values())
			for(TreeMap<Object,Resource> n : t.values())
				for(Resource r : n.values())
					total = align(total + r.data.length, 8);
		byte[] out = new byte[total];
		for(Map.Entry<String,Integer> e : nameOffsets.entrySet()) {
			String name = e.getKey();
			writeLE16(out, e.getValue(), name.length());
			byte[] chars = name.getBytes(StandardCharsets.UTF_16LE);
			System.arraycopy(chars, 0, out, e.getValue()+2, chars.length);
		}
		// directories are written breadth first: root, all name directories, all language directories
		int nameDirsStart = 16 + tree.types.size()*8;
		int langDirsStart = nameDirsStart;
		for(TreeMap<Object,TreeMap<Object,Resource>> t : tree.types.values())
			langDirsStart += 16 + t.size()*8;
		int nameDirPos = nameDirsStart;
		int langDirPos = langDirsStart;
		int dataEntryPos = dataEntriesOffset;
		int dataPos = dataOffset;
		writeDirectoryHeader(out, 0, tree, tree.types.keySet());
		int typeIndex = 0;
		for(Map.Entry<Object,TreeMap<Object,TreeMap<Object,Resource>>> t : tree.types.entrySet()) {
			writeEntry(out, 16+typeIndex*8, t.getKey(), nameOffsets, nameDirPos | 0x80000000);
			writeDirectoryHeader(out, nameDirPos, tree, t.getValue().keySet());
			int nameIndex = 0;
			for(Map.Entry<Object,TreeMap<Object,Resource>> n : t.getValue().entrySet()) {
				writeEntry(out, nameDirPos+16+nameIndex*8, n.getKey(), nameOffsets, langDirPos | 0x80000000);
				writeDirectoryHeader(out, langDirPos, tree, n.getValue().keySet());
				int langIndex = 0;
				for(Map.Entry<Object,Resource> l : n.getValue().entrySet()) {
					writeEntry(out, langDirPos+16+langIndex*8, l.getKey(), nameOffsets, dataEntryPos);
					Resource r = l.getValue();
					writeLE32(out, dataEntryPos, sectionRVA + dataPos);
					writeLE32(out, dataEntryPos+4, r.data.length);
					writeLE32(out, dataEntryPos+8, r.codePage);
					System.arraycopy(r.data, 0, out, dataPos, r.data.length);
					dataEntryPos += 16;
					dataPos = align(dataPos + r.data.length, 8);
					++langIndex;
				}
				langDirPos += 16 + n.getValue().size()*8;
				++nameIndex;
			}
			nameDirPos += 16 + t.getValue().size()*8;
			++typeIndex;
		}
		return out;
	}

	private static void writeDirectoryHeader(byte[] out, int pos, ResourceTree tree, Set<Object> keys) {
		int named = 0;
		for(Object k : keys)
			if(k instanceof String) ++named;
		writeLE32(out, pos, tree.characteristics);
		writeLE32(out, pos+4, tree.timeDateStamp);
		writeLE32(out, pos+8, tree.version);
		writeLE16(out, pos+12, named);
		writeLE16(out, pos+14, keys.size()-named);
	}

	private static void writeEntry(byte[] out, int pos, Object key, Map<String,Integer> nameOffsets, int offsetToData) {
		if(key instanceof String) {
			writeLE32(out, pos, nameOffsets.get(key) | 0x80000000);
		}else {
			writeLE32(out, pos, (Integer)key);
		}
		writeLE32(out, pos+4, offsetToData);
	}

	private static void writeResources(PEImage pe, ResourceTree tree, int oldRsrcRVA) {
		Section rsrc = null;
		if(oldRsrcRVA!=0) {
			for(Section s : pe.sections) {
				if(s.virtualAddress==oldRsrcRVA) {
					rsrc = s;
					break;
				}
			}
		}
		if(rsrc!=null) {
			// try to reuse the existing section
			long nextVA = Long.MAX_VALUE;
			for(Section s : pe.sections) {
				if(Integer.toUnsignedLong(s.virtualAddress)>Integer.toUnsignedLong(rsrc.virtualAddress))
					nextVA = Math.min(nextVA, Integer.toUnsignedLong(s.virtualAddress));
			}
			byte[] blob = serialize(tree, rsrc.virtualAddress);
			long capacity = Math.min(rsrc.sizeOfRawData, nextVA - Integer.toUnsignedLong(rsrc.virtualAddress));
			if(blob.length<=capacity && rsrc.pointerToRawData+rsrc.sizeOfRawData<=pe.data.length) {
				Arrays.fill(pe.data, rsrc.pointerToRawData, rsrc.pointerToRawData+rsrc.sizeOfRawData, (byte)0);
				System.arraycopy(blob, 0, pe.data, rsrc.pointerToRawData, blob.length);
				// never shrink VirtualSize: the loader requires the sections to be contiguous in memory
				writeLE32(pe.data, rsrc.headerOffset+8, Math.max(rsrc.virtualSize, blob.length));
				int sizeOfImage = align(rsrc.virtualAddress + blob.length, pe.sectionAlignment);
				if(Integer.compareUnsigned(sizeOfImage, readLE32(pe.data, pe.optOffset+56))>0)
					writeLE32(pe.data, pe.optOffset+56, sizeOfImage);
				writeLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8, rsrc.virtualAddress);
				writeLE32(pe.data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8 + 4, blob.length);
				return;
			}
		}
		// append a new section
		int newHeader = pe.sectionTableOffset + pe.numberOfSections*40;
		int firstRaw = Integer.MAX_VALUE;
		for(Section s : pe.sections) {
			if(s.sizeOfRawData>0 && s.pointerToRawData>0)
				firstRaw = Math.min(firstRaw, s.pointerToRawData);
		}
		if(newHeader+40>pe.sizeOfHeaders || newHeader+40>firstRaw)
			throw new IllegalArgumentException("No space for an additional section header in the PE image.");
		for (int i = newHeader; i < newHeader+40; i++) {
			if(pe.data[i]!=0)
				throw new IllegalArgumentException("No space for an additional section header in the PE image.");
		}
		long imageEnd = 0;
		for(Section s : pe.sections) {
			imageEnd = Math.max(imageEnd, Integer.toUnsignedLong(s.virtualAddress) + Math.max(s.virtualSize, s.sizeOfRawData));
		}
		int va = align((int)imageEnd, pe.sectionAlignment);
		byte[] blob = serialize(tree, va);
		int rawSize = align(blob.length, pe.fileAlignment);
		int rawPointer = align(pe.data.length, pe.fileAlignment);
		byte[] data = Arrays.copyOf(pe.data, rawPointer + rawSize);
		System.arraycopy(blob, 0, data, rawPointer, blob.length);
		byte[] name = {'.', 'r', 's', 'r', 'c', 0, 0, 0};
		if(rsrc!=null) {
			// rename the abandoned section
			byte[] oldName = {'.', 'r', 's', 'r', 'c', '_', 'o', 0};
			System.arraycopy(oldName, 0, data, rsrc.headerOffset, 8);
		}
		System.arraycopy(name, 0, data, newHeader, 8);
		writeLE32(data, newHeader+8, blob.length);
		writeLE32(data, newHeader+12, va);
		writeLE32(data, newHeader+16, rawSize);
		writeLE32(data, newHeader+20, rawPointer);
		writeLE32(data, newHeader+36, 0x40000040); // IMAGE_SCN_CNT_INITIALIZED_DATA | IMAGE_SCN_MEM_READ
		writeLE16(data, pe.peOffset+6, pe.numberOfSections+1);
		writeLE32(data, pe.optOffset+8, readLE32(data, pe.optOffset+8) + rawSize); // SizeOfInitializedData
		writeLE32(data, pe.optOffset+56, align(va + blob.length, pe.sectionAlignment)); // SizeOfImage
		writeLE32(data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8, va);
		writeLE32(data, pe.dataDirOffset + IMAGE_DIRECTORY_ENTRY_RESOURCE*8 + 4, blob.length);
		pe.data = data;
	}

	/** Recomputes the PE checksum if the image carries one. */
	private static void updateChecksum(PEImage pe) {
		int checksumOffset = pe.optOffset+64;
		if(readLE32(pe.data, checksumOffset)==0)
			return;
		writeLE32(pe.data, checksumOffset, 0);
		long sum = 0;
		byte[] d = pe.data;
		for (int i = 0; i < d.length; i += 2) {
			int word = (d[i] & 0xff) | (i+1<d.length ? (d[i+1] & 0xff) << 8 : 0);
			sum += word;
			sum = (sum & 0xffff) + (sum >>> 16);
		}
		sum = (sum & 0xffff) + (sum >>> 16);
		writeLE32(d, checksumOffset, (int)(sum + d.length));
	}

	private static int align(int value, int alignment) {
		if(alignment<=1)
			return value;
		return (value + alignment - 1) / alignment * alignment;
	}

	private static int readLE16(byte[] d, int o) {
		return (d[o] & 0xff) | ((d[o+1] & 0xff) << 8);
	}

	private static int readLE32(byte[] d, int o) {
		return (d[o] & 0xff) | ((d[o+1] & 0xff) << 8) | ((d[o+2] & 0xff) << 16) | ((d[o+3] & 0xff) << 24);
	}

	private static void writeLE16(byte[] d, int o, int v) {
		d[o] = (byte)v;
		d[o+1] = (byte)(v >>> 8);
	}

	private static void writeLE32(byte[] d, int o, int v) {
		d[o] = (byte)v;
		d[o+1] = (byte)(v >>> 8);
		d[o+2] = (byte)(v >>> 16);
		d[o+3] = (byte)(v >>> 24);
	}

	private static void writeLE16(ByteArrayOutputStream out, int v) {
		out.write(v & 0xff);
		out.write((v >>> 8) & 0xff);
	}
}
