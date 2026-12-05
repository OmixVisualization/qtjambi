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

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Cross host <code>wsl:&lt;distribution&gt;</code>: runs Linux tools (qmake) of a Qt installation
 * inside a WSL distribution. Replaces the former hand-written qmake.bat wrapper.
 */
final class Wsl extends CrossHost {
	private final String distro;

	Wsl(String distro) {
		this.distro = distro;
	}

	@Override
	String url() {
		return "wsl:" + distro;
	}

	/** Windows path to the root of the distribution's file system, e.g. \\wsl$\Ubuntu-22.04 */
	@Override
	String fsroot() {
		return "\\\\wsl$\\" + distro;
	}

	/** Windows-accessible file for a Linux path inside the distribution. */
	File windowsFile(String linuxPath) {
		return new File(fsroot() + linuxPath.replace('/', '\\'));
	}

	@Override
	boolean hostFileExists(String hostPath) {
		return windowsFile(hostPath).exists();
	}

	/** Starts the distribution if needed (which may take a while) and runs true in it. */
	@Override
	boolean isReachable(int timeoutSeconds) {
		return runQuietly(Arrays.asList("wsl.exe", "-d", distro, "--exec", "true"), Math.max(timeoutSeconds, 60))==0;
	}

	@Override
	void deleteOnHost(String hostPath) {
		if(hostPath==null || hostPath.isEmpty() || hostPath.equals("/"))
			throw new BuildException("Refusing to delete " + hostPath + " on " + url());
		try {
			JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rm", "-rf", hostPath));
		} catch (java.io.IOException e) {
			throw new BuildException(e.getMessage(), e);
		}
	}

	private static final Pattern WSL_UNC =Pattern.compile("(?i)//wsl(?:\\$|\\.localhost)/[^/]+");
	private static final Pattern DRIVE = Pattern.compile("(?<![A-Za-z0-9])([A-Za-z]):/");

	/**
	 * Converts all Windows paths contained in the given argument to Linux paths:
	 * D:\x -> /mnt/d/x, \\wsl$\distro\x -> /x and ; -> : for path lists.
	 */
	static String toLinux(String arg) {
		if(arg==null)
			return null;
		String result = arg.replace('\\', '/');
		result = WSL_UNC.matcher(result).replaceAll("");
		Matcher matcher = DRIVE.matcher(result);
		StringBuffer sb = new StringBuffer();
		while(matcher.find()) {
			matcher.appendReplacement(sb, "/mnt/" + matcher.group(1).toLowerCase() + "/");
		}
		matcher.appendTail(sb);
		return sb.toString().replace(';', ':');
	}

	/**
	 * Converts local paths to Linux paths: paths below the local root go to the working directory
	 * (if one is configured), all other Windows paths to /mnt/&lt;drive&gt;.
	 */
	@Override
	String toHostPath(String text) {
		if(text==null)
			return null;
		if(workdir!=null) {
			String root = localRoot.getAbsolutePath().replace('\\', '/');
			Matcher matcher = Pattern.compile("(?i)(?<![A-Za-z0-9])" + Pattern.quote(root) + "(?=/|$|[^A-Za-z0-9_.+-])").matcher(text.replace('\\', '/'));
			text = matcher.replaceAll(Matcher.quoteReplacement(workdir));
		}
		return toLinux(text);
	}

	private static final Map<String,Boolean> rsyncAvailable = new ConcurrentHashMap<>();

	private void requireRsync() {
		if(!rsyncAvailable.computeIfAbsent(distro, d->firstLine(run(d, "which", "rsync"))!=null))
			throw new BuildException("rsync is required in WSL " + distro + " to synchronize the working directory " + workdir + " (sudo apt install rsync)");
	}

