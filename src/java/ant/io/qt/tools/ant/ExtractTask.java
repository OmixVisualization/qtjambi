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

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.attribute.PosixFilePermission;
import java.util.ArrayList;
import java.util.Collections;
import java.util.EnumSet;
import java.util.List;
import java.util.Set;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.apache.tools.zip.ZipEntry;
import org.apache.tools.zip.ZipFile;

/**
 * <code>&lt;extract src="x.zip" dest="dir"/&gt;</code>: extracts a zip archive like Ant's &lt;unzip&gt; (entries
 * with their paths, modification times kept), with progress reports every sync.progress.interval seconds
 * (read part of the archive, number of files, current file), e.g. for the large Android NDK archives.
 * <p>The archive is extracted into &lt;dest&gt;.part beside dest and moved into dest only when complete: dest
 * itself if it does not exist yet, otherwise each top-level entry (merged into existing directories). So an
 * interrupted extraction, also an ant process killed without cleanup, never leaves a directory that looks
 * extracted (the build files check the existence of the extracted directory); a left-over &lt;dest&gt;.part
 * is deleted by the next extraction.</p>
 * <p>Unix file modes and symbolic links of the archive are kept (outside Windows), e.g. the executable
 * compilers and the many links of the Android NDK for Linux. On Windows a symbolic link becomes a copy of
 * its target.</p>
 */
public class ExtractTask extends Task {
	private static final boolean WINDOWS = System.getProperty("os.name", "").toLowerCase().startsWith("windows");
	private static final int S_IFMT = 0170000, S_IFLNK = 0120000;

	private File src;
	private File dest;

	public void setSrc(File src) { this.src = src; }
	public void setDest(File dest) { this.dest = dest; }

	@Override
	public void execute() throws BuildException {
		if(src==null || !src.isFile())
			throw new BuildException("Archive not found: " + src, getLocation());
		if(dest==null)
			throw new BuildException("dest is required", getLocation());
		AntUtil.log(this, "Extracting " + src + " into " + dest, Project.MSG_INFO);
		File root;
		try {
			root = dest.getCanonicalFile();
		} catch (IOException e) {
			throw new BuildException("Invalid destination " + dest + ": " + e.getMessage(), e, getLocation());
		}
		File staging = new File(root.getParentFile(), root.getName() + ".part");
		boolean done = false;
		try {
			// left over by an interrupted earlier extraction
			deleteRecursively(staging);
			staging.mkdirs();
			Path stagingRoot = staging.toPath().toAbsolutePath().normalize();
			// Ant's zip implementation: unlike java.util.zip it provides the Unix mode of the entries
			try(ZipFile zip = new ZipFile(src, "UTF8", true)){
				List<ZipEntry> entries = Collections.list(zip.getEntries());
				long total = 0;
				for(ZipEntry entry : entries)
					total += Math.max(0, entry.getSize());
				// symbolic links (path, target) created after all files: on Windows as copies of their targets
				List<Path[]> links = new ArrayList<>();
				try(SyncProgress progress = new SyncProgress(getProject(), "extract " + src.getName(), entries.size(), total)){
					for(ZipEntry entry : entries) {
						String name = entry.getName().replace('\\', '/');
						progress.file(name);
						Path file = stagingRoot.resolve(name).normalize();
						if(!file.startsWith(stagingRoot))
							throw new BuildException("Invalid archive entry: " + name, getLocation());
						int mode = entry.getUnixMode();
						if(entry.isDirectory()) {
							Files.createDirectories(file);
						}else if((mode & S_IFMT)==S_IFLNK) {
							String target;
							try(java.io.InputStream in = zip.getInputStream(entry)){
								target = new String(readAll(in), java.nio.charset.StandardCharsets.UTF_8);
							}
							Path resolved = file.getParent().resolve(target).normalize();
							if(!resolved.startsWith(stagingRoot))
								throw new BuildException("Invalid symbolic link in archive: " + name + " -> " + target, getLocation());
							links.add(new Path[] {file, java.nio.file.Paths.get(target)});
						}else {
							Files.createDirectories(file.getParent());
							try(java.io.InputStream in = progress.wrap(zip.getInputStream(entry))){
								Files.copy(in, file, StandardCopyOption.REPLACE_EXISTING);
							}
							if(entry.getTime()>0)
								file.toFile().setLastModified(entry.getTime());
							if(!WINDOWS && (mode & 0777)!=0)
								Files.setPosixFilePermissions(file, permissions(mode));
						}
					}
				}
				createLinks(links);
			}
			// complete: into place by renaming (same file system)
			if(!root.exists()) {
				Files.move(staging.toPath(), root.toPath());
			}else {
				File[] children = staging.listFiles();
				if(children!=null) {
					for(File child : children)
						moveInto(child, new File(root, child.getName()));
				}
			}
			done = true;
		} catch (IOException e) {
			throw new BuildException("Unable to extract " + src + ": " + e.getMessage(), e, getLocation());
		} finally {
			try {
				deleteRecursively(staging);
			} catch (IOException e) {
				AntUtil.log(this, "Unable to delete " + staging + ": " + e.getMessage(), Project.MSG_WARN);
			}
			if(!done)
				AntUtil.log(this, "Partially extracted files of " + src + " deleted", Project.MSG_INFO);
		}
	}

