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

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import javax.xml.parsers.DocumentBuilderFactory;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NodeList;

/**
 * Settings of the Maven upload (tasks maven-stage and maven-upload) from the optional file maven.properties.
 * <p>
 * The file is not under version control (see maven.properties.template). Its location is the property
 * maven.properties, by default ${basedir}/maven.properties. Properties of the command line (-Dmaven.xyz=...)
 * take precedence over the file. Without the file nothing is staged or uploaded.
 * <p>
 * Credentials are never logged: only their source is named in messages.
 */
final class MavenSettings {

	static final String FILE_PROPERTY = "maven.properties";
	static final String AUTOMATIC = "AUTOMATIC";
	static final String USER_MANAGED = "USER_MANAGED";

	private static final Map<String,MavenSettings> cache = new HashMap<>();

	private final Project project;
	private final File file;
	private final Properties properties;

	private MavenSettings(Project project, File file, Properties properties) {
		this.project = project;
		this.file = file;
		this.properties = properties;
	}

	/** Location of maven.properties: property maven.properties or ${basedir}/maven.properties. */
	static File location(Project project) {
		String path = project.getProperty(FILE_PROPERTY);
		if(path!=null && !path.trim().isEmpty())
			return project.resolveFile(path.trim());
		return new File(project.getBaseDir(), "maven.properties");
	}

	/** The settings, or null if maven.properties does not exist. */
	static MavenSettings load(Project project) {
		File file = location(project);
		if(!file.isFile())
			return null;
		String key = file.getAbsolutePath()+"|"+file.lastModified();
		Properties properties;
		synchronized(cache) {
			MavenSettings cached = cache.get(key);
			if(cached!=null) {
				properties = cached.properties;
			}else {
				properties = new Properties();
				try(InputStreamReader reader = new InputStreamReader(new FileInputStream(file), StandardCharsets.UTF_8)){
					properties.load(reader);
				} catch (IOException e) {
					throw new BuildException("Unable to read "+file+": "+e.getMessage(), e);
				}
				cache.put(key, new MavenSettings(null, file, properties));
			}
		}
		return new MavenSettings(project, file, properties);
	}

	File file() {
		return file;
	}

	/** Command line before maven.properties before the other project properties. */
	String get(String key) {
		String value = project.getUserProperty(key);
		if(value==null)
			value = properties.getProperty(key);
		if(value==null)
			value = project.getProperty(key);
		if(value!=null) {
			value = project.replaceProperties(value.trim());
			if(value.isEmpty())
				value = null;
		}
		return value;
	}

	String get(String key, String defaultValue) {
		String value = get(key);
		return value==null ? defaultValue : value;
	}

	boolean isTrue(String key, boolean defaultValue) {
		String value = get(key);
		if(value==null)
			return defaultValue;
		return "true".equalsIgnoreCase(value) || "yes".equalsIgnoreCase(value) || "on".equalsIgnoreCase(value);
	}

	int getInt(String key, int defaultValue) {
		String value = get(key);
		if(value==null)
			return defaultValue;
		try {
			return Integer.parseInt(value);
		}catch(NumberFormatException e) {
			throw new BuildException(key+": not a number: "+value);
		}
	}

	/** Duration in milliseconds: a number (milliseconds) or a number with unit ms, s, m or h. */
	long getDuration(String key, String defaultValue) {
		String value = get(key, defaultValue);
		Matcher matcher = Pattern.compile("(\\d+)\\s*(ms|s|m|h)?").matcher(value.toLowerCase());
		if(!matcher.matches())
			throw new BuildException(key+": not a duration (e.g. 500ms, 5s, 2m, 1h): "+value);
		long number = Long.parseLong(matcher.group(1));
		String unit = matcher.group(2);
		if(unit==null || unit.equals("ms"))
			return number;
		switch(unit) {
		case "s": return number*1000;
		case "m": return number*60*1000;
		default: return number*60*60*1000;
		}
	}

	/** The keys of maven.properties and the command line starting with the given prefix. */
	Set<String> keys(String prefix) {
		Set<String> keys = new java.util.TreeSet<>();
		for(String key : properties.stringPropertyNames()) {
			if(key.startsWith(prefix))
				keys.add(key);
		}
		for(Object key : project.getUserProperties().keySet()) {
			if(key.toString().startsWith(prefix))
				keys.add(key.toString());
		}
		return keys;
	}

