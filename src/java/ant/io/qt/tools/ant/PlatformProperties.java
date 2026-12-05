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
import java.io.FileInputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;
import java.util.concurrent.ConcurrentHashMap;

import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Build environment settings (documented in build.properties and tests.properties) from build.properties,
 * tests.properties and the optional, machine-specific platform.properties (not under version control) in the
 * project's base directory; later files override earlier ones, ant properties (e.g. -D) override all files.
 */
final class PlatformProperties {
	private PlatformProperties() {}

	/** Files read in this order; the optional platform.properties holds the settings of this machine. */
	static final String[] FILES = {"build.properties", "tests.properties", "platform.properties"};

	static Properties load(Project project) {
		return load(project.getBaseDir());
	}

	static Properties load(File baseDir) {
		Properties properties = new Properties();
		for(String name : FILES) {
			File file = new File(baseDir, name);
			if(file.isFile()) {
				try(FileInputStream fis = new FileInputStream(file)){
					properties.load(fis);
				} catch (IOException e) {
				}
			}
		}
		return properties;
	}

	/**
	 * Looks a setting up, see {@link #lookup(Project, Properties, String, String, String)}.
	 */
	static String lookup(Project project, String prefix, String spec, String versionStrg) {
		return lookup(project, load(project), prefix, spec, versionStrg);
	}

	/**
	 * Looks a setting up; keys may carry machine, platform and version selectors (see {@link SelectorKeys}),
	 * e.g. qtdir(ov021)@macos[6.8] or qtdir@linux-*,macos[6.8,6.12] (name: prefix without trailing dot).
	 * With spec, in this order the first rank with a matching key wins:
	 * <ol>
	 * <li>&lt;name&gt;(machines)@patterns[versions], &lt;name&gt;(machines)@patterns,</li>
	 * <li>&lt;name&gt;(machines)[versions], &lt;name&gt;(machines),</li>
	 * <li>&lt;name&gt;@patterns[versions] (a pattern matching spec, versions matching the version), &lt;name&gt;@patterns,</li>
	 * </ol>
	 * without spec: &lt;name&gt;[versions], &lt;name&gt;.
	 * The machine of a setting is the host of the configuration (see {@link #machine}): for test.* settings
	 * test.host@spec, otherwise (or without it) host@spec, without host this machine. Its names are matched
	 * by the machine patterns (see {@link #machineNames}); host, test.host and the like have no machine selectors.
	 * Among several matching keys of one rank the most specific wins: the pattern with the most characters besides
	 * wildcards (the spec itself before linux-*), then the machine pattern, then the longest version. Ant properties
	 * (e.g. -D on the command line) take precedence over the files.
	 * A path setting (see {@link #PATH_SETTINGS}) may list alternatives separated by '|': the first one existing on
	 * the machine is used, if none exists the last one (e.g. a JDK to be provided, temurin:25).
	 * A host setting (host, test.host, build.host) may list alternative hosts separated by '|', local meaning this
	 * machine: the first reachable one is used (see {@link #hostAlternative}); for local the result is empty.
	 * @param versionStrg Qt version (major.minor or major.minor.patch); null: the version of the current build (qt.version), if known
	 */
	static String lookup(Project project, Properties properties, String prefix, String spec, String versionStrg) {
		return lookup(project, properties, prefix, spec, versionStrg, true);
	}

	/**
	 * All alternatives of a host setting (host., test.host.) as written, without checking which one is reachable;
	 * local included. Empty if not set.
	 */
	static List<String> lookupHostAlternatives(Project project, String prefix, String spec, String versionStrg) {
		return hostAlternatives(lookup(project, load(project), prefix, spec, versionStrg, false));
	}

	/**
	 * Looks a setting of a configuration up as if its machine were the given host (URL, null or local for this
	 * machine) instead of the one chosen by host@spec / test.host@spec, e.g. the working directory on each
	 * alternative host.
	 */
	static String lookupOnMachine(Project project, String prefix, String spec, String versionStrg, String machineUrl) {
		Properties properties = load(project);
		if(versionStrg==null || versionStrg.isEmpty()) {
			versionStrg = project.getProperty("qt.version");
			if(versionStrg==null || versionStrg.isEmpty())
				versionStrg = project.getProperty("qtjambi.jar.version");
		}
		String base = base(prefix);
		String machine = machineUrl==null || isLocalHost(machineUrl) ? null : machineUrl.trim();
		List<String> names = machineNames(machine);
		String value = selected(project, properties, base, spec, names, versionStrg, true, true);
		if(value==null)
			value = selected(project, properties, base, spec, names, versionStrg, true, false);
		if(value==null)
			value = selected(project, properties, base, spec, null, versionStrg, false, true);
		return alternative(project, base, spec, machine, value);
	}

