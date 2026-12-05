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

import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

/**
 * Recomputes the page hashes of the embedded code signature of a Mach-O file
 * (thin or universal/fat) after its content has been modified in place.
 * <p>
 * This keeps an ad-hoc signature (as produced by the Apple linker or by
 * {@code codesign -s -}) valid without needing {@code codesign}, so it works
 * on any host platform. Signatures made with a real identity (CMS blob) cannot
 * be repaired this way because the CMS signature covers the CodeDirectory hash;
 * such files must be re-signed with {@code codesign} on macOS.
 */
final class MachOCodeSignature {

	private static final int MH_MAGIC = 0xfeedface;
	private static final int MH_MAGIC_64 = 0xfeedfacf;
	private static final int FAT_MAGIC = 0xcafebabe;
	private static final int FAT_MAGIC_64 = 0xcafebabf;
	private static final int LC_CODE_SIGNATURE = 0x1d;

	private static final int CSMAGIC_EMBEDDED_SIGNATURE = 0xfade0cc0;
	private static final int CSMAGIC_CODEDIRECTORY = 0xfade0c02;
	private static final int CSMAGIC_BLOBWRAPPER = 0xfade0b01;
	private static final int CSSLOT_SIGNATURESLOT = 0x10000;
	private static final int CS_ADHOC = 0x2;
	private static final int CS_SUPPORTSSCATTER = 0x20100;

	private static final int CS_HASHTYPE_SHA1 = 1;
	private static final int CS_HASHTYPE_SHA256 = 2;
	private static final int CS_HASHTYPE_SHA256_TRUNCATED = 3;
	private static final int CS_HASHTYPE_SHA384 = 4;

	/** Result of {@link #updatePageHashes(byte[])}. */
	enum Result {
		/** Not a Mach-O file. */
		NotMachO,
		/** Mach-O file without code signature: nothing to do. */
		Unsigned,
		/** All code directories have been rehashed and are valid again. */
		Updated,
		/** Rehashed, but the file carries a CMS signature which is now invalid: re-sign with codesign. */
		UpdatedNeedsResign
	}

	private MachOCodeSignature() {}

	static boolean isMachO(byte[] data) {
		if(data.length<8)
			return false;
		int be = readBE32(data, 0);
		int le = readLE32(data, 0);
		if(le==MH_MAGIC || le==MH_MAGIC_64)
			return true;
		if(be==FAT_MAGIC || be==FAT_MAGIC_64) {
			// Java class files share 0xcafebabe; distinguish by a plausible architecture count
			int nfat = readBE32(data, 4);
			return nfat>0 && nfat<32;
		}
		return false;
	}

	/**
	 * Rewrites all code slot hashes of all code directories in all slices of the given Mach-O file data.
	 */
	static Result updatePageHashes(byte[] data) {
		if(!isMachO(data))
			return Result.NotMachO;
		int magic = readBE32(data, 0);
		if(magic==FAT_MAGIC || magic==FAT_MAGIC_64) {
			boolean is64 = magic==FAT_MAGIC_64;
			int nfat = readBE32(data, 4);
			Result result = Result.Unsigned;
			for (int i = 0; i < nfat; i++) {
				long offset, size;
				if(is64) {
					int entry = 8 + i*32;
					offset = readBE64(data, entry+8);
					size = readBE64(data, entry+16);
				}else {
					int entry = 8 + i*20;
					offset = Integer.toUnsignedLong(readBE32(data, entry+8));
					size = Integer.toUnsignedLong(readBE32(data, entry+12));
				}
				if(offset+size>data.length)
					throw new IllegalArgumentException("Corrupt universal binary: slice "+i+" exceeds file size.");
				result = combine(result, updateSlice(data, (int)offset, (int)size));
			}
			return result;
		}else {
			return updateSlice(data, 0, data.length);
		}
	}

	private static Result combine(Result a, Result b) {
		return a.ordinal()>=b.ordinal() ? a : b;
	}

	private static Result updateSlice(byte[] data, int sliceOffset, int sliceSize) {
		int magic = readLE32(data, sliceOffset);
		int headerSize;
		if(magic==MH_MAGIC_64) {
			headerSize = 32;
		}else if(magic==MH_MAGIC) {
			headerSize = 28;
		}else {
			throw new IllegalArgumentException("Unsupported Mach-O slice magic 0x"+Integer.toHexString(magic)+" at offset "+sliceOffset);
		}
		int ncmds = readLE32(data, sliceOffset+16);
		int cmdOffset = sliceOffset+headerSize;
		for (int i = 0; i < ncmds; i++) {
			int cmd = readLE32(data, cmdOffset);
			int cmdsize = readLE32(data, cmdOffset+4);
			if(cmdsize<8 || cmdOffset+cmdsize>sliceOffset+sliceSize)
				throw new IllegalArgumentException("Corrupt Mach-O load command at offset "+cmdOffset);
			if(cmd==LC_CODE_SIGNATURE) {
				int dataoff = readLE32(data, cmdOffset+8);
				int datasize = readLE32(data, cmdOffset+12);
				if(dataoff<0 || datasize<12 || (long)dataoff+datasize>sliceSize)
					throw new IllegalArgumentException("Corrupt LC_CODE_SIGNATURE in slice at offset "+sliceOffset);
				return updateSuperBlob(data, sliceOffset, sliceOffset+dataoff, datasize);
			}
			cmdOffset += cmdsize;
		}
		return Result.Unsigned;
	}