	// ---------------------------------------------------------------------------------------------------------
	// Coordinates and POM

	/** groupId of all artifacts (maven.namespace), required. */
	String namespace() {
		String namespace = get("maven.namespace");
		if(namespace==null)
			throw new BuildException("maven.namespace is not set in "+file);
		return namespace;
	}

	String namespacePath() {
		return namespace().replace('.', '/');
	}

	boolean isSnapshot() {
		return isTrue("maven.snapshot", false);
	}

	/** The version of the artifacts: qtjambi.jar.version, with maven.snapshot=true with suffix -SNAPSHOT. */
	String version() {
		String version = project.getProperty("qtjambi.jar.version");
		if(version==null)
			throw new BuildException("qtjambi.jar.version is not set");
		return isSnapshot() ? version+"-SNAPSHOT" : version;
	}

	/** artifactId of the parent POM (maven.parent), null: no parent. */
	String parentArtifactId() {
		return get("maven.parent");
	}

	/** Licenses: maven.pom.license(<id>).name / .url / .distribution */
	List<String[]> licenses() {
		return entries("maven.pom.license", "name", "url", "distribution");
	}

	/** Developers: maven.pom.developer(<id>).id / .name / .email / .organization / .url */
	List<String[]> developers() {
		return entries("maven.pom.developer", "id", "name", "email", "organization", "url");
	}

	private static final Pattern ENTRY_KEY = Pattern.compile("\\(([^()]+)\\)\\.(.+)");

	/** Entries <prefix>(<id>).<field>, <id> any identifier, ordered alphabetically by <id>. */
	private List<String[]> entries(String prefix, String... fields) {
		Map<String,String[]> result = new TreeMap<>();
		for(String key : keys(prefix+"(")) {
			Matcher matcher = ENTRY_KEY.matcher(key.substring(prefix.length()));
			if(!matcher.matches())
				throw new BuildException(key+": expected "+prefix+"(<id>).<"+String.join("|", fields)+">");
			String index = matcher.group(1).trim();
			int field = Arrays.asList(fields).indexOf(matcher.group(2));
			if(field<0)
				throw new BuildException(key+": unknown field "+matcher.group(2)+" ("+String.join(", ", fields)+")");
			String[] entry = result.get(index);
			if(entry==null) {
				entry = new String[fields.length];
				result.put(index, entry);
			}
			entry[field] = get(key);
		}
		return new ArrayList<>(result.values());
	}

	// ---------------------------------------------------------------------------------------------------------
	// Selection

	enum Kind{ JAVA, NATIVE, DEBUGINFO }

	static Kind kind(String artifactId) {
		if(artifactId.contains("-debuginfo-"))
			return Kind.DEBUGINFO;
		if(artifactId.contains("-native-"))
			return Kind.NATIVE;
		return Kind.JAVA;
	}

	/** Module of an artifact: the artifactId without -native-<platform> / -debuginfo-<platform>. */
	static String module(String artifactId) {
		int index = artifactId.indexOf(kind(artifactId)==Kind.DEBUGINFO ? "-debuginfo-" : "-native-");
		return kind(artifactId)==Kind.JAVA || index<0 ? artifactId : artifactId.substring(0, index);
	}

	/** Platform of a native or debuginfo artifact, null for Java artifacts. */
	static String platform(String artifactId) {
		Kind kind = kind(artifactId);
		if(kind==Kind.JAVA)
			return null;
		String marker = kind==Kind.DEBUGINFO ? "-debuginfo-" : "-native-";
		return artifactId.substring(artifactId.indexOf(marker)+marker.length());
	}

	/**
	 * Whether an artifact is uploaded.
	 * <ul>
	 * <li>debuginfo artifacts only with maven.debuginfo=true,</li>
	 * <li>native and debuginfo artifacts only for the platforms of maven.platforms,</li>
	 * <li>the module (artifactId without platform) has to match the include list and must not match the exclude list.</li>
	 * </ul>
	 * Include and exclude keys: maven.include[.native|.debuginfo][@platform-pattern,...][[version-prefix,...]]
	 * (lists separated by commas, without blanks).
	 * A key of the artifact's kind replaces the keys without kind (debuginfo falls back to native),
	 * a key with a platform pattern matching the platform replaces the ones without platform,
	 * keys with a matching version prefix add to the chosen ones.
	 */
	boolean isSelected(String artifactId) {
		Kind kind = kind(artifactId);
		String platform = platform(artifactId);
		if(kind==Kind.DEBUGINFO && !isTrue("maven.debuginfo", false))
			return false;
		if(platform!=null && !matchesAny(platform, split(get("maven.platforms", "*"))))
			return false;
		String module = module(artifactId);
		List<String> includes = patterns("maven.include", kind, platform);
		if(includes==null)
			includes = Collections.singletonList("*");
		if(!matchesAny(module, includes))
			return false;
		List<String> excludes = patterns("maven.exclude", kind, platform);
		return excludes==null || !matchesAny(module, excludes);
	}