	private static String lookup(Project project, Properties properties, String prefix, String spec, String versionStrg, boolean resolve) {
		if(versionStrg==null || versionStrg.isEmpty()) {
			versionStrg = project.getProperty("qt.version");
			if(versionStrg==null || versionStrg.isEmpty())
				versionStrg = project.getProperty("qtjambi.jar.version");
		}
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
		String base = base(prefix);
		if(spec==null) {
			String value = selected(project, properties, base, null, null, versionStrg, false, false);
			if(value==null)
				value = plain(propertyHelper, properties, base);
			return resolve ? alternative(project, base, null, null, value) : value;
		}
		String machine = null;
		List<String> names = null;
		if(!MACHINE_SETTINGS.contains(base)) {
			machine = machine(project, properties, base, spec, versionStrg);
			names = machineNames(machine);
		}
		String value = null;
		if(names!=null) {
			value = selected(project, properties, base, spec, names, versionStrg, true, true);
			if(value==null)
				value = selected(project, properties, base, spec, names, versionStrg, true, false);
		}
		if(value==null)
			value = selected(project, properties, base, spec, null, versionStrg, false, true);
		return resolve ? alternative(project, base, spec, machine, value) : value;
	}

	/** Settings determining the machine of a configuration: no machine selectors. */
	private static final Set<String> MACHINE_SETTINGS = new HashSet<>(Arrays.asList("host", "test.host", "build.host"));

	/** Settings holding a path (on the machine of the configuration): alternatives separated by '|' are allowed. */
	static final Set<String> PATH_SETTINGS = new HashSet<>(Arrays.asList("qtdir", "test.qtdir", "target.qtdir", "qmake", "sysroot",
			"ndk", "host.javahome", "test.javahome", "java.home", "vulkan.home", "android.sdk", "test.android.sdk"));

	/**
	 * The host URL of the machine a setting of the configuration applies to, null for this machine: for test.*
	 * settings test.host@spec, otherwise (or without it) host@spec; for a test architecture (macos-x64) also those of
	 * its configuration (macos).
	 */
	static String machine(Project project, Properties properties, String base, String spec, String versionStrg) {
		List<String> specs = new ArrayList<>();
		specs.add(spec);
		String archSpec = PlatformSelection.testArchSpec(spec);
		if(archSpec!=null)
			specs.add(archSpec);
		List<String> prefixes = base.startsWith("test.") ? Arrays.asList("test.host.", "host.") : Arrays.asList("host.");
		for(String prefix : prefixes) {
			for(String s : specs) {
				String url = lookup(project, properties, prefix, s, versionStrg);
				// empty: the setting chose this machine (local), no fallback to host@spec
				if(url!=null)
					return url.trim().isEmpty() ? null : url.trim();
			}
		}
		return null;
	}

	/**
	 * Names of a machine matched by machine selectors: ssh:[user@]ov021[:port] ov021 (with domain also the name
	 * before the first dot), wsl:Ubuntu-22.04 Ubuntu-22.04, this machine (no host) local and its computer name.
	 */
	static List<String> machineNames(String url) {
		List<String> names = new ArrayList<>();
		if(url==null || url.trim().isEmpty()) {
			names.add("local");
			String computer = localName();
			if(computer!=null)
				names.add(computer);
			return names;
		}
		url = url.trim();
		int idx = url.indexOf(':');
		String scheme = idx>0 ? url.substring(0, idx).toLowerCase() : "";
		String address = idx>0 ? url.substring(idx+1) : url;
		if(address.startsWith("//"))
			address = address.substring(2);
		while(address.endsWith("/"))
			address = address.substring(0, address.length()-1);
		if(scheme.equals("ssh")) {
			int at = address.lastIndexOf('@');
			if(at>=0)
				address = address.substring(at+1);
			if(address.matches("[^:]+:\\d+"))
				address = address.substring(0, address.indexOf(':'));
			names.add(address);
			if(address.contains(".") && !address.matches("[\\d.]+"))
				names.add(address.substring(0, address.indexOf('.')));
		}else {
			names.add(address);
		}
		return names;
	}

