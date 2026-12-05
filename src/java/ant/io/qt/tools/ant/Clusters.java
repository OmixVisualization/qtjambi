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

package io.qt.tools.ant;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.TreeMap;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;

/**
 * Clusters of configurations (cluster(&lt;name&gt;), see build.properties): the configurations of a cluster are built
 * and tested one after another, the clusters run in parallel (one ant process each, see ForeachVersionTask).
 * An entry of a cluster is a token of -Dplatform (configuration, group, macos-x64, native, all), a host as in
 * host@&lt;spec&gt; (e.g. ssh:ov023, wsl:Ubuntu-22.04) or local (this machine, WSL included). A host entry selects
 * the configurations built there (host@&lt;spec&gt;), in a run of tests only those tested there
 * (test.host@&lt;spec&gt;, default host@&lt;spec&gt;). Platform entries take precedence over host entries, otherwise
 * the first cluster by name wins; configurations of no cluster form the cluster default.
 * Building and testing can be clustered differently: build.cluster(&lt;name&gt;) for building,
 * test.cluster(&lt;name&gt;) for runs of tests only, each instead of cluster(&lt;name&gt;) if given.
 */
final class Clusters {
	private Clusters() {}

	/** Set on the ant call of a cluster: no further clustering there. */
	static final String CLUSTER_PROPERTY = "qtjambi.cluster";
	/** Cluster definitions for building and testing: cluster(&lt;name&gt;). */
	static final String PREFIX = "cluster";
	/** Cluster definitions for building only (instead of cluster(*)): build.cluster(&lt;name&gt;). */
	static final String BUILD_PREFIX = "build.cluster";
	/** Cluster definitions for runs of tests only (instead of cluster(*)): test.cluster(&lt;name&gt;). */
	static final String TEST_PREFIX = "test.cluster";
	/** Cluster of the configurations not named by any cluster. */
	static final String DEFAULT = "default";

	/**
	 * The cluster definitions: name -&gt; entries (files, overridden by ant properties); for building
	 * build.cluster(*), for runs of tests only test.cluster(*), without such definitions cluster(*).
	 */
	static Map<String,List<String>> definitions(Project project, boolean testsOnly) {
		Map<String,List<String>> result = definitions(project, testsOnly ? TEST_PREFIX : BUILD_PREFIX);
		return result.isEmpty() ? definitions(project, PREFIX) : result;
	}

	private static Map<String,List<String>> definitions(Project project, String prefix) {
		Map<String,String> values = new TreeMap<>();
		Properties files = PlatformProperties.load(project);
		for(String key : files.stringPropertyNames()) {
			String name = clusterName(prefix, key);
			if(name!=null)
				values.put(name, files.getProperty(key));
		}
		for(Map.Entry<String,Object> entry : project.getProperties().entrySet()) {
			String name = clusterName(prefix, entry.getKey());
			if(name!=null)
				values.put(name, String.valueOf(entry.getValue()));
		}
		Map<String,List<String>> result = new LinkedHashMap<>();
		for(Map.Entry<String,String> entry : values.entrySet()) {
			String name = entry.getKey().trim();
			if(name.isEmpty() || !name.matches("[A-Za-z0-9_.-]+"))
				throw new BuildException("Invalid cluster name '" + entry.getKey() + "' (" + prefix + "(<name>): letters, digits, '_', '.', '-')");
			List<String> entries = new ArrayList<>();
			for(String item : entry.getValue().split("[\\,\\;\\ ]")) {
				item = item.trim();
				if(!item.isEmpty())
					entries.add(item);
			}
			if(!entries.isEmpty())
				result.put(name, entries);
		}
		return result;
	}

	/** The name of a cluster definition &lt;prefix&gt;(&lt;name&gt;), null for other keys. */
	private static String clusterName(String prefix, String key) {
		if(key.length()>prefix.length()+1 && key.startsWith(prefix + "(") && key.endsWith(")"))
			return key.substring(prefix.length()+1, key.length()-1);
		return null;
	}