	/**
	 * Creates the symbolic links of the archive. On Windows (links need a privilege there) each becomes a copy
	 * of its target, in passes, since a link may point to another link; a link whose target is missing is skipped.
	 */
	private void createLinks(List<Path[]> links) throws IOException {
		if(!WINDOWS) {
			for(Path[] link : links) {
				Files.createDirectories(link[0].getParent());
				Files.deleteIfExists(link[0]);
				Files.createSymbolicLink(link[0], link[1]);
			}
			return;
		}
		List<Path[]> open = new ArrayList<>(links);
		boolean progress = true;
		while(!open.isEmpty() && progress) {
			progress = false;
			for(java.util.Iterator<Path[]> i = open.iterator(); i.hasNext();) {
				Path[] link = i.next();
				Path target = link[0].getParent().resolve(link[1]).normalize();
				if(Files.exists(target)) {
					Files.createDirectories(link[0].getParent());
					copyRecursively(target, link[0]);
					i.remove();
					progress = true;
				}
			}
		}
		for(Path[] link : open)
			AntUtil.log(this, "Symbolic link without target skipped: " + link[0] + " -> " + link[1], Project.MSG_VERBOSE);
	}

	private static void copyRecursively(Path source, Path target) throws IOException {
		if(Files.isDirectory(source)) {
			Files.createDirectories(target);
			try(java.util.stream.Stream<Path> children = Files.list(source)){
				for(Path child : (Iterable<Path>)children::iterator)
					copyRecursively(child, target.resolve(child.getFileName().toString()));
			}
		}else {
			Files.copy(source, target, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.COPY_ATTRIBUTES);
		}
	}

	/** rwx bits of a Unix mode. */
	static Set<PosixFilePermission> permissions(int mode) {
		Set<PosixFilePermission> result = EnumSet.noneOf(PosixFilePermission.class);
		PosixFilePermission[] bits = {
				PosixFilePermission.OTHERS_EXECUTE, PosixFilePermission.OTHERS_WRITE, PosixFilePermission.OTHERS_READ,
				PosixFilePermission.GROUP_EXECUTE, PosixFilePermission.GROUP_WRITE, PosixFilePermission.GROUP_READ,
				PosixFilePermission.OWNER_EXECUTE, PosixFilePermission.OWNER_WRITE, PosixFilePermission.OWNER_READ};
		for(int i=0; i<bits.length; ++i) {
			if((mode & (1<<i))!=0)
				result.add(bits[i]);
		}
		// always readable and writable by the owner (later updates and deletion)
		result.add(PosixFilePermission.OWNER_READ);
		result.add(PosixFilePermission.OWNER_WRITE);
		return result;
	}

	private static byte[] readAll(java.io.InputStream in) throws IOException {
		java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
		byte[] buffer = new byte[8192];
		int n;
		while((n = in.read(buffer))>0)
			out.write(buffer, 0, n);
		return out.toByteArray();
	}

	/** Moves a file or directory to target; an existing target directory receives the directory's entries. */
	private static void moveInto(File source, File target) throws IOException {
		if(Files.isDirectory(source.toPath(), LinkOption.NOFOLLOW_LINKS) && Files.isDirectory(target.toPath(), LinkOption.NOFOLLOW_LINKS)) {
			File[] children = source.listFiles();
			if(children!=null) {
				for(File child : children)
					moveInto(child, new File(target, child.getName()));
			}
		}else {
			deleteRecursively(target);
			Files.move(source.toPath(), target.toPath(), LinkOption.NOFOLLOW_LINKS);
		}
	}

	/** Deletes a file or directory tree without following symbolic links. */
	private static void deleteRecursively(File file) throws IOException {
		java.nio.file.Path path = file.toPath();
		if(!Files.exists(path, java.nio.file.LinkOption.NOFOLLOW_LINKS))
			return;
		if(Files.isDirectory(path, java.nio.file.LinkOption.NOFOLLOW_LINKS)) {
			try(java.util.stream.Stream<java.nio.file.Path> children = Files.list(path)){
				for(java.nio.file.Path child : (Iterable<java.nio.file.Path>)children::iterator)
					deleteRecursively(child.toFile());
			}
		}
		Files.delete(path);
	}
}