	private static String localName;

	/** Computer name of this machine, null if unknown. */
	private static synchronized String localName() {
		if(localName==null) {
			String name = System.getenv("COMPUTERNAME");
			if(name==null || name.isEmpty())
				name = System.getenv("HOSTNAME");
			if(name==null || name.isEmpty()) {
				try {
					name = java.net.InetAddress.getLocalHost().getHostName();
				} catch (IOException | RuntimeException e) {
					name = "";
				}
			}
			if(name.contains(".") && !name.matches("[\\d.]+"))
				name = name.substring(0, name.indexOf('.'));
			localName = name;
		}
		return localName.isEmpty() ? null : localName;
	}

	/** Existence of paths on machines (host URL or local|path), checked once per JVM. */
	private static final Map<String,Boolean> existing = new ConcurrentHashMap<>();
	/** Choices already logged. */
	private static final Set<String> logged = ConcurrentHashMap.newKeySet();

	/**
	 * The first alternative (separated by '|') of a path setting existing on the machine, if none exists the last one;
	 * other values unchanged.
	 */
	private static String alternative(Project project, String base, String spec, String machine, String value) {
		if(value!=null && MACHINE_SETTINGS.contains(base))
			return hostAlternative(project, base, spec, value);
		if(value==null || value.indexOf('|')<0 || !PATH_SETTINGS.contains(base))
			return value;
		List<String> alternatives = new ArrayList<>();
		for(String item : value.split("\\|")) {
			if(!item.trim().isEmpty())
				alternatives.add(item.trim());
		}
		if(alternatives.isEmpty())
			return null;
		String result = alternatives.get(alternatives.size()-1);
		String reason = "none of the others exists";
		for(String path : alternatives.subList(0, alternatives.size()-1)) {
			if(exists(machine, path)) {
				result = path;
				reason = "exists";
				break;
			}
		}
		String where = machine==null ? "this machine" : machine;
		if(logged.add(base + "|" + spec + "|" + where + "|" + value))
			project.log(base + (spec==null ? "" : "@" + spec) + ": " + result + " (" + reason + " on " + where + "; alternatives " + value + ")", Project.MSG_INFO);
		return result;
	}

	private static boolean exists(String machine, String path) {
		return existing.computeIfAbsent((machine==null ? "local" : machine) + "|" + path, k->{
			try {
				CrossHost host = machine==null ? null : CrossHost.parse(machine);
				return host==null ? new File(path).exists() : host.hostFileExists(path);
			} catch (RuntimeException e) {
				return false;
			}
		});
	}

	/** Host alternative meaning this machine, e.g. host@windows-mingw-x64=ssh:ov025|local */
	static final String LOCAL_HOST = "local";

	/**
	 * Choices among alternative hosts made by this build, passed on to the ant calls of the clusters
	 * (ForeachVersionTask copies the user properties), so that all of them use the hosts the configurations were
	 * assigned to: entries &lt;alternatives&gt;=&lt;choice&gt;, URL-encoded, separated by commas.
	 */
	static final String RESOLVED_HOSTS_PROPERTY = "qtjambi.hosts.resolved";

	/** Seconds to wait for an alternative host to answer: host.timeout, default 10. */
	static final String HOST_TIMEOUT = "host.timeout";

	/** Choices among alternative hosts (normalized alternatives -&gt; chosen alternative), once per JVM. */
	private static final Map<String,String> resolvedHosts = new ConcurrentHashMap<>();
	/** Reachability of hosts by URL, checked once per JVM. */
	private static final Map<String,Boolean> reachableHosts = new ConcurrentHashMap<>();

	/** The alternatives of a host setting (separated by '|'), trimmed. */
	static List<String> hostAlternatives(String value) {
		List<String> alternatives = new ArrayList<>();
		if(value!=null) {
			for(String item : value.split("\\|")) {
				if(!item.trim().isEmpty())
					alternatives.add(item.trim());
			}
		}
		return alternatives;
	}

