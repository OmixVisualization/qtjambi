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
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Property keys with machine, platform and version selectors:
 * <pre>&lt;base&gt;[(&lt;machine pattern&gt;,...)][@&lt;platform pattern&gt;,...][[&lt;version&gt;,...]]</pre>
 * e.g. <code>qtdir(ov021)@macos[6.8]</code> or <code>qtdir@linux-*,macos[6.8,6.12]</code>. Lists are separated by commas
 * (without blanks).
 * <ul>
 * <li>A machine pattern matches a name of the machine a setting applies to (see {@link PlatformProperties}), e.g. ov021,
 * with the wildcards * and ?, case-insensitively.</li>
 * <li>A platform pattern matches a platform (e.g. linux-x64) with the wildcards * and ?.</li>
 * <li>A version matches the version itself and all versions starting with it followed by a dot
 * (6.8 matches 6.8 and 6.8.3, 6 matches all 6.x).</li>
 * </ul>
 * Used by platform.properties (see {@link PlatformProperties}) and maven.properties (see {@link MavenSettings}).
 */
final class SelectorKeys {
	private SelectorKeys() {}

	/** group 1: base, group 2: machine patterns (or null), group 3: platform patterns (or null), group 4: versions (or null) */
	private static final Pattern KEY = Pattern.compile("([^@\\[\\]()]+)(?:\\(([^@\\[\\]()]+)\\))?(?:@([^@\\[\\]()]+))?(?:\\[([^@\\[\\]()]+)\\])?");

	/** A key split into base and selectors; null if the key has no valid selector syntax. */
	static final class Key {
		final String key;
		final String base;
		/** null: for all machines */
		final String machines;
		/** null: for all platforms */
		final String platforms;
		/** null: for all versions */
		final String versions;
		private Key(String key, String base, String machines, String platforms, String versions) {
			this.key = key;
			this.base = base;
			this.machines = machines;
			this.platforms = platforms;
			this.versions = versions;
		}
	}

	static Key parse(String key) {
		Matcher matcher = KEY.matcher(key);
		if(!matcher.matches())
			return null;
		return new Key(key, matcher.group(1), matcher.group(2), matcher.group(3), matcher.group(4));
	}

	/**
	 * Specificity of the best matching machine pattern of the list for any of the machine's names: its number of
	 * characters without wildcards, -1 if none matches (and always -1 without known names). Case-insensitive.
	 */
	static int matchMachine(List<String> names, String patterns) {
		int best = -1;
		if(names!=null) {
			for(String pattern : split(patterns)) {
				for(String name : names) {
					if(matches(name.toLowerCase(), pattern.toLowerCase()))
						best = Math.max(best, pattern.replace("*", "").replace("?", "").length());
				}
			}
		}
		return best;
	}

	static List<String> split(String list) {
		List<String> result = new ArrayList<>();
		if(list!=null) {
			for(String item : list.split("[,;\\s]+")) {
				if(!item.isEmpty())
					result.add(item);
			}
		}
		return result;
	}

	/**
	 * Specificity of the best matching version of the list: its length, -1 if none matches
	 * (and always -1 without a known version).
	 */
	static int matchVersion(String version, String versions) {
		int best = -1;
		if(version!=null) {
			for(String selector : split(versions)) {
				if(version.equals(selector) || version.startsWith(selector+"."))
					best = Math.max(best, selector.length());
			}
		}
		return best;
	}

	static boolean matchesVersion(String version, String versions) {
		return matchVersion(version, versions)>=0;
	}

	/**
	 * Specificity of the best matching platform pattern of the list: its number of characters without wildcards,
	 * -1 if none matches (and always -1 without a known platform).
	 */
	static int matchPlatform(String platform, String patterns) {
		int best = -1;
		if(platform!=null) {
			for(String pattern : split(patterns)) {
				if(matches(platform, pattern))
					best = Math.max(best, pattern.replace("*", "").replace("?", "").length());
			}
		}
		return best;
	}

	static boolean matchesPlatform(String platform, String patterns) {
		return matchPlatform(platform, patterns)>=0;
	}

	/** Wildcards * and ?. */
	static boolean matches(String value, String pattern) {
		StringBuilder regex = new StringBuilder();
		for(char c : pattern.toCharArray()) {
			switch(c) {
			case '*': regex.append(".*"); break;
			case '?': regex.append('.'); break;
			default: regex.append(Pattern.quote(String.valueOf(c))); break;
			}
		}
		return value.matches(regex.toString());
	}
}