	private static Result updateSuperBlob(byte[] data, int sliceOffset, int blobOffset, int blobSize) {
		if(readBE32(data, blobOffset)!=CSMAGIC_EMBEDDED_SIGNATURE)
			throw new IllegalArgumentException("Unexpected code signature magic at offset "+blobOffset);
		int count = readBE32(data, blobOffset+8);
		boolean hasCMS = false;
		boolean allAdhoc = true;
		boolean anyCD = false;
		for (int i = 0; i < count; i++) {
			int type = readBE32(data, blobOffset+12+i*8);
			int offset = readBE32(data, blobOffset+12+i*8+4);
			if(offset<0 || offset+8>blobSize)
				throw new IllegalArgumentException("Corrupt code signature index entry "+i);
			int subBlob = blobOffset+offset;
			int subMagic = readBE32(data, subBlob);
			if(subMagic==CSMAGIC_CODEDIRECTORY) {
				anyCD = true;
				if((updateCodeDirectory(data, sliceOffset, subBlob) & CS_ADHOC)==0)
					allAdhoc = false;
			}else if(type==CSSLOT_SIGNATURESLOT && subMagic==CSMAGIC_BLOBWRAPPER) {
				// an ad-hoc signature may contain an empty wrapper (length 8)
				if(readBE32(data, subBlob+4)>8)
					hasCMS = true;
			}
		}
		if(!anyCD)
			return Result.Unsigned;
		return (hasCMS || !allAdhoc) ? Result.UpdatedNeedsResign : Result.Updated;
	}

	/**
	 * @return the code directory flags
	 */
	private static int updateCodeDirectory(byte[] data, int sliceOffset, int cd) {
		int version = readBE32(data, cd+8);
		int flags = readBE32(data, cd+12);
		int hashOffset = readBE32(data, cd+16);
		int nCodeSlots = readBE32(data, cd+28);
		long codeLimit = Integer.toUnsignedLong(readBE32(data, cd+32));
		int hashSize = Byte.toUnsignedInt(data[cd+36]);
		int hashType = Byte.toUnsignedInt(data[cd+37]);
		int pageSizeLog2 = Byte.toUnsignedInt(data[cd+39]);
		if(version>=CS_SUPPORTSSCATTER && readBE32(data, cd+44)!=0)
			throw new IllegalArgumentException("Scatter code signatures are not supported.");
		if(version>=0x20300) {
			// codeLimit64 follows spare3
			long codeLimit64 = readBE64(data, cd+56);
			if(codeLimit64!=0)
				codeLimit = codeLimit64;
		}
		MessageDigest digest;
		try {
			switch(hashType) {
			case CS_HASHTYPE_SHA1: digest = MessageDigest.getInstance("SHA-1"); break;
			case CS_HASHTYPE_SHA256:
			case CS_HASHTYPE_SHA256_TRUNCATED: digest = MessageDigest.getInstance("SHA-256"); break;
			case CS_HASHTYPE_SHA384: digest = MessageDigest.getInstance("SHA-384"); break;
			default: throw new IllegalArgumentException("Unsupported code signature hash type "+hashType);
			}
		} catch (NoSuchAlgorithmException e) {
			throw new IllegalStateException(e);
		}
		if(hashSize>digest.getDigestLength())
			throw new IllegalArgumentException("Invalid code signature hash size "+hashSize);
		long pageSize = pageSizeLog2==0 ? codeLimit : (1L << pageSizeLog2);
		if(pageSize<=0 || codeLimit>Integer.MAX_VALUE || sliceOffset+codeLimit>data.length)
			throw new IllegalArgumentException("Invalid code limit in code directory.");
		long expectedSlots = (codeLimit + pageSize - 1) / pageSize;
		if(expectedSlots!=nCodeSlots)
			throw new IllegalArgumentException("Code directory slot count "+nCodeSlots+" does not match code limit "+codeLimit);
		for (int slot = 0; slot < nCodeSlots; slot++) {
			long start = slot*pageSize;
			long end = Math.min(start+pageSize, codeLimit);
			digest.reset();
			digest.update(data, (int)(sliceOffset+start), (int)(end-start));
			byte[] hash = digest.digest();
			System.arraycopy(hash, 0, data, cd+hashOffset+slot*hashSize, hashSize);
		}
		return flags;
	}

	/** For diagnostics: checks whether all code slot hashes match the file content. */
	static boolean verifyPageHashes(byte[] data) {
		byte[] copy = data.clone();
		if(updatePageHashes(copy)==Result.NotMachO)
			return false;
		return java.util.Arrays.equals(copy, data);
	}

	private static int readBE32(byte[] d, int o) {
		return ((d[o] & 0xff) << 24) | ((d[o+1] & 0xff) << 16) | ((d[o+2] & 0xff) << 8) | (d[o+3] & 0xff);
	}

	private static long readBE64(byte[] d, int o) {
		return (Integer.toUnsignedLong(readBE32(d, o)) << 32) | Integer.toUnsignedLong(readBE32(d, o+4));
	}

	private static int readLE32(byte[] d, int o) {
		return (d[o] & 0xff) | ((d[o+1] & 0xff) << 8) | ((d[o+2] & 0xff) << 16) | ((d[o+3] & 0xff) << 24);
	}
}
