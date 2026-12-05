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
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.Map;
import java.util.Properties;
import java.util.TreeMap;
import java.util.concurrent.ConcurrentHashMap;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Windows compiler environment, configured by <code>toolchain@&lt;spec&gt;</code>:
 * <ul>
 * <li><code>msvc</code> or <code>msvc:&lt;Visual Studio dir or vcvarsall.bat&gt;</code> - environment of vcvarsall.bat
 *     (default: latest Visual Studio found by vswhere)</li>
 * <li><code>mingw</code> or <code>mingw:&lt;toolchain dir&gt;</code> - MinGW-w64 (default: C:\Qt\Tools\mingw&lt;version&gt;_64 matching the Qt kit)</li>
 * <li><code>llvm-mingw</code> or <code>llvm-mingw:&lt;toolchain dir&gt;</code> - LLVM-MinGW (default: matching the Qt kit)</li>
 * </ul>
 * The resolved toolchain is passed to the build targets as property qtjambi.toolchain (target) and tools.toolchain (host tools).
 */
final class Toolchain {
	/** Resolved toolchain of the build target. */
	static final String PROPERTY = "qtjambi.toolchain";
	/** Resolved toolchain for the host tools (generator etc.). */
	static final String TOOLS_PROPERTY = "tools.toolchain";

	enum Kind { msvc, mingw, llvm_mingw;
		String id() { return name().replace('_', '-'); }
		static Kind of(String name) {
			for(Kind kind : values()) {
				if(kind.id().equalsIgnoreCase(name))
					return kind;
			}
			return null;
		}
	}

	final Kind kind;
	/** vcvarsall.bat for MSVC, toolchain directory for MinGW */
	final File location;
	/** vcvarsall argument for MSVC (e.g. x64, x64_arm64), empty otherwise */
	final String arch;

	private Toolchain(Kind kind, File location, String arch) {
		this.kind = kind;
		this.location = location;
		this.arch = arch==null ? "" : arch;
	}

	/** Default toolchain kind of a Windows build configuration. */
	static String defaultConfig(String spec) {
		if(spec==null)
			return null;
		switch(spec) {
		case "windows-x64":
		case "windows-arm64":
			return "msvc";
		case "windows-mingw-x64":
			return "mingw";
		case "windows-llvm-mingw-x64":
			return "llvm-mingw";
		default:
			return null;
		}
	}

	/** Build configuration (spec) of a Windows Qt kit directory name. */
	static String specOfKit(String kitName) {
		if(kitName.startsWith("msvc"))
			return kitName.endsWith("arm64") ? "windows-arm64" : "windows-x64";
		if(kitName.startsWith("llvm-mingw"))
			return "windows-llvm-mingw-x64";
		if(kitName.startsWith("mingw"))
			return "windows-mingw-x64";
		return null;
	}

	/**
	 * Resolves the configured toolchain.
	 * @param config value of toolchain@&lt;spec&gt; or null for the default
	 * @param spec build configuration, e.g. windows-arm64
	 * @param qtKitDir Qt kit (e.g. C:\Qt\6.12.0\mingw_64) used to detect the matching MinGW
	 * @param hostArch architecture of this machine
	 * @return the toolchain or null if the spec needs none
	 */
	static Toolchain resolve(String config, String spec, File qtKitDir, OSInfo.Architecture hostArch) throws BuildException {
		if(config==null || config.isEmpty())
			config = defaultConfig(spec);
		if(config==null || config.isEmpty() || "none".equals(config))
			return null;
		int idx = config.indexOf(':');
		String kindName = idx>0 ? config.substring(0, idx) : config;
		String location = idx>0 ? config.substring(idx+1) : null;
		if(location!=null && location.isEmpty())
			location = null;
		Kind kind = Kind.of(kindName);
		if(kind==null)
			throw new BuildException("Unknown toolchain '" + kindName + "' for " + spec + " (expected msvc, mingw or llvm-mingw): " + config);
		switch(kind) {
		case msvc: {
			String target = spec!=null && spec.endsWith("arm64") ? "arm64" : "x64";
			String host = hostArch==OSInfo.Architecture.arm64 ? "arm64" : "x64";
			String arch = host.equals(target) ? target : host + "_" + target;
			File vcvarsall;
			if(location==null) {
				vcvarsall = findVcvarsall(target);
				if(vcvarsall==null)
					throw new BuildException("No Visual Studio with C++ tools for " + target + " found by vswhere. Specify toolchain." + spec + "=msvc:<Visual Studio dir or vcvarsall.bat>");
			}else {
				vcvarsall = new File(location);
				if(vcvarsall.isDirectory())
					vcvarsall = new File(vcvarsall, "VC\\Auxiliary\\Build\\vcvarsall.bat");
				if(!vcvarsall.isFile())
					throw new BuildException("vcvarsall.bat not found: " + vcvarsall);
			}
			return new Toolchain(kind, vcvarsall, arch);
		}
		default: {
			File dir;
			if(location==null) {
				dir = findMinGW(kind, qtKitDir);
				if(dir==null)
					throw new BuildException("No " + kind.id() + " toolchain matching " + qtKitDir + " found. Specify toolchain." + spec + "=" + kind.id() + ":<toolchain dir>");
			}else {
				dir = new File(location);
			}
			if(!new File(dir, "bin").isDirectory())
				throw new BuildException(kind.id() + " toolchain not found: " + dir);
			return new Toolchain(kind, dir, null);
		}
		}
	}