	static boolean isLocalHost(String alternative) {
		return LOCAL_HOST.equalsIgnoreCase(alternative.trim());
	}

	/**
	 * The host of a host setting listing alternatives separated by '|' (e.g. ssh:ov025|ssh:ov008|local): the first
	 * reachable one; if none is reachable the first one (which then fails as a single host would). local is always
	 * reachable; a wsl: host is not usable on other systems than Windows. The choice is made once per build and
	 * passed on to the ant calls of the clusters ({@link #RESOLVED_HOSTS_PROPERTY}). Returns "" for local.
	 */
	private static String hostAlternative(Project project, String base, String spec, String value) {
		List<String> alternatives = hostAlternatives(value);
		if(alternatives.isEmpty())
			return null;
		if(alternatives.size()==1)
			return isLocalHost(alternatives.get(0)) ? "" : alternatives.get(0);
		String key = String.join("|", alternatives);
		String choice = resolvedHosts.get(key);
		if(choice==null) {
			String inherited = inheritedHosts(project).get(key);
			if(inherited!=null && alternatives.contains(inherited)) {
				choice = inherited;
				resolvedHosts.putIfAbsent(key, choice);
			}
		}
		if(choice==null) {
			// one check at a time: concurrent lookups of the same alternatives wait for the first one
			synchronized(resolvedHosts) {
				choice = resolvedHosts.get(key);
				if(choice==null) {
					List<String> unreachable = new ArrayList<>();
					for(String alternative : alternatives) {
						if(isReachable(project, alternative)) {
							choice = alternative;
							break;
						}
						unreachable.add(alternative);
					}
					String setting = base + (spec==null ? "" : "@" + spec);
					if(choice==null) {
						choice = alternatives.get(0);
						project.log(setting + ": none of " + key + " is reachable, using " + choice, Project.MSG_WARN);
					}else if(unreachable.isEmpty()) {
						project.log(setting + ": " + choice + " (alternatives " + key + ")", Project.MSG_INFO);
					}else {
						project.log(setting + ": " + choice + " (not reachable: " + String.join(", ", unreachable) + ")", Project.MSG_WARN);
					}
					resolvedHosts.put(key, choice);
					publishResolvedHosts(project);
				}
			}
		}
		return isLocalHost(choice) ? "" : choice;
	}

	private static boolean isReachable(Project project, String alternative) {
		if(isLocalHost(alternative))
			return true;
		return reachableHosts.computeIfAbsent(alternative, url->{
			try {
				CrossHost host = CrossHost.parse(url);
				if(host==null)
					return false; // e.g. wsl: on Linux or macOS
				int timeout = 10;
				String value = lookup(project, HOST_TIMEOUT, null, null);
				if(value!=null) {
					try {
						timeout = Math.max(1, Integer.parseInt(value.trim()));
					} catch (NumberFormatException e) {
						project.log(HOST_TIMEOUT + ": not a number of seconds: " + value, Project.MSG_WARN);
					}
				}
				project.log("Checking whether " + url + " is reachable", Project.MSG_VERBOSE);
				return host.isReachable(timeout);
			} catch (RuntimeException e) {
				project.log("Host " + url + " not usable: " + e.getMessage(), Project.MSG_WARN);
				return false;
			}
		});
	}

	/** The choices passed on by the build starting this one (cluster). */
	private static Map<String,String> inheritedHosts(Project project) {
		Map<String,String> result = new TreeMap<>();
		String value = project.getProperty(RESOLVED_HOSTS_PROPERTY);
		if(value==null || value.isEmpty())
			return result;
		try {
			for(String entry : value.split(",")) {
				int idx = entry.indexOf('=');
				if(idx>0)
					result.put(java.net.URLDecoder.decode(entry.substring(0, idx), "UTF-8"), java.net.URLDecoder.decode(entry.substring(idx+1), "UTF-8"));
			}
		} catch (java.io.UnsupportedEncodingException | IllegalArgumentException e) {
			project.log(RESOLVED_HOSTS_PROPERTY + ": unreadable, hosts are checked again (" + e.getMessage() + ")", Project.MSG_WARN);
		}
		return result;
	}

