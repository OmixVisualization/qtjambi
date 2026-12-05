/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.tools.ant;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.taskdefs.Java;
import org.apache.tools.ant.taskdefs.condition.Os;
import org.apache.tools.ant.types.Commandline;
import org.apache.tools.ant.types.Environment;
import org.apache.tools.ant.types.FileSet;
import org.apache.tools.ant.types.Path;

/**
 * Runs the QtJambi deployer (module qtjambi.deployer, class io.qt.qtjambi.deployer.Main) in a forked JVM
 * with the settings shared by all deployer calls of the build (plugins.xml, qml.xml):
 * <ul>
 * <li>module path or class path (property java.module.based) with qtjambi and qtjambi-deployer from ${deploymentdir},</li>
 * <li>loading QtJambi directly from the build directory if the host runs the libraries of the build target,
 * otherwise from the persistent deployment directory ${outputDir}/deployer-cache,</li>
 * <li>library path, -XstartOnFirstThread on macOS, native access, logging and environment.</li>
 * </ul>
 * With {@code batch="true"} the call is not executed but appended as job to {@code batchfile}
 * (one job per line, arguments separated by tab characters); a later call with command {@code batch}
 * and argument {@code --jobs=<batchfile>} processes all jobs in a single JVM.
 * <pre>
 * &lt;qtjambi-deployer command="plugin" batch="${deployer.batch}" batchfile="${deployer.batch.file}"&gt;
 *     &lt;arg value="--configuration=release"/&gt;
 * &lt;/qtjambi-deployer&gt;
 * </pre>
 */
public class DeployerTask extends Task {
	// batch files are appended by the builds of several plugins/qml modules
	private static final Object BATCH_LOCK = new Object();

	private String command;
	private boolean batch;
	private File batchFile;
	private final List<Commandline.Argument> arguments = new ArrayList<>();

	public void setCommand(String command) {
		this.command = command;
	}

	public void setBatch(boolean batch) {
		this.batch = batch;
	}

	public void setBatchfile(File batchFile) {
		this.batchFile = batchFile;
	}

	public Commandline.Argument createArg() {
		Commandline.Argument argument = new Commandline.Argument();
		arguments.add(argument);
		return argument;
	}

	private List<String> deployerArguments() {
		List<String> result = new ArrayList<>();
		result.add(command);
		for(Commandline.Argument argument : arguments) {
			String[] parts = argument.getParts();
			if(parts!=null)
				Collections.addAll(result, parts);
		}
		return result;
	}

	@Override
	public void execute() throws BuildException {
		if(command==null || command.isEmpty())
			throw new BuildException("Missing attribute command", getLocation());
		List<String> deployerArguments = deployerArguments();
		if(batch) {
			appendJob(deployerArguments);
		}else {
			run(deployerArguments);
		}
	}

	private void appendJob(List<String> deployerArguments) {
		if(batchFile==null)
			throw new BuildException("Missing attribute batchfile for batch mode", getLocation());
		for(String argument : deployerArguments) {
			if(argument.indexOf('\t')>=0 || argument.indexOf('\n')>=0 || argument.indexOf('\r')>=0)
				throw new BuildException("Deployer argument not allowed in batch mode (contains tab or line break): "+argument, getLocation());
		}
		synchronized(BATCH_LOCK) {
			File parent = batchFile.getAbsoluteFile().getParentFile();
			if(parent!=null)
				parent.mkdirs();
			try(Writer writer = new OutputStreamWriter(new FileOutputStream(batchFile, true), StandardCharsets.UTF_8)){
				writer.write(String.join("\t", deployerArguments));
				writer.write('\n');
			} catch (IOException e) {
				throw new BuildException("Unable to write deployer job to "+batchFile, e, getLocation());
			}
		}
		log("Deployer job added to "+batchFile.getName()+": "+String.join(" ", deployerArguments));
	}

	private String property(String name) {
		String value = getProject().getProperty(name);
		// unexpanded references count as unset
		return value==null || value.isEmpty() || value.startsWith("${") ? null : value;
	}

	private String requiredProperty(String name) {
		String value = property(name);
		if(value==null)
			throw new BuildException("Property "+name+" is not set", getLocation());
		return value;
	}

	private static boolean isFile(String dir, String path) {
		return dir!=null && new File(dir, path).isFile();
	}

	private static boolean isDirectory(String dir) {
		return dir!=null && new File(dir).isDirectory();
	}

	/**
	 * The deployer loads the freshly built QtJambi directly from the build directory instead of extracting the native bundles
	 * if the host runs the libraries of the build target. It then runs with the Qt of the build target (qtjambi.qt.bindir) instead of the tools Qt,
	 * so that native MSVC builds as well as MinGW and LLVM-MinGW builds work. Targets the host cannot run (e.g. windows-arm64)
	 * and all other platforms share the persistent, content-addressed deployment directory ${outputDir}/deployer-cache.
	 */
	private boolean noExtraction() {
		String osName = property("qtjambi.osname");
		String buildDir = property("qtjambi.builddir");
		if(osName==null || buildDir==null)
			return false;
		switch(osName) {
		case "windows-x64":
		case "windows-mingw-x64":
		case "windows-llvm-mingw-x64":
			return Os.isFamily(Os.FAMILY_WINDOWS) && Os.isArch("amd64")
					&& isFile(buildDir, "bin/QtJambi6.dll")
					&& isDirectory(property("qtjambi.qt.bindir"));
		case "linux-x64":
		case "linux-arm64":
			return Os.isFamily(Os.FAMILY_UNIX) && !Os.isFamily(Os.FAMILY_MAC)
					&& Os.isArch(osName.equals("linux-x64") ? "amd64" : "aarch64")
					&& isFile(buildDir, "lib/libQtJambi.so.6")
					&& isDirectory(property("qtjambi.qt.libdir"));
		case "macos":
			// QtJambi is loaded from the frameworks in the build directory
			return Os.isFamily(Os.FAMILY_MAC)
					&& isFile(buildDir, "lib/QtJambi.framework/QtJambi")
					&& isDirectory(property("qtjambi.qt.libdir"));
		default:
			return false;
		}
	}