	/** Serialized form passed as property. */
	String id() {
		return kind.id() + "|" + arch + "|" + location.getAbsolutePath();
	}

	static Toolchain fromId(String id) {
		if(id==null || id.isEmpty())
			return null;
		String[] parts = id.split("\\|", 3);
		if(parts.length!=3)
			throw new BuildException("Invalid toolchain id: " + id);
		return new Toolchain(Kind.of(parts[0]), new File(parts[2]), parts[1]);
	}

	@Override
	public String toString() {
		return kind.id() + (arch.isEmpty() ? "" : " " + arch) + " (" + location + ")";
	}

	/** Directory to put on PATH to run executables built with this toolchain, or null. */
	String runtimePath() {
		switch(kind) {
		case mingw:
			return new File(location, "bin").getAbsolutePath();
		case llvm_mingw:
			return new File(location, "x86_64-w64-mingw32\\bin").getAbsolutePath();
		default:
			return null;
		}
	}

	private static final Map<String,Map<String,String>> msvcEnvironments = new ConcurrentHashMap<>();

	/** Applies this toolchain to the given process environment. */
	void apply(Map<String,String> env) {
		switch(kind) {
		case msvc:
			for(Map.Entry<String,String> entry : msvcEnvironment().entrySet()) {
				putEnv(env, entry.getKey(), entry.getValue());
			}
			break;
		default:
			String path = getEnv(env, "PATH");
			putEnv(env, "PATH", new File(location, "bin").getAbsolutePath() + (path==null || path.isEmpty() ? "" : File.pathSeparator + path));
			break;
		}
	}

	private Map<String,String> msvcEnvironment() {
		return msvcEnvironments.computeIfAbsent(id(), key->{
			File script = null;
			try {
				script = File.createTempFile("qtjambi-vcvars", ".bat");
				Files.write(script.toPath(), Arrays.asList(
						"@echo off",
						"call \"" + location.getAbsolutePath() + "\" " + arch + " >nul 2>&1",
						"set"), StandardCharsets.ISO_8859_1);
				// /u: output of internal commands (set) as UTF-16LE
				Process process = new ProcessBuilder("cmd.exe", "/d", "/u", "/c", script.getAbsolutePath())
						.redirectError(ProcessBuilder.Redirect.to(new File("NUL"))).start();
				process.getOutputStream().close();
				ByteArrayOutputStream out = new ByteArrayOutputStream();
				try(InputStream in = process.getInputStream()){
					byte[] buffer = new byte[8192];
					int n;
					while((n = in.read(buffer))>0)
						out.write(buffer, 0, n);
				}
				process.waitFor();
				Map<String,String> result = new TreeMap<>(String.CASE_INSENSITIVE_ORDER);
				for(String line : new String(out.toByteArray(), StandardCharsets.UTF_16LE).split("\\r?\\n")) {
					int idx = line.indexOf('=');
					if(idx>0)
						result.put(line.substring(0, idx), line.substring(idx+1));
				}
				if(!result.containsKey("VCINSTALLDIR"))
					throw new BuildException("Unable to load MSVC environment: " + location + " " + arch);
				return result;
			} catch (IOException e) {
				throw new BuildException("Unable to load MSVC environment: " + location + " " + arch, e);
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				throw new BuildException(e);
			}finally {
				if(script!=null)
					script.delete();
			}
		});
	}

