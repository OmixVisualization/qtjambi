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
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.taskdefs.Delete;

/**
 * Deletes build output (targets clean, clean.native, clean.tests, clean.reports and clean.remote of build.xml).
 * It only deletes directories and files: no Qt installation, no configuration is initialized, nothing runs on a
 * host (except clean.remote, which deletes the working directories there).
 * <p>
 * The version directories (&lt;major.minor.patch&gt; in the project directory) are restricted by -Dqt (e.g.
 * 6.12), the platforms by -Dplatform; without them all versions and platforms are cleaned.
 * <ul>
 * <li>all: without -Dplatform &lt;version&gt;/build, generate, distribute, test and TestResults; with -Dplatform
 *     build/&lt;spec&gt;, test/&lt;spec&gt; and the native and debuginfo jars of the platforms in distribute</li>
 * <li>native: build/&lt;spec&gt; (QtJambi, generator and tests)</li>
 * <li>tests: build/&lt;spec&gt;/tests, test/&lt;spec&gt; and the native jars of the tests; without -Dplatform also
 *     generate/tests and TestResults</li>
 * <li>reports: test/&lt;spec&gt;[-&lt;arch&gt;][-debug]/results (TestDirs) and TestResults</li>
 * <li>remote: the working directories of this source tree on the hosts of the platforms (host@&lt;spec&gt;,
 *     test.host@&lt;spec&gt;, test.host@&lt;spec&gt;-&lt;arch&gt;; see workdir@&lt;spec&gt;, test.workdir@&lt;spec&gt;)</li>
 * </ul>
 */
public class CleanTask extends Task {
	private String kind = "all";

	/** all, native, tests, reports or remote. */
	public void setKind(String kind) {
		this.kind = kind;
	}

	@Override
	public void execute() throws BuildException {
		PlatformSelection selection = PlatformSelection.parse(PlatformSelection.value(getProject()));
		List<String> specs = selectedSpecs(selection);
		List<File> versionDirs = versionDirs();
		switch(kind) {
		case "all":
			for(File versionDir : versionDirs) {
				if(selection==null) {
					for(String dir : Arrays.asList("build", "generate", "distribute", "test"))
						delete(new File(versionDir, dir));
				}else {
					for(File dir : platformDirs(new File(versionDir, "build"), specs))
						delete(dir);
					for(File dir : testDirs(new File(versionDir, "test"), specs))
						delete(dir);
					for(String spec : specs) {
						deleteFiles(new File(versionDir, "distribute" + File.separator + "native"), "-native-" + spec + "-");
						deleteFiles(new File(versionDir, "distribute" + File.separator + "debuginfo"), "-debuginfo-" + spec + "-");
					}
				}
			}
			if(selection==null)
				delete(new File(getProject().getBaseDir(), "TestResults"));
			break;
		case "native":
			for(File versionDir : versionDirs) {
				for(File dir : platformDirs(new File(versionDir, "build"), specs))
					delete(dir);
			}
			break;
		case "tests":
			for(File versionDir : versionDirs) {
				for(File dir : platformDirs(new File(versionDir, "build"), specs))
					delete(new File(dir, "tests"));
				for(File dir : testDirs(new File(versionDir, "test"), specs))
					delete(dir);
				for(String spec : specs)
					deleteFiles(new File(versionDir, "distribute" + File.separator + "native"), "qtjambi-autotests-native-" + spec + "-");
				if(selection==null)
					delete(new File(versionDir, "generate" + File.separator + "tests"));
			}
			if(selection==null)
				delete(new File(getProject().getBaseDir(), "TestResults"));
			break;
		case "reports":
			for(File versionDir : versionDirs) {
				File testRoot = new File(versionDir, "test");
				// the result directories of the test configurations (TestDirs: <spec>[-<arch>][-debug]/results)
				for(String spec : specs) {
					for(String testSpec : TestDirs.specs(spec, null))
						delete(new File(new File(testRoot, testSpec), TestDirs.RESULTS));
				}
				// former layout: <spec>/junitxml-<kind>[<arch>]
				for(File dir : platformDirs(testRoot, specs)) {
					File[] results = dir.listFiles(f->f.isDirectory() && f.getName().startsWith("junitxml-"));
					if(results!=null) {
						for(File result : results)
							delete(result);
					}
				}
			}
			delete(new File(getProject().getBaseDir(), "TestResults"));
			break;
		case "remote":
			cleanRemote(specs, versionDirs);
			break;
		default:
			throw new BuildException("Unknown kind of clean: " + kind + " (all, native, tests, reports or remote)");
		}
	}

