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
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import org.apache.tools.ant.BuildException;

/**
 * Selection of build configurations by property <code>platform</code>, e.g. <code>-Dplatform=linux-x64,windows-arm64</code>.
 * Tokens: a configuration (see {@link #SPECS}), an operating system group (windows, linux, android, macos, ios),
 * a shortcut (see {@link #ALIASES}: android64, android32, windows64, msvc, mingw), a pattern with * and ?
 * matching configuration names (e.g. <code>*-x64</code>, <code>android-*</code>),
 * <code>native</code> (the configuration of this machine) or <code>all</code>.
 * <code>no-&lt;configuration, group or native&gt;</code> excludes configurations from the others, wherever it
 * stands, e.g. <code>all,no-windows-mingw-x64</code> or <code>windows,android,no-android-x86</code>.
 * <p>Universal configurations (macos) are always built for all their architectures, but their tests can be
 * selected per architecture: <code>macos-arm64</code> and <code>macos-x64</code> select macos and restrict its
 * tests to that architecture (see {@link #testArchs(String, boolean)}); <code>no-macos-x64</code> skips the x64 tests.
 */
final class PlatformSelection {
	/** The property selecting the configurations: -Dplatform=&lt;tokens&gt;. */
	static final String PROPERTY = "platform";
	/** Former name of {@link #PROPERTY}: refused instead of ignored (which would build all configurations). */
	private static final String FORMER_PROPERTY = "target";

	/** The value of {@link #PROPERTY}, null if not set; fails with -Dtarget (renamed to -Dplatform). */
	static String value(org.apache.tools.ant.Project project) {
		String former = project.getProperty(FORMER_PROPERTY);
		if(former!=null)
			throw new BuildException("-D" + FORMER_PROPERTY + " has been renamed to -D" + PROPERTY + ": use -D" + PROPERTY + "=" + former);
		return AntUtil.getPropertyAsString(org.apache.tools.ant.PropertyHelper.getPropertyHelper(project), PROPERTY);
	}

	/** Known build configurations and their Qt kit directory names (first existing one is used). */
	static final Map<String,List<String>> SPECS;
	static {
		Map<String,List<String>> specs = new LinkedHashMap<>();
		specs.put("windows-x64", Arrays.asList("msvc2022_64", "msvc2019_64"));
		specs.put("windows-arm64", Arrays.asList("msvc2022_arm64", "msvc2019_arm64"));
		specs.put("windows-mingw-x64", Arrays.asList("mingw_64", "mingw81_64"));
		specs.put("windows-llvm-mingw-x64", Arrays.asList("llvm-mingw_64"));
		specs.put("linux-x64", Arrays.asList("gcc_64"));
		specs.put("linux-arm64", Arrays.asList("gcc_arm64"));
		specs.put("macos", Arrays.asList("macos", "clang_64"));
		specs.put("ios", Arrays.asList("ios"));
		specs.put("android-arm64", Arrays.asList("android_arm64_v8a"));
		specs.put("android-arm", Arrays.asList("android_armv7"));
		specs.put("android-x64", Arrays.asList("android_x86_64"));
		specs.put("android-x86", Arrays.asList("android_x86"));
		SPECS = Collections.unmodifiableMap(specs);
	}
	private static final Set<String> GROUPS = new LinkedHashSet<>(Arrays.asList("all", "native", "windows", "linux", "android", "macos", "ios"));
	/** Shortcuts for sets of configurations across the operating system groups. */
	static final Map<String,List<String>> ALIASES;
	static {
		Map<String,List<String>> aliases = new LinkedHashMap<>();
		aliases.put("android64", Arrays.asList("android-arm64", "android-x64"));
		aliases.put("android32", Arrays.asList("android-arm", "android-x86"));
		aliases.put("windows64", Arrays.asList("windows-x64", "windows-mingw-x64", "windows-llvm-mingw-x64"));
		aliases.put("msvc", Arrays.asList("windows-x64", "windows-arm64"));
		aliases.put("mingw", Arrays.asList("windows-mingw-x64", "windows-llvm-mingw-x64"));
		ALIASES = Collections.unmodifiableMap(aliases);
	}

	/** Whether a token is a pattern with the wildcards * and ? (e.g. *-x64, android-*, windows-*mingw*). */
	static boolean isPattern(String token) {
		return token.indexOf('*')>=0 || token.indexOf('?')>=0;
	}

	/**
	 * Whether a token (all, configuration, group, shortcut or pattern; not native) selects the configuration as a whole.
	 * A pattern is matched against the configuration names (see {@link #SPECS}).
	 */
	static boolean selects(String token, String spec) {
		if(token.equals("all") || token.equals(spec) || token.equals(group(spec)))
			return true;
		if(isPattern(token))
			return SelectorKeys.matches(spec, token);
		List<String> alias = ALIASES.get(token);
		return alias!=null && alias.contains(spec);
	}