	private static String joinPath(String... entries) {
		List<String> result = new ArrayList<>();
		for(String entry : entries) {
			if(entry!=null && !entry.isEmpty())
				result.add(entry);
		}
		return String.join(File.pathSeparator, result);
	}

	private void addEnvironment(Java java, String key, String value) {
		Environment.Variable variable = new Environment.Variable();
		variable.setKey(key);
		variable.setValue(value);
		java.addEnv(variable);
	}

	private void run(List<String> deployerArguments) {
		boolean moduleBased = Boolean.parseBoolean(property("java.module.based"));
		boolean noExtraction = noExtraction();
		String deploymentDir = requiredProperty("deploymentdir");
		String jarVersion = requiredProperty("qtjambi.jar.version");
		String qtBinDir = property("qtjambi.qt.bindir");
		String qtLibDir = property("qtjambi.qt.libdir");
		String buildDir = property("qtjambi.builddir");
		String libraryPath = joinPath(property("tools.qt.bindir"), property("tools.qt.libdir"));

		Java java = new Java(this);
		java.setFork(true);
		java.setFailonerror(true);
		String jvm = property("tools.jvm");
		if(jvm!=null)
			java.setJvm(jvm);

		FileSet deployerJars = new FileSet();
		deployerJars.setProject(getProject());
		deployerJars.setDir(new File(deploymentDir));
		deployerJars.setIncludes("qtjambi-"+jarVersion+".jar,qtjambi-deployer-"+jarVersion+".jar");
		Path path;
		if(moduleBased) {
			// -m qtjambi.deployer/io.qt.qtjambi.deployer.Main: independent of the ModuleMainClass attribute,
			// which is missing when the jar update (jar --main-class) was interrupted
			java.setModule("qtjambi.deployer");
			java.setClassname("io.qt.qtjambi.deployer.Main");
			path = java.createModulepath();
		}else {
			java.setClassname("io.qt.qtjambi.deployer.Main");
			path = java.createClasspath();
		}
		path.addFileset(deployerJars);

		java.createJvmarg().setValue("-Djava.library.path="+libraryPath);
		if(noExtraction) {
			java.createJvmarg().setValue("-Dio.qt.no-deployment-spec=true");
			java.createJvmarg().setValue("-Dio.qt.library-path-override="+joinPath(qtBinDir, qtLibDir, buildDir+"/bin", buildDir+"/lib"));
		}else {
			java.createJvmarg().setValue("-Dio.qt.deploymentdir="+requiredProperty("outputDir")+"/deployer-cache");
		}
		if(Os.isFamily(Os.FAMILY_MAC))
			java.createJvmarg().setValue("-XstartOnFirstThread");
		if(moduleBased) {
			String targetJavaVersion = property("target.java.version");
			int version = 0;
			try {
				if(targetJavaVersion!=null)
					version = Integer.parseInt(targetJavaVersion.trim());
			}catch(NumberFormatException e) {
			}
			if(version>=21)
				java.createJvmarg().setValue("--enable-native-access=qtjambi,ALL-UNNAMED");
		}
		java.createJvmarg().setValue("-Dio.qt.log-messages=ALL");
		String baseDir = getProject().getBaseDir()==null ? null : getProject().getBaseDir().getAbsolutePath();
		String logging = property("basedir");
		if(logging==null)
			logging = baseDir;
		if(logging!=null && new File(logging, "logging.properties").isFile())
			java.createJvmarg().setValue("-Djava.util.logging.config.file="+new File(logging, "logging.properties").getAbsolutePath());

		for(String argument : deployerArguments)
			java.createArg().setValue(argument);

		addEnvironment(java, "DYLD_FRAMEWORK_PATH", libraryPath);
		// The MinGW runtime libraries (libstdc++, libc++, ...) are located in the Qt's bin directory. Windows resolves a DLL's
		// dependencies via PATH, so this directory has to precede foreign MinGW runtimes in PATH (e.g. Strawberry Perl's).
		String runtimeBinDir = noExtraction ? qtBinDir : (Os.isFamily(Os.FAMILY_WINDOWS) ? property("tools.qt.bindir") : null);
		if(runtimeBinDir!=null && !runtimeBinDir.isEmpty()) {
			String currentPath = System.getenv("PATH");
			addEnvironment(java, "PATH", joinPath(runtimeBinDir, currentPath));
		}
		log("Running deployer: "+String.join(" ", deployerArguments));
		java.execute();
	}
}