	/** The selected platforms (all without -Dplatform); native: the platforms this machine builds. */
	private static List<String> selectedSpecs(PlatformSelection selection) {
		Set<String> nativeSpecs = nativeSpecs();
		List<String> result = new ArrayList<>();
		for(String spec : PlatformSelection.SPECS.keySet()) {
			if(selection==null || selection.matches(spec, nativeSpecs.contains(spec)))
				result.add(spec);
		}
		return result;
	}

	private static Set<String> nativeSpecs() {
		OSInfo osInfo = new OSInfo();
		switch(osInfo.os()) {
		case Windows:
			return osInfo.arch()==OSInfo.Architecture.arm64
					? new LinkedHashSet<>(Arrays.asList("windows-arm64"))
					: new LinkedHashSet<>(Arrays.asList("windows-x64", "windows-llvm-mingw-x64", "windows-mingw-x64"));
		case MacOS:
			return new LinkedHashSet<>(Arrays.asList("macos"));
		default:
			return new LinkedHashSet<>(Arrays.asList(osInfo.arch()==OSInfo.Architecture.arm64 ? "linux-arm64" : "linux-x64"));
		}
	}

	/** The version directories of the project, restricted by -Dqt (e.g. 6.12 or 6.11,6.12). */
	private List<File> versionDirs() {
		String versions = null;
		for(String name : Arrays.asList("qtjambi.qtversions", "qt", "QTVERSION", "QTVERSIONS")) {
			versions = getProject().getProperty(name);
			if(versions!=null && !versions.trim().isEmpty())
				break;
		}
		if(versions==null || versions.trim().isEmpty())
			versions = System.getenv("QTVERSION");
		if(versions==null || versions.trim().isEmpty())
			versions = System.getenv("QTVERSIONS");
		List<String> filter = new ArrayList<>();
		if(versions!=null) {
			for(String version : versions.split("[\\,\\:\\;\\ \\+]")) {
				if(!version.trim().isEmpty())
					filter.add(version.trim());
			}
		}
		List<File> result = new ArrayList<>();
		File[] dirs = getProject().getBaseDir().listFiles(f->f.isDirectory() && f.getName().matches("\\d+\\.\\d+\\.\\d+"));
		if(dirs!=null) {
			Arrays.sort(dirs);
			for(File dir : dirs) {
				boolean selected = filter.isEmpty();
				for(String version : filter)
					selected |= dir.getName().equals(version) || dir.getName().startsWith(version + ".");
				if(selected)
					result.add(dir);
			}
		}
		if(result.isEmpty())
			log("No version directory " + (filter.isEmpty() ? "" : "for Qt " + String.join(", ", filter) + " ") + "in " + getProject().getBaseDir(), Project.MSG_INFO);
		return result;
	}

	/**
	 * The directories of the platforms in a directory of a version (build, test): named after the platform, for
	 * Android also android (all ABIs built together) when an Android platform is selected.
	 */
	private static List<File> testDirs(File testRoot, List<String> specs) {
		List<File> result = platformDirs(testRoot, specs);
		// the directories of the test configurations (TestDirs: <spec>-<arch>, <spec>[-<arch>]-debug)
		for(String spec : specs) {
			for(String testSpec : TestDirs.specs(spec, null)) {
				File dir = new File(testRoot, testSpec);
				if(dir.isDirectory() && !result.contains(dir))
					result.add(dir);
			}
		}
		return result;
	}

	private static List<File> platformDirs(File parent, List<String> specs) {
		List<File> result = new ArrayList<>();
		File[] dirs = parent.listFiles(File::isDirectory);
		if(dirs==null)
			return result;
		for(File dir : dirs) {
			String name = dir.getName();
			boolean selected = specs.contains(name);
			for(String spec : specs)
				selected |= name.equals(PlatformSelection.group(spec)) && !PlatformSelection.SPECS.containsKey(name);
			if(selected)
				result.add(dir);
		}
		return result;
	}