	@Override
	void push(Project project, File localDir, List<String> excludes) {
		if(workdir==null || !localDir.isDirectory())
			return;
		requireRsync();
		String source = toLinux(localDir.getAbsolutePath()) + "/";
		String target = toHostPath(localDir.getAbsolutePath()) + "/";
		if(project!=null)
			project.log("Synchronizing " + localDir + " -> " + url() + ":" + target, Project.MSG_INFO);
		List<String> command = new ArrayList<>(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rsync", "-a", "--delete"));
		command.addAll(SyncProgress.RSYNC_PROGRESS);
		if(excludes!=null) {
			for(String exclude : excludes)
				command.add("--exclude=" + exclude);
		}
		command.add(source);
		command.add(target);
		try {
			JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "mkdir", "-p", target));
			rsync(project, "push", command, target);
		} catch (java.io.IOException e) {
			throw new BuildException("Unable to synchronize " + localDir + " to " + url() + ": " + e.getMessage(), e);
		}
	}

	@Override
	void pull(Project project, File localDir, List<String> excludes) {
		if(workdir==null)
			return;
		requireRsync();
		String source = toHostPath(localDir.getAbsolutePath());
		if(!new File(fsroot() + source.replace('/', '\\')).isDirectory())
			return;
		localDir.mkdirs();
		if(project!=null)
			project.log("Synchronizing " + url() + ":" + source + " -> " + localDir, Project.MSG_INFO);
		List<String> command = new ArrayList<>(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rsync", "-a"));
		command.addAll(SyncProgress.RSYNC_PROGRESS);
		if(excludes!=null) {
			for(String exclude : excludes)
				command.add("--exclude=" + exclude);
		}
		command.add(source + "/");
		command.add(toLinux(localDir.getAbsolutePath()) + "/");
		try {
			rsync(project, "pull", command, toLinux(localDir.getAbsolutePath()));
		} catch (java.io.IOException e) {
			throw new BuildException("Unable to copy back " + source + " from " + url() + ": " + e.getMessage(), e);
		}
	}

	/**
	 * Runs rsync with its temporary files in &lt;target&gt;.rsync-part (beside the target directory, same file
	 * system), which is deleted afterwards, also after a failure or an interrupted earlier run: no half-transferred
	 * file is left in the target directory, which keeps the previous version of an interrupted file.
	 */
	private void rsync(Project project, String label, List<String> command, String target) throws java.io.IOException {
		while(target.length()>1 && target.endsWith("/"))
			target = target.substring(0, target.length()-1);
		String partDir = target + ".rsync-part";
		JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rm", "-rf", partDir));
		JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "mkdir", "-p", partDir));
		List<String> withTemp = new ArrayList<>(command);
		withTemp.add(withTemp.size()-2, "--temp-dir=" + partDir); // before source and target
		try {
			SyncProgress.runRsync(project, label, withTemp);
		} finally {
			try {
				JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rm", "-rf", partDir));
			} catch (java.io.IOException e) {
				if(project!=null)
					project.log("Unable to delete " + url() + ":" + partDir + ": " + e.getMessage(), Project.MSG_WARN);
			}
		}
	}

	@Override
	void deleteWorkdir() {
		if(workdir==null)
			return;
		try {
			JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rm", "-rf", workdir));
		} catch (java.io.IOException e) {
			throw new BuildException("Unable to delete " + workdir + " on " + url() + ": " + e.getMessage(), e);
		}
	}

	@Override
	boolean isWorkdirEmpty() {
		if(workdir==null)
			return false;
		String[] entries = windowsFile(workdir).list();
		return entries==null || entries.length==0;
	}

	@Override
	void writeFile(String hostPath, String content) {
		File file = windowsFile(hostPath);
		try {
			java.nio.file.Files.createDirectories(file.toPath().getParent());
			// LF line endings for Linux
			java.nio.file.Files.write(file.toPath(), content.replace("\r\n", "\n").getBytes(StandardCharsets.UTF_8));
		} catch (IOException e) {
			throw new BuildException("Unable to write " + hostPath + " on " + url() + ": " + e.getMessage(), e);
		}
	}

	@Override
	void mkdirs(File localDir) {
		if(workdir==null)
			return;
		try {
			JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "mkdir", "-p", toHostPath(localDir.getAbsolutePath())));
		} catch (java.io.IOException e) {
			throw new BuildException("Unable to create " + toHostPath(localDir.getAbsolutePath()) + " on " + url() + ": " + e.getMessage(), e);
		}
	}

	@Override
	JdkProvider.Target jdkTarget(String spec) {
		final String arch = JdkProvider.arch(spec);
		return new JdkProvider.Target() {
			@Override public String os() { return "linux"; }
			@Override public String arch() { return arch; }
			@Override public boolean isDirectory(String path) { return windowsFile(path).isDirectory(); }
			@Override public String targetPath(File localDir) { return toLinux(localDir.getAbsolutePath()); }
			@Override public String describe() { return url() + " linux-" + arch; }
			@Override
			public void extract(Project project, File archive, File dir) throws java.io.IOException {
				// extracted by Linux tar to keep symbolic links and executable permissions
				String part = toLinux(dir.getAbsolutePath()) + ".part";
				JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "rm", "-rf", part));
				JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "mkdir", "-p", part));
				// tar -v lists each extracted file: progress reports (writing to /mnt/<drive> can take minutes)
				SyncProgress.runCountingLines(project, "extract " + archive.getName(),
						Arrays.asList("wsl.exe", "-d", distro, "--exec", "tar", "-xzvf", toLinux(archive.getAbsolutePath()), "--strip-components=1", "-C", part));
				JdkProvider.run(Arrays.asList("wsl.exe", "-d", distro, "--exec", "mv", "-T", part, toLinux(dir.getAbsolutePath())));
			}
		};
	}

	/**
	 * Wraps a Linux command (first element is the Linux executable) to run in the WSL distribution.
	 * Arguments are converted to Linux paths.
	 */
	@Override
	List<String> command(File directory, Map<String,String> environment, List<String> command) {
		List<String> result = new ArrayList<>();
		result.add("wsl.exe");
		result.add("-d");
		result.add(distro);
		if(directory!=null) {
			result.add("--cd");
			result.add(toHostPath(directory.getAbsolutePath()));
		}
		result.add("--exec");
		result.add("env");
		if(environment!=null) {
			for(Map.Entry<String,String> entry : environment.entrySet()) {
				result.add(entry.getKey() + "=" + toHostPath(entry.getValue()));
			}
		}
		for(String arg : command) {
			result.add(toHostPath(arg));
		}
		return result;
	}

	private static final Map<String,String> javaHomes = new ConcurrentHashMap<>();

	@Override
	String javaHomeTarget(Project project) {
		String javaHome = project==null ? null : AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), JAVA_HOME);
		if(javaHome!=null && !javaHome.isEmpty())
			return JdkProvider.ensure(project, javaHome, jdkTarget(null)); // downloads the JDK if missing
		javaHome = javaHomes.computeIfAbsent(distro, d->{
			String javac = firstLine(run(d, "which", "javac"));
			if(javac==null)
				return "";
			javac = firstLine(run(d, "readlink", "-f", javac));
			if(javac==null || !javac.endsWith("/bin/javac"))
				return "";
			return javac.substring(0, javac.length()-"/bin/javac".length());
		});
		return javaHome.isEmpty() ? null : javaHome;
	}

	@Override
	String findQMake(String qmake, String qtPath, String version, String kit) {
		if(qmake!=null && !qmake.isEmpty()) {
			return qmake;
		}
		if(qtPath!=null && !qtPath.isEmpty()) {
			while(qtPath.length()>1 && qtPath.endsWith("/"))
				qtPath = qtPath.substring(0, qtPath.length()-1);
			for(String candidate : Arrays.asList(
					qtPath + "/bin/qmake",
					qtPath + "/" + version + "/" + kit + "/bin/qmake",
					qtPath + "/" + kit + "/bin/qmake")) {
				if(windowsFile(candidate).isFile())
					return candidate;
			}
			return null;
		}
		// system Qt: search PATH inside of WSL
		return firstLine(run(distro, "which", "qmake6", "qmake-qt6", "qmake"));
	}

	private static String firstLine(String text) {
		if(text==null)
			return null;
		for(String line : text.split("\\r?\\n")) {
			line = line.trim();
			if(!line.isEmpty())
				return line;
		}
		return null;
	}

	private static String run(String distro, String... command) {
		List<String> cmd = new ArrayList<>(Arrays.asList("wsl.exe", "-d", distro, "--exec"));
		cmd.addAll(Arrays.asList(command));
		try {
			Process process = new ProcessBuilder(cmd).redirectError(ProcessBuilder.Redirect.to(new File("NUL"))).start();
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				byte[] buffer = new byte[4096];
				int n;
				while((n = in.read(buffer))>0)
					out.write(buffer, 0, n);
			}
			process.waitFor();
			return new String(out.toByteArray(), StandardCharsets.UTF_8);
		} catch (IOException e) {
			return null;
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			return null;
		}
	}
}