	/**
	 * Whether a token selects only the tests of one architecture of a universal configuration: &lt;spec&gt;-&lt;arch&gt;
	 * or a pattern matching it (e.g. *-x64 selects macos-x64) but not the configuration name itself.
	 */
	static boolean selectsTestArch(String token, String spec, String arch) {
		String name = spec + "-" + arch;
		return token.equals(name) || (isPattern(token) && SelectorKeys.matches(name, token) && !SelectorKeys.matches(spec, token));
	}

	/** Whether a token selects the tests of any architecture of a universal configuration (see {@link #selectsTestArch}). */
	private static boolean selectsAnyTestArch(String token, String spec) {
		List<String> archs = TEST_ARCHS.get(spec);
		if(archs!=null) {
			for(String arch : archs) {
				if(selectsTestArch(token, spec, arch))
					return true;
			}
		}
		return false;
	}
	/**
	 * Architectures of universal configurations, tested separately (test JVM of that architecture, possibly on
	 * another machine, see RemoteAnt): token &lt;spec&gt;-&lt;arch&gt; selects the configuration and only these tests.
	 */
	static final Map<String,List<String>> TEST_ARCHS = Collections.singletonMap("macos", Arrays.asList("arm64", "x64"));

	/** Configuration of a test architecture token (e.g. macos for macos-x64), or null if it is none. */
	static String testArchSpec(String token) {
		for(Map.Entry<String,List<String>> entry : TEST_ARCHS.entrySet()) {
			for(String arch : entry.getValue()) {
				if(token.equals(entry.getKey() + "-" + arch))
					return entry.getKey();
			}
		}
		return null;
	}

	private final Set<String> tokens = new LinkedHashSet<>();
	/** Excluded configurations, groups or native (tokens no-&lt;name&gt;). */
	private final Set<String> excludes = new LinkedHashSet<>();

	/** Prefix of excluding tokens. */
	static final String EXCLUDE_PREFIX = "no-";

	private PlatformSelection() {}

	/** @return the selection or null if the property is not set */
	static PlatformSelection parse(String value) throws BuildException {
		if(value==null || value.trim().isEmpty())
			return null;
		PlatformSelection selection = new PlatformSelection();
		for(String token : value.split("[\\,\\;\\ \\+]")) {
			token = token.trim().toLowerCase();
			if(token.isEmpty())
				continue;
			boolean exclude = token.startsWith(EXCLUDE_PREFIX);
			String name = exclude ? token.substring(EXCLUDE_PREFIX.length()) : token;
			if(isPattern(name)) {
				// a pattern must match a configuration (or a tested architecture of one): a typo must not select nothing
				if(specsOf(name).isEmpty())
					throw new BuildException("Platform pattern '" + token + "' in -D" + PROPERTY + " matches no configuration. Configurations: "
							+ String.join(", ", SPECS.keySet()));
			}else if(!GROUPS.contains(name) && !SPECS.containsKey(name) && !ALIASES.containsKey(name) && testArchSpec(name)==null || (exclude && name.equals("all"))) {
				Set<String> valid = new LinkedHashSet<>(GROUPS);
				for(Map.Entry<String,List<String>> alias : ALIASES.entrySet())
					valid.add(alias.getKey() + " (" + String.join("+", alias.getValue()) + ")");
				valid.addAll(SPECS.keySet());
				for(Map.Entry<String,List<String>> entry : TEST_ARCHS.entrySet()) {
					for(String arch : entry.getValue())
						valid.add(entry.getKey() + "-" + arch + " (tests only)");
				}
				throw new BuildException("Unknown platform '" + token + "' in -D" + PROPERTY + ". Valid: " + String.join(", ", valid)
						+ ", each also as " + EXCLUDE_PREFIX + "<name> to exclude it (except all)");
			}
			(exclude ? selection.excludes : selection.tokens).add(name);
		}
		if(selection.tokens.isEmpty() && !selection.excludes.isEmpty())
			throw new BuildException("-D" + PROPERTY + "=" + value + " only excludes configurations; name the ones to exclude from, e.g. all,"
					+ EXCLUDE_PREFIX + selection.excludes.iterator().next());
		return selection.tokens.isEmpty() ? null : selection;
	}

	/** The no-&lt;name&gt; tokens. */
	List<String> excludeTokens() {
		List<String> result = new java.util.ArrayList<>();
		for(String exclude : excludes)
			result.add(EXCLUDE_PREFIX + exclude);
		return result;
	}