	private void delete(File file) {
		if(!file.exists())
			return;
		log("Deleting " + file, Project.MSG_INFO);
		Delete delete = new Delete();
		delete.bindToOwner(this);
		delete.init();
		if(file.isDirectory())
			delete.setDir(file);
		else
			delete.setFile(file);
		delete.setFailOnError(true);
		delete.execute();
	}

	/** Deletes the jars in dir whose names contain the given part. */
	private void deleteFiles(File dir, String namePart) {
		File[] files = dir.listFiles(f->f.isFile() && f.getName().contains(namePart) && f.getName().endsWith(".jar"));
		if(files!=null) {
			for(File file : files)
				delete(file);
		}
	}

	/**
	 * Deletes the working directories of this source tree on the hosts of the platforms (build hosts and test
	 * hosts, also version specific ones). Only directories named for this source tree ({@link CrossHost#workdirName})
	 * are deleted, each once; hosts sharing the file system (no working directory) are skipped.
	 */
	private void cleanRemote(List<String> specs, List<File> versionDirs) {
		List<String> versions = new ArrayList<>();
		versions.add(null);
		for(File versionDir : versionDirs) {
			String name = versionDir.getName();
			String majorMinor = name.substring(0, name.lastIndexOf('.'));
			if(!versions.contains(majorMinor))
				versions.add(majorMinor);
		}
		File base = getProject().getBaseDir();
		String name = CrossHost.workdirName(base);
		Map<String,CrossHost> workdirs = new LinkedHashMap<>();
		for(String spec : specs) {
			List<String[]> keys = new ArrayList<>();
			keys.add(new String[] {"host.", "workdir.", spec});
			keys.add(new String[] {"test.host.", "test.workdir.", spec});
			List<String> archs = PlatformSelection.TEST_ARCHS.get(spec);
			if(archs!=null) {
				for(String arch : archs)
					keys.add(new String[] {"test.host.", "test.workdir.", spec + "-" + arch});
			}
			for(String[] key : keys) {
				for(String version : versions) {
					// every alternative host (host@<spec>=ssh:a|ssh:b|local): each may hold a working directory
					for(String url : PlatformProperties.lookupHostAlternatives(getProject(), key[0], key[2], version)) {
						if(PlatformProperties.isLocalHost(url))
							continue;
						CrossHost host = CrossHost.parse(url);
						if(host==null)
							continue;
						// the working directory setting of that host, not of the one currently chosen
						String workdir = host.resolveWorkdir(PlatformProperties.lookupOnMachine(getProject(), key[1], key[2], version, url), base);
						if(workdir==null)
							continue; // shares the file system: nothing of its own to delete
						if(!workdir.endsWith("/" + name)) {
							log("Not deleting " + host.url() + ":" + workdir + ": not the working directory of this source tree (" + name + ")", Project.MSG_WARN);
							continue;
						}
						host.withWorkdir(workdir, base);
						workdirs.putIfAbsent(host.url() + "|" + workdir, host);
					}
				}
			}
		}
		if(workdirs.isEmpty()) {
			log("No host with a working directory configured for " + String.join(", ", specs), Project.MSG_INFO);
			return;
		}
		List<String> failures = new ArrayList<>();
		for(Map.Entry<String,CrossHost> entry : workdirs.entrySet()) {
			CrossHost host = entry.getValue();
			String workdir = entry.getKey().substring(entry.getKey().indexOf('|')+1);
			log("Deleting " + host.url() + ":" + workdir, Project.MSG_INFO);
			try {
				host.deleteWorkdir();
			} catch(RuntimeException e) {
				// an unreachable host does not prevent cleaning the others
				failures.add(host.url() + ":" + workdir + ": " + e.getMessage());
				log("Unable to delete " + host.url() + ":" + workdir + ": " + e.getMessage(), Project.MSG_WARN);
			}
		}
		if(!failures.isEmpty())
			throw new BuildException("Not deleted: " + String.join("; ", failures));
	}
}