	private static final Pattern SELECTION_KEY = Pattern.compile("(maven\\.(?:include|exclude))(\\.native|\\.debuginfo)?(?:@([^\\[]+))?(?:\\[([^\\]]+)\\])?");

	/** The patterns of the include or exclude keys for an artifact, null if there is no such key. */
	private List<String> patterns(String base, Kind kind, String platform) {
		String version = project.getProperty("qtjambi.jar.version");
		List<String> kindSuffixes = new ArrayList<>();
		switch(kind) {
		case DEBUGINFO:
			kindSuffixes.add(".debuginfo");
			kindSuffixes.add(".native");
			break;
		case NATIVE:
			kindSuffixes.add(".native");
			break;
		default:
			break;
		}
		kindSuffixes.add("");
		// keys by kind suffix: the first suffix having keys wins
		for(String kindSuffix : kindSuffixes) {
			List<Matcher> matching = new ArrayList<>();
			for(String key : keys(base)) {
				Matcher matcher = SELECTION_KEY.matcher(key);
				if(matcher.matches() && matcher.group(1).equals(base)
						&& (matcher.group(2)==null ? "" : matcher.group(2)).equals(kindSuffix)) {
					matching.add(matcher);
				}
			}
			if(matching.isEmpty())
				continue;
			// platform-specific keys replace the general ones
			boolean platformSpecific = false;
			if(platform!=null) {
				for(Matcher matcher : matching) {
					if(matcher.group(3)!=null && matchesAny(platform, split(matcher.group(3))))
						platformSpecific = true;
				}
			}
			List<String> result = new ArrayList<>();
			boolean found = false;
			for(Matcher matcher : matching) {
				// @pattern[,pattern...]
				String platformPatterns = matcher.group(3);
				if(platformSpecific ? (platformPatterns==null || !matchesAny(platform, split(platformPatterns))) : platformPatterns!=null)
					continue;
				// [prefix[,prefix...]]
				String versionPrefixes = matcher.group(4);
				if(versionPrefixes!=null && !matchesVersion(version, split(versionPrefixes)))
					continue;
				String versionPrefix = versionPrefixes;
				found |= versionPrefix==null;
				result.addAll(expand(split(get(matcher.group()))));
			}
			// keys only for other platforms or versions: as without keys of this kind
			if(found || !result.isEmpty())
				return result;
		}
		return null;
	}

	/** Whether the version equals one of the prefixes or starts with one of them followed by a dot (6.8: 6.8.13). */
	private static boolean matchesVersion(String version, List<String> prefixes) {
		return SelectorKeys.matchesVersion(version, String.join(",", prefixes));
	}

	/**
	 * The module names without wildcards used by the include and exclude keys (groups expanded), each with the
	 * first key naming it, e.g. qtjambi-charts -> maven.include.native. Used to report names matching no artifact.
	 */
	Map<String,String> namedModules() {
		Map<String,String> result = new java.util.TreeMap<>();
		for(String base : Arrays.asList("maven.include", "maven.exclude")) {
			for(String key : keys(base)) {
				Matcher matcher = SELECTION_KEY.matcher(key);
				if(!matcher.matches() || !matcher.group(1).equals(base))
					continue;
				for(String name : expand(split(get(key)))) {
					if(name.indexOf('*')<0 && name.indexOf('?')<0 && !result.containsKey(name))
						result.put(name, key);
				}
			}
		}
		return result;
	}

	/** Expands @group (maven.group.<name>) recursively. */
	private List<String> expand(List<String> patterns) {
		Set<String> result = new LinkedHashSet<>();
		expand(patterns, result, new java.util.HashSet<>());
		return new ArrayList<>(result);
	}