	/** Whether a configuration is excluded by a no-&lt;name&gt; token. */
	boolean isExcluded(String spec, boolean isNative) {
		for(String exclude : excludes) {
			if(!exclude.equals("all") && selects(exclude, spec))
				return true;
		}
		return isNative && excludes.contains("native");
	}

	/** Operating system group of a configuration, e.g. windows for windows-mingw-x64. */
	static String group(String spec) {
		int idx = spec.indexOf('-');
		return idx>0 ? spec.substring(0, idx) : spec;
	}

	boolean hasToken(String token) {
		return tokens.contains(token);
	}

	boolean matches(String spec, boolean isNative) {
		return position(spec, isNative)!=Integer.MAX_VALUE;
	}

	/**
	 * Position of the first token selecting the configuration: configurations are built and tested in the order
	 * of -Dplatform (within a group or all in the order of {@link #SPECS}); Integer.MAX_VALUE if not selected.
	 */
	int position(String spec, boolean isNative) {
		if(isExcluded(spec, isNative))
			return Integer.MAX_VALUE;
		int position = 0;
		for(String token : tokens) {
			if(selects(token, spec) || (isNative && token.equals("native"))
					|| selectsAnyTestArch(token, spec))
				return position;
			++position;
		}
		return Integer.MAX_VALUE;
	}

	/**
	 * Architectures whose tests run for a universal configuration (see {@link #TEST_ARCHS}): all of them if a
	 * token selects the configuration as a whole (all, macos, native on a Mac), otherwise those of its
	 * &lt;spec&gt;-&lt;arch&gt; tokens; without those of no-&lt;spec&gt;-&lt;arch&gt; tokens.
	 * @return null for configurations without separately tested architectures
	 */
	List<String> testArchs(String spec, boolean isNative) {
		List<String> archs = TEST_ARCHS.get(spec);
		if(archs==null)
			return null;
		boolean whole = false;
		for(String token : tokens)
			whole |= selects(token, spec) || (isNative && token.equals("native"));
		List<String> result = new java.util.ArrayList<>();
		for(String arch : archs) {
			boolean selected = whole, excluded = false;
			for(String token : tokens)
				selected |= selectsTestArch(token, spec, arch);
			for(String exclude : excludes)
				excluded |= selectsTestArch(exclude, spec, arch);
			if(selected && !excluded)
				result.add(arch);
		}
		return result;
	}

	/** Tokens in the order of -Dplatform. */
	List<String> tokens() {
		return new java.util.ArrayList<>(tokens);
	}

	/**
	 * Configurations selected by a token, in the order of {@link #SPECS} (native: the configuration of this
	 * machine is not known here, so the token is returned as it is).
	 */
	static List<String> specsOf(String token) {
		List<String> result = new java.util.ArrayList<>();
		if(token.equals("native")) {
			result.add(token);
		}else if(testArchSpec(token)!=null) {
			result.add(testArchSpec(token));
		}else {
			for(String spec : SPECS.keySet()) {
				if(selects(token, spec) || selectsAnyTestArch(token, spec))
					result.add(spec);
			}
		}
		return result;
	}

	/**
	 * Qt kit of a configuration in the given version directory, or null if it cannot be built on this machine.
	 * Linux configurations on Windows need a cross host (host@&lt;spec&gt;) or the former wrapper directory.
	 */
	static File kit(File versionDir, String spec, OSInfo osInfo, boolean crossHostConfigured) {
		String group = group(spec);
		switch(group) {
		case "windows":
			if(osInfo.os()!=OSInfo.OperationSystem.Windows)
				return null;
			break;
		case "macos":
		case "ios":
			if(osInfo.os()!=OSInfo.OperationSystem.MacOS)
				return null;
			break;
		default:
			break;
		}
		List<String> kitNames = SPECS.get(spec);
		for(String kitName : kitNames) {
			File kit = new File(versionDir, kitName);
			if(kit.isDirectory())
				return kit;
		}
		if("linux".equals(group) && crossHostConfigured)
			return new File(versionDir, kitNames.get(0));
		return null;
	}

	/** Configuration of a kit directory name, or null. */
	static String specOfKit(String kitName) {
		for(Map.Entry<String,List<String>> entry : SPECS.entrySet()) {
			if(entry.getValue().contains(kitName))
				return entry.getKey();
		}
		return null;
	}

	@Override
	public String toString() {
		List<String> all = new java.util.ArrayList<>(tokens);
		for(String exclude : excludes)
			all.add(EXCLUDE_PREFIX + exclude);
		return String.join(",", all);
	}
}