	/**
	 * The selected configurations by cluster, as tokens for -Dplatform of the cluster's ant call (in the order of
	 * -Dplatform; macos-x64 and the like are kept); only clusters with configurations. Empty without definitions.
	 * @param testsOnly whether the run only tests: host entries then select by test host
	 */
	static Map<String,List<String>> assign(Project project, PlatformSelection selection, boolean testsOnly) {
		Map<String,List<String>> definitions = definitions(project, testsOnly);
		Map<String,List<String>> result = new LinkedHashMap<>();
		if(definitions.isEmpty() || selection==null)
			return result;
		Set<String> handled = new HashSet<>();
		for(String token : selection.tokens()) {
			for(String spec : PlatformSelection.specsOf(token)) {
				boolean isNative = spec.equals("native");
				if(!isNative && selection.isExcluded(spec, false))
					continue;
				// a token selecting only tested architectures (macos-x64, or a pattern like *-x64) is passed on as
				// those <spec>-<arch> tokens, otherwise the configuration itself
				List<String> targetTokens = new ArrayList<>();
				if(!isNative && !PlatformSelection.selects(token, spec) && PlatformSelection.TEST_ARCHS.containsKey(spec)) {
					for(String arch : PlatformSelection.TEST_ARCHS.get(spec)) {
						if(PlatformSelection.selectsTestArch(token, spec, arch))
							targetTokens.add(spec + "-" + arch);
					}
				}
				if(targetTokens.isEmpty())
					targetTokens.add(spec);
				String cluster = clusterOf(project, definitions, spec, isNative, testsOnly);
				for(String targetToken : targetTokens) {
					if(handled.add(targetToken))
						result.computeIfAbsent(cluster, k->new ArrayList<>()).add(targetToken);
				}
			}
		}
		return result;
	}

	private static String clusterOf(Project project, Map<String,List<String>> definitions, String spec, boolean isNative, boolean testsOnly) {
		// 1. platform entries
		for(Map.Entry<String,List<String>> definition : definitions.entrySet()) {
			for(String entry : definition.getValue()) {
				if(isHostEntry(entry))
					continue;
				PlatformSelection tokens;
				try {
					tokens = PlatformSelection.parse(entry);
				} catch (BuildException e) {
					throw new BuildException("cluster " + definition.getKey() + ": " + e.getMessage());
				}
				if(tokens!=null && tokens.matches(spec, isNative))
					return definition.getKey();
			}
		}
		// 2. host entries: the machine building (testing) the configuration
		String machine = isNative ? null : machine(project, spec, testsOnly);
		for(Map.Entry<String,List<String>> definition : definitions.entrySet()) {
			for(String entry : definition.getValue()) {
				if(isHostEntry(entry) && sameMachine(entry, machine))
					return definition.getKey();
			}
		}
		return DEFAULT;
	}

	private static boolean isHostEntry(String entry) {
		return entry.contains(":") || entry.equalsIgnoreCase("local");
	}

	/**
	 * The host of a configuration (host@&lt;spec&gt;, for tests test.host@&lt;spec&gt;), null for this machine. Of
	 * alternative hosts the reachable one (see {@link PlatformProperties#lookup}): a configuration whose host is down
	 * goes to the cluster of the host replacing it, an empty result (local) to the cluster of this machine.
	 */
	private static String machine(Project project, String spec, boolean testsOnly) {
		String host = testsOnly ? PlatformProperties.lookup(project, "test.host.", spec, null) : null;
		if(host==null)
			host = PlatformProperties.lookup(project, "host.", spec, null);
		return host==null || host.trim().isEmpty() ? null : host.trim();
	}

	private static boolean sameMachine(String entry, String machine) {
		boolean local = machine==null || machine.toLowerCase().startsWith("wsl:");
		if(entry.equalsIgnoreCase("local"))
			return local;
		if(machine==null)
			return false;
		String a = normalize(entry), b = normalize(machine);
		// ssh:ov023 also matches ssh:pedro@ov023 and vice versa
		return a.equals(b) || a.equals(withoutUser(b)) || withoutUser(a).equals(b);
	}

	private static String normalize(String host) {
		String result = host.trim().toLowerCase();
		if(result.startsWith("ssh:"))
			result = result.substring(4);
		return result;
	}

	private static String withoutUser(String host) {
		int idx = host.indexOf('@');
		return idx>=0 ? host.substring(idx+1) : host;
	}
}