	private void expand(List<String> patterns, Set<String> result, Set<String> visited) {
		for(String pattern : patterns) {
			if(pattern.startsWith("@")) {
				String group = pattern.substring(1);
				if(!visited.add(group))
					continue;
				String members = get("maven.group."+group);
				if(members==null)
					throw new BuildException("maven.group."+group+" is not defined (used as @"+group+")");
				expand(split(members), result, visited);
			}else {
				result.add(pattern);
			}
		}
	}

	static List<String> split(String list) {
		return SelectorKeys.split(list);
	}

	static boolean matchesAny(String value, List<String> patterns) {
		for(String pattern : patterns) {
			if(matches(value, pattern))
				return true;
		}
		return false;
	}

	/** Wildcards * and ?. */
	static boolean matches(String value, String pattern) {
		return SelectorKeys.matches(value, pattern);
	}

	// ---------------------------------------------------------------------------------------------------------
	// Credentials

	/** Token name and token password of the repository account, with the description of their source. */
	static final class Credentials{
		final String username;
		final String password;
		final String source;
		Credentials(String username, String password, String source) {
			this.username = username;
			this.password = password;
			this.source = source;
		}
	}

	/**
	 * Looks the credentials up in the order of maven.credentials (default env,command,settings,file):
	 * <ul>
	 * <li>env: environment variables maven.username.env / maven.password.env (default MAVEN_CENTRAL_USERNAME / MAVEN_CENTRAL_PASSWORD),</li>
	 * <li>command: output of maven.username.command / maven.password.command (e.g. a keychain or secret store query),</li>
	 * <li>settings: server maven.server.id (default central) of maven.settings (default ~/.m2/settings.xml), unencrypted,</li>
	 * <li>file: properties file maven.credentials.file with username= and password=,</li>
	 * <li>properties: maven.username / maven.password of maven.properties itself (only if listed explicitly).</li>
	 * </ul>
	 */
	Credentials credentials() {
		List<String> tried = new ArrayList<>();
		for(String source : split(get("maven.credentials", "env,command,settings,file"))) {
			Credentials credentials;
			switch(source) {
			case "env":
				credentials = fromEnvironment(tried);
				break;
			case "command":
				credentials = fromCommand(tried);
				break;
			case "settings":
				credentials = fromSettings(tried);
				break;
			case "file":
				credentials = fromFile(tried);
				break;
			case "properties":
				credentials = complete(properties.getProperty("maven.username"), properties.getProperty("maven.password"), "maven.username/maven.password of "+file, tried);
				break;
			default:
				throw new BuildException("maven.credentials: unknown source '"+source+"' (env, command, settings, file, properties)");
			}
			if(credentials!=null)
				return credentials;
		}
		throw new BuildException("No credentials for the Maven repository found (tried: "+String.join("; ", tried)+"). See maven.properties.template.");
	}

	/**
	 * The passphrase of the signing key: environment variable maven.sign.passphrase.env or output of
	 * maven.sign.passphrase.command. Without them: ask=true asks on the console (hidden input; an empty input
	 * means a key without passphrase), ask=false returns null (gpg-agent asks itself).
	 */
	String signPassphrase(boolean ask) {
		String variable = get("maven.sign.passphrase.env");
		if(variable!=null) {
			String value = System.getenv(variable);
			if(value!=null && !value.isEmpty())
				return value;
		}
		String command = get("maven.sign.passphrase.command");
		if(command!=null)
			return runCommand("maven.sign.passphrase.command", command);
		if(variable!=null)
			throw new BuildException("maven.sign.passphrase.env: environment variable "+variable+" is not set");
		if(!ask)
			return null;
		java.io.Console console = System.console();
		if(console==null)
			throw new BuildException("No passphrase for the signing key: set maven.sign.passphrase.env or maven.sign.passphrase.command (no console to ask)");
		char[] input = console.readPassword("Passphrase of the signing key: ");
		return input==null ? null : new String(input);
	}

	private static Credentials complete(String username, String password, String source, List<String> tried) {
		if(username!=null && !username.trim().isEmpty() && password!=null && !password.isEmpty())
			return new Credentials(username.trim(), password, source);
		tried.add(source);
		return null;
	}

	private Credentials fromEnvironment(List<String> tried) {
		String user = get("maven.username.env", "MAVEN_CENTRAL_USERNAME");
		String pass = get("maven.password.env", "MAVEN_CENTRAL_PASSWORD");
		return complete(System.getenv(user), System.getenv(pass), "environment "+user+"/"+pass, tried);
	}