	private static final Map<String,Boolean> msvcAvailability = new ConcurrentHashMap<>();

	/** Whether Visual Studio with C++ tools for the given architecture (x64/arm64) is installed. */
	static boolean isMsvcAvailable(String targetArch) {
		return msvcAvailability.computeIfAbsent(targetArch, a->findVcvarsall(a)!=null);
	}

	private static File findVcvarsall(String targetArch) {
		String programFiles = System.getenv("ProgramFiles(x86)");
		if(programFiles==null)
			programFiles = "C:\\Program Files (x86)";
		File vswhere = new File(programFiles, "Microsoft Visual Studio\\Installer\\vswhere.exe");
		if(!vswhere.isFile())
			return null;
		String component = "arm64".equals(targetArch) ? "Microsoft.VisualStudio.Component.VC.Tools.ARM64" : "Microsoft.VisualStudio.Component.VC.Tools.x86.x64";
		try {
			Process process = new ProcessBuilder(vswhere.getAbsolutePath(), "-latest", "-products", "*", "-requires", component, "-property", "installationPath")
					.redirectError(ProcessBuilder.Redirect.to(new File("NUL"))).start();
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				byte[] buffer = new byte[4096];
				int n;
				while((n = in.read(buffer))>0)
					out.write(buffer, 0, n);
			}
			process.waitFor();
			for(String line : new String(out.toByteArray(), StandardCharsets.UTF_8).split("\\r?\\n")) {
				line = line.trim();
				if(!line.isEmpty()) {
					File vcvarsall = new File(line, "VC\\Auxiliary\\Build\\vcvarsall.bat");
					if(vcvarsall.isFile())
						return vcvarsall;
				}
			}
		} catch (IOException e) {
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
		}
		return null;
	}

	/**
	 * Finds the MinGW toolchain Qt was built with: reads the compiler version from
	 * &lt;kit&gt;/mkspecs/qconfig.pri and looks for &lt;Qt&gt;/Tools/&lt;mingw|llvm-mingw&gt;&lt;major&gt;&lt;minor&gt;*_64.
	 */
	private static File findMinGW(Kind kind, File qtKitDir) {
		if(qtKitDir==null)
			return null;
		Properties qconfig = new Properties();
		try(FileInputStream fis = new FileInputStream(new File(qtKitDir, "mkspecs\\qconfig.pri"))){
			qconfig.load(fis);
		} catch (IOException e) {
			return null;
		}
		String compiler = kind==Kind.mingw ? "GCC" : "CLANG";
		String major = qconfig.getProperty("QT_" + compiler + "_MAJOR_VERSION", "").trim();
		String minor = qconfig.getProperty("QT_" + compiler + "_MINOR_VERSION", "").trim();
		if(major.isEmpty())
			return null;
		File toolsDir = new File(qtKitDir.getAbsoluteFile().getParentFile().getParentFile(), "Tools");
		String prefix = kind.id() + major + minor;
		File[] candidates = toolsDir.listFiles(f->f.isDirectory() && f.getName().startsWith(prefix) && f.getName().endsWith("_64"));
		if(candidates==null || candidates.length==0)
			return null;
		Arrays.sort(candidates);
		return candidates[candidates.length-1];
	}

	/** Process environment (copy of the current one) with the toolchain of the build target or of the host tools applied. */
	static Map<String,String> environment(Project project, boolean tools) {
		Map<String,String> env = new TreeMap<>(String.CASE_INSENSITIVE_ORDER);
		env.putAll(System.getenv());
		apply(project, env, tools);
		return env;
	}

	/** Applies the toolchain of the build target or of the host tools to the given process environment. */
	static void apply(Project project, Map<String,String> env, boolean tools) {
		if(project==null)
			return;
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
		String id = AntUtil.getPropertyAsString(propertyHelper, tools ? TOOLS_PROPERTY : PROPERTY);
		Toolchain toolchain = fromId(id);
		if(toolchain!=null)
			toolchain.apply(env);
		applyJavaTarget(project, env);
		applyVulkan(project, env, tools);
	}

	/** Vulkan SDK of the build target: vulkan.home@&lt;spec&gt;[-&lt;version&gt;] (platform.properties), set by ForeachVersionTask. */
	static final String VULKAN_HOME_PROPERTY = "qtjambi.vulkan.home";

	/**
	 * Value of {@link #VULKAN_HOME_PROPERTY} for targets that use the Vulkan headers of their own toolchain
	 * (Android: NDK sysroot): no Vulkan SDK from vulkan.home or the environment.
	 */
	static final String NO_VULKAN_SDK = "-";

	/**
	 * VULKAN_HOME (configure.pri, CMake build) and VULKAN_SDK (Qt's Vulkan detection of qmake and CMake):
	 * from vulkan.home@&lt;spec&gt; (target only), else property vulkan.home, else the environment
	 * (VULKAN_HOME, VULKAN_SDK). A property wins over the environment. With {@link #NO_VULKAN_SDK}
	 * (Android without vulkan.home@&lt;spec&gt;) both variables are removed. Without any of them and without
	 * system headers (/usr/include/vulkan; always on Windows) the Khronos Vulkan headers are provided by {@link VulkanHeaders}.
	 */
	static void applyVulkan(Project project, Map<String,String> env, boolean tools) {
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
		String vulkan = tools ? null : AntUtil.getPropertyAsString(propertyHelper, VULKAN_HOME_PROPERTY);
		if(NO_VULKAN_SDK.equals(vulkan)) {
			removeEnv(env, "VULKAN_HOME");
			removeEnv(env, "VULKAN_SDK");
			return;
		}
		if(vulkan==null || vulkan.isEmpty())
			vulkan = AntUtil.getPropertyAsString(propertyHelper, "vulkan.home");
		if(vulkan!=null && !vulkan.isEmpty()) {
			putEnv(env, "VULKAN_HOME", vulkan);
			putEnv(env, "VULKAN_SDK", vulkan);
		}else if(getEnv(env, "VULKAN_HOME")==null) {
			vulkan = getEnv(env, "VULKAN_SDK");
			if(vulkan!=null && !vulkan.isEmpty()) {
				putEnv(env, "VULKAN_HOME", vulkan);
			}else if(!VulkanHeaders.systemHeadersPresent()) {
				// no Vulkan SDK and no system headers (always on Windows): the Khronos headers from resources/vulkan
				vulkan = VulkanHeaders.ensure(project);
				if(vulkan!=null) {
					putEnv(env, "VULKAN_HOME", vulkan);
					putEnv(env, "VULKAN_SDK", vulkan);
				}
			}
		}
	}

	/**
	 * Sets JAVA_HOME_TARGET and JAVA_OSARCH_TARGET as determined by the build initialization,
	 * so that qmake does not depend on (possibly quoted or missing) JAVA_HOME of the calling shell.
	 */
	static void applyJavaTarget(Project project, Map<String,String> env) {
		if(project==null)
			return;
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
		String javaHome = AntUtil.getPropertyAsString(propertyHelper, Constants.JAVA_HOME_TARGET);
		if(javaHome!=null && !javaHome.isEmpty())
			putEnv(env, "JAVA_HOME_TARGET", javaHome);
		String osArch = AntUtil.getPropertyAsString(propertyHelper, Constants.JAVA_OSARCH_TARGET);
		if(osArch!=null && !osArch.isEmpty())
			putEnv(env, "JAVA_OSARCH_TARGET", osArch);
	}

	/** Environment lookup ignoring the case of the name (Windows). */
	static String getEnv(Map<String,String> env, String name) {
		String value = env.get(name);
		if(value!=null)
			return value;
		for(Map.Entry<String,String> entry : env.entrySet()) {
			if(entry.getKey().equalsIgnoreCase(name))
				return entry.getValue();
		}
		return null;
	}

	/** Removes an environment variable in any case of its name (Windows). */
	static void removeEnv(Map<String,String> env, String name) {
		env.keySet().removeIf(key->key.equalsIgnoreCase(name));
	}

	/** Sets an environment variable replacing any variable whose name differs only in case (Windows). */
	static void putEnv(Map<String,String> env, String name, String value) {
		String existing = null;
		for(String key : env.keySet()) {
			if(key.equalsIgnoreCase(name)) {
				existing = key;
				break;
			}
		}
		if(existing!=null && !existing.equals(name)) {
			env.remove(existing);
			env.put(existing, value);
		}else {
			env.put(name, value);
		}
	}
}