	private static void publishResolvedHosts(Project project) {
		Map<String,String> all = inheritedHosts(project);
		all.putAll(resolvedHosts);
		StringBuilder value = new StringBuilder();
		try {
			for(Map.Entry<String,String> entry : all.entrySet()) {
				if(value.length()>0)
					value.append(',');
				value.append(java.net.URLEncoder.encode(entry.getKey(), "UTF-8")).append('=').append(java.net.URLEncoder.encode(entry.getValue(), "UTF-8"));
			}
		} catch (java.io.UnsupportedEncodingException e) {
			return;
		}
		project.setUserProperty(RESOLVED_HOSTS_PROPERTY, value.toString());
	}

	/** The name of a setting given by its prefix ("host." or "host"): host */
	static String base(String prefix) {
		return prefix.endsWith(".") ? prefix.substring(0, prefix.length()-1) : prefix;
	}

	/** The key of a setting for one configuration, e.g. host@linux-x64 for prefix "host." (as for -D). */
	static String key(String prefix, String spec) {
		return base(prefix) + "@" + spec;
	}

	private static String plain(PropertyHelper propertyHelper, Properties properties, String key) {
		// ant properties (e.g. -D on the command line) take precedence over the files
		String value = AntUtil.getPropertyAsString(propertyHelper, key);
		if(value==null || value.isEmpty())
			value = properties.getProperty(key);
		return value==null || value.isEmpty() ? null : value;
	}

	/**
	 * The value of the most specific key &lt;base&gt;[(machines)][@patterns][[versions]] of one rank, keys with versions
	 * matching the version before those without versions.
	 * @param withMachine only keys with machine patterns matching one of the names, otherwise only keys without
	 * @param withPlatform only keys with platform patterns matching platform, otherwise only keys without
	 */
	private static String selected(Project project, Properties properties, String base, String platform, List<String> names, String version, boolean withMachine, boolean withPlatform) {
		String value = selected(project, properties, base, platform, names, version, withMachine, withPlatform, true);
		return value!=null ? value : selected(project, properties, base, platform, names, version, withMachine, withPlatform, false);
	}

	private static String selected(Project project, Properties properties, String base, String platform, List<String> names, String version, boolean withMachine, boolean withPlatform, boolean withVersion) {
		if(withVersion && version==null)
			return null;
		if((withPlatform && platform==null) || (withMachine && names==null))
			return null;
		String best = null;
		int bestPlatform = -1, bestMachine = -1, bestVersion = -1;
		List<Map.Entry<String,String>> candidates = new ArrayList<>();
		// ant properties first: they win among equally specific keys
		for(Map.Entry<String,Object> entry : new TreeMap<>(project.getProperties()).entrySet()) {
			if(entry.getKey().startsWith(base) && entry.getValue()!=null)
				candidates.add(new java.util.AbstractMap.SimpleEntry<>(entry.getKey(), String.valueOf(entry.getValue())));
		}
		for(String key : new TreeSet<>(properties.stringPropertyNames())) {
			if(key.startsWith(base))
				candidates.add(new java.util.AbstractMap.SimpleEntry<>(key, properties.getProperty(key)));
		}
		for(Map.Entry<String,String> candidate : candidates) {
			if(candidate.getValue()==null || candidate.getValue().isEmpty())
				continue;
			SelectorKeys.Key key = SelectorKeys.parse(candidate.getKey());
			if(key==null || !key.base.equals(base))
				continue;
			if((key.machines!=null)!=withMachine || (key.platforms!=null)!=withPlatform || (key.versions!=null)!=withVersion)
				continue;
			int platformScore = withPlatform ? SelectorKeys.matchPlatform(platform, key.platforms) : 0;
			int machineScore = withMachine ? SelectorKeys.matchMachine(names, key.machines) : 0;
			int versionScore = withVersion ? SelectorKeys.matchVersion(version, key.versions) : 0;
			if(platformScore<0 || machineScore<0 || versionScore<0)
				continue;
			if(best==null || platformScore>bestPlatform
					|| (platformScore==bestPlatform && (machineScore>bestMachine
							|| (machineScore==bestMachine && versionScore>bestVersion)))) {
				best = candidate.getValue();
				bestPlatform = platformScore;
				bestMachine = machineScore;
				bestVersion = versionScore;
			}
		}
		return best;
	}
}