	private Credentials fromCommand(List<String> tried) {
		String userCommand = get("maven.username.command");
		String passCommand = get("maven.password.command");
		if(passCommand==null) {
			tried.add("command (maven.password.command not set)");
			return null;
		}
		String user = userCommand!=null ? runCommand("maven.username.command", userCommand) : get("maven.username");
		String pass = runCommand("maven.password.command", passCommand);
		return complete(user, pass, "command maven.password.command", tried);
	}

	/** Runs a command in the shell of the platform and returns its first output line, never logs the output. */
	private String runCommand(String key, String command) {
		List<String> args = System.getProperty("os.name").toLowerCase().startsWith("windows")
				? Arrays.asList("cmd.exe", "/c", command)
				: Arrays.asList("/bin/sh", "-c", command);
		try {
			Process process = new ProcessBuilder(args).redirectError(ProcessBuilder.Redirect.INHERIT).start();
			process.getOutputStream().close();
			byte[] output;
			try(InputStream in = process.getInputStream()){
				ByteArrayOutputStream buffer = new ByteArrayOutputStream();
				byte[] chunk = new byte[1024];
				int n;
				while((n = in.read(chunk))>0)
					buffer.write(chunk, 0, n);
				output = buffer.toByteArray();
			}
			int exit = process.waitFor();
			if(exit!=0)
				throw new BuildException(key+" failed with exit code "+exit);
			String text = new String(output, StandardCharsets.UTF_8);
			int eol = text.indexOf('\n');
			if(eol>=0)
				text = text.substring(0, eol);
			return text.replace("\r", "");
		} catch (IOException e) {
			throw new BuildException(key+" could not be run: "+e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(key+" interrupted", e);
		}
	}

	private Credentials fromSettings(List<String> tried) {
		File settings = expandHome(get("maven.settings", new File(new File(System.getProperty("user.home"), ".m2"), "settings.xml").getPath()));
		String serverId = get("maven.server.id", "central");
		String source = "server "+serverId+" of "+settings;
		if(!settings.isFile()) {
			tried.add(source+" (no such file)");
			return null;
		}
		try {
			DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
			factory.setExpandEntityReferences(false);
			factory.setFeature("http://apache.org/xml/features/disallow-doctype-decl", true);
			Document doc = factory.newDocumentBuilder().parse(settings);
			NodeList servers = doc.getElementsByTagName("server");
			for(int i=0; i<servers.getLength(); ++i) {
				Element server = (Element)servers.item(i);
				if(serverId.equals(text(server, "id"))) {
					String password = text(server, "password");
					if(password!=null && password.startsWith("{") && password.endsWith("}"))
						throw new BuildException(source+": encrypted passwords are not supported, use maven.password.command instead");
					return complete(text(server, "username"), password, source, tried);
				}
			}
		} catch (BuildException e) {
			throw e;
		} catch (Exception e) {
			throw new BuildException("Unable to read "+settings+": "+e.getMessage(), e);
		}
		tried.add(source+" (no such server)");
		return null;
	}

	/** A path with a leading ~ (home directory), relative paths resolved against the project's base directory. */
	File expandHome(String path) {
		if(path.equals("~") || path.startsWith("~/") || path.startsWith("~\\"))
			return new File(System.getProperty("user.home"), path.substring(1));
		return project.resolveFile(path);
	}

	private static String text(Element parent, String child) {
		NodeList nodes = parent.getElementsByTagName(child);
		return nodes.getLength()==0 ? null : nodes.item(0).getTextContent().trim();
	}

	private Credentials fromFile(List<String> tried) {
		String path = get("maven.credentials.file");
		if(path==null) {
			tried.add("file (maven.credentials.file not set)");
			return null;
		}
		File credentialsFile = expandHome(path);
		if(!credentialsFile.isFile()) {
			tried.add("file "+credentialsFile+" (no such file)");
			return null;
		}
		Properties credentials = new Properties();
		try(InputStreamReader reader = new InputStreamReader(new FileInputStream(credentialsFile), StandardCharsets.UTF_8)){
			credentials.load(reader);
		} catch (IOException e) {
			throw new BuildException("Unable to read "+credentialsFile+": "+e.getMessage(), e);
		}
		return complete(credentials.getProperty("username"), credentials.getProperty("password"), "file "+credentialsFile, tried);
	}
}
