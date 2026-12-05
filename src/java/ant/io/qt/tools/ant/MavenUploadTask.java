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

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.TimeZone;
import java.util.TreeSet;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * &lt;maven-upload action="check|upload|publish|status|drop"/&gt;: uploads the artifacts staged by maven-stage
 * to the Maven repository and manages the deployments. Settings from maven.properties (see MavenSettings and
 * maven.properties.template).
 * <ul>
 * <li>check: sets the property of attribute property if maven.properties exists, else logs why nothing is uploaded,</li>
 * <li>upload: releases: signs the files of each staged artifact (MavenSigner: Bouncy Castle or gpg), adds checksums, packs a bundle and uploads it
 *     to the Central Portal (publishing type maven.publishing.type, default USER_MANAGED; with maven.publish=true the
 *     validated deployments are published afterwards); snapshots (maven.snapshot=true): uploads the files with
 *     timestamped names and the metadata to maven.snapshot.url. With maven.sandbox all of this is written into a
 *     local directory instead (no credentials, no network). The staging directory is deleted afterwards,</li>
 * <li>publish: publishes the validated deployments recorded in the state file,</li>
 * <li>status: shows and records the state of the recorded deployments,</li>
 * <li>drop: drops the failed deployments (maven.drop.all=true: all not yet published ones).</li>
 * </ul>
 * The deployments are recorded in maven.state.file (default ${basedir}/maven-deployments.properties).
 */
public class MavenUploadTask extends Task {
	private static final List<String> OPEN_STATES = Arrays.asList("PENDING", "VALIDATING", "VALIDATED", "PUBLISHING");
	private static final List<String> SIGNATURE_SUFFIXES = Arrays.asList(".asc", ".md5", ".sha1", ".sha256", ".sha512");

	private String action = "upload";
	private String property;
	private String stagingDirectory;
	// signer of this run (MavenSigner, maven.sign.with)
	private MavenSigner signer;

	@Override
	public void execute() throws BuildException {
		MavenSettings settings = MavenSettings.load(getProject());
		if(settings==null) {
			log(MavenSettings.location(getProject())+" not found: nothing is uploaded to a Maven repository (see maven.properties.template).", Project.MSG_WARN);
			if(!"check".equals(action))
				deleteStaging();
			return;
		}
		switch(action) {
		case "check":
			if(property!=null)
				getProject().setNewProperty(property, "true");
			break;
		case "upload":
			try {
				upload(settings);
			}finally {
				if(!settings.isTrue("maven.keep.staging", false))
					deleteStaging();
			}
			break;
		case "publish":
			publishRecorded(settings);
			break;
		case "status":
			status(settings);
			break;
		case "drop":
			drop(settings);
			break;
		default:
			throw new BuildException("maven-upload: unknown action "+action+" (check, upload, publish, status, drop)");
		}
	}

	private File stagingDir() {
		String dir = stagingDirectory!=null ? stagingDirectory : getProject().getProperty("maven.staging.dir");
		return dir==null ? null : new File(dir);
	}

	private void deleteStaging() {
		File dir = stagingDir();
		if(dir!=null && dir.exists()) {
			try {
				delete(dir);
			} catch (IOException e) {
				log("Unable to delete "+dir+": "+e.getMessage(), Project.MSG_WARN);
			}
		}
	}

	private static void delete(File file) throws IOException {
		File[] children = file.listFiles();
		if(children!=null) {
			for(File child : children) {
				if(!Files.isSymbolicLink(child.toPath()))
					delete(child);
				else
					Files.delete(child.toPath());
			}
		}
		Files.deleteIfExists(file.toPath());
	}

	// ---------------------------------------------------------------------------------------------------------
	// upload

	private void upload(MavenSettings settings) {
		File staging = stagingDir();
		if(staging==null)
			throw new BuildException("maven.staging.dir is not set");
		File group = new File(staging, settings.namespacePath());
		List<File> artifacts = new ArrayList<>();
		String[] names = group.list();
		if(names!=null) {
			Arrays.sort(names);
			String parent = settings.parentArtifactId();
			for(String name : names) {
				File dir = new File(new File(group, name), settings.version());
				if(dir.isDirectory()) {
					if(name.equals(parent))
						artifacts.add(0, dir);
					else
						artifacts.add(dir);
				}
			}
		}
		List<String> unknown = unknownNames(settings);
		if(artifacts.isEmpty()) {
			String message = "No artifacts staged for "+settings.version()+": nothing to upload"
					+(unknown.isEmpty() ? "" : "; no such artifacts: "+String.join(", ", unknown))
					+" (check maven.include*, maven.exclude*, maven.platforms).";
			// maven.fail.empty=false: e.g. versions without selected artifacts in a multi-version run
			if(settings.isTrue("maven.fail.empty", true))
				throw new BuildException(message);
			log(message, Project.MSG_WARN);
			return;
		}
		for(String name : unknown)
			log("No artifact of "+settings.version()+" in this build: "+name, Project.MSG_WARN);
		boolean dryRun = settings.isTrue("maven.dry.run", false);
		if(dryRun) {
			for(File dir : artifacts)
				log("dry run: would upload "+settings.namespace()+":"+dir.getParentFile().getName()+":"+settings.version(), Project.MSG_INFO);
			return;
		}
		File sandbox = sandboxDir(settings, staging);
		if(sandbox!=null) {
			sandbox(settings, staging, sandbox, artifacts);
			return;
		}
		MavenRepository repository = new MavenRepository(this, settings, settings.credentials());
		if(settings.isSnapshot()) {
			SnapshotTarget target = remote(settings, repository);
			for(File dir : artifacts)
				uploadSnapshot(settings, target, dir);
			return;
		}
		String publishingType = publishingType(settings);
		boolean publish = publishingType.equals(MavenSettings.USER_MANAGED) && settings.isTrue("maven.publish", false);
		int batchSize = Math.max(1, settings.getInt("maven.batch.size", 10));
		long waitBetweenUploads = settings.getDuration("maven.wait.between.uploads", "5s");
		boolean checkPublished = settings.isTrue("maven.published.check", true);
		State state = new State(settings);
		List<String> uploaded = new ArrayList<>();
		int skipped = 0;
		boolean first = true;
		for(File dir : artifacts) {
			String artifactId = dir.getParentFile().getName();
			String deploymentName = artifactId+"-"+settings.version();
			if(checkPublished && repository.isPublished(settings.namespace(), artifactId, settings.version())) {
				log(deploymentName+" is published already.", Project.MSG_INFO);
				++skipped;
				continue;
			}
			String open = state.openDeployment(deploymentName);
			if(open!=null) {
				log(deploymentName+" is uploaded already (deployment "+open+", "+state.state(open)+").", Project.MSG_INFO);
				++skipped;
				continue;
			}
			if(!first)
				MavenRepository.sleep(waitBetweenUploads);
			first = false;
			sign(settings, dir);
			File bundle = bundle(settings, staging, dir, deploymentName);
			log("Uploading "+bundle.getName()+" ("+(bundle.length()/1024)+" KiB)...", Project.MSG_INFO);
			String id = repository.upload(bundle, deploymentName, publishingType);
			bundle.delete();
			state.put(id, "PENDING", deploymentName);
			state.save();
			log("  deployment "+id, Project.MSG_INFO);
			uploaded.add(id);
			if(publish && uploaded.size()>=batchSize) {
				publishWhenValidated(settings, repository, state, uploaded);
				uploaded.clear();
			}
		}
		if(publish && !uploaded.isEmpty())
			publishWhenValidated(settings, repository, state, uploaded);
		log("Maven upload of "+settings.version()+": "+(artifacts.size()-skipped)+" uploaded, "+skipped+" skipped"
				+(publishingType.equals(MavenSettings.USER_MANAGED) && !publish ? "; publish them with 'ant maven.publish' after validation." : "."), Project.MSG_INFO);
	}

	/**
	 * The names of the include and exclude keys (without wildcards) matching no module of this build (jars in
	 * deploymentdir, native/, debuginfo/, and the parent), as "name (key)": typing errors or modules not built.
	 */
	private List<String> unknownNames(MavenSettings settings) {
		java.util.Set<String> modules = new java.util.HashSet<>();
		if(settings.parentArtifactId()!=null)
			modules.add(settings.parentArtifactId());
		String deploymentdir = getProject().getProperty("deploymentdir");
		String suffix = "-"+getProject().getProperty("qtjambi.jar.version")+".jar";
		if(deploymentdir!=null) {
			for(String sub : Arrays.asList("", "native", "debuginfo")) {
				String[] files = new File(deploymentdir, sub).list();
				if(files==null)
					continue;
				for(String file : files) {
					if(file.endsWith(suffix))
						modules.add(MavenSettings.module(file.substring(0, file.length()-suffix.length())));
				}
			}
		}
		List<String> result = new ArrayList<>();
		for(Map.Entry<String,String> entry : settings.namedModules().entrySet()) {
			if(!modules.contains(entry.getKey()))
				result.add(entry.getKey()+" ("+entry.getValue()+")");
		}
		return result;
	}

	private static String publishingType(MavenSettings settings) {
		String publishingType = settings.get("maven.publishing.type", MavenSettings.USER_MANAGED).toUpperCase();
		if(!publishingType.equals(MavenSettings.USER_MANAGED) && !publishingType.equals(MavenSettings.AUTOMATIC))
			throw new BuildException("maven.publishing.type: "+publishingType+" (USER_MANAGED or AUTOMATIC)");
		return publishingType;
	}

	// ---------------------------------------------------------------------------------------------------------
	// sandbox

	/** maven.sandbox: true (directory maven-sandbox next to the staging directory), a directory, or false/unset. */
	private static File sandboxDir(MavenSettings settings, File staging) {
		String value = settings.get("maven.sandbox");
		if(value==null || value.trim().isEmpty() || value.trim().equalsIgnoreCase("false"))
			return null;
		if(value.trim().equalsIgnoreCase("true"))
			return new File(staging.getAbsoluteFile().getParentFile(), "maven-sandbox");
		return settings.expandHome(value.trim());
	}

	/**
	 * Does everything an upload does (signatures, checksums, bundles, snapshot names and metadata) but writes the result
	 * into the sandbox directory instead of sending it: bundles/ (release bundles as they would be uploaded),
	 * repository/ (the files in Maven layout, usable as file: repository) and maven-upload-report.txt.
	 * Needs no credentials and touches neither the network nor the recorded deployments.
	 * Only the directories and the report written here are replaced, nothing else in the sandbox directory.
	 */
	private void sandbox(MavenSettings settings, File staging, File sandbox, List<File> artifacts) {
		File repositoryDir = new File(sandbox, "repository");
		File bundles = new File(sandbox, "bundles");
		File reportFile = new File(sandbox, "maven-upload-report.txt");
		try {
			if(repositoryDir.exists())
				delete(repositoryDir);
			if(bundles.exists())
				delete(bundles);
			Files.deleteIfExists(reportFile.toPath());
		} catch (IOException e) {
			throw new BuildException("Unable to clear the sandbox "+sandbox+": "+e.getMessage(), e);
		}
		repositoryDir.mkdirs();
		List<String> report = new ArrayList<>();
		report.add("Maven upload sandbox: "+settings.namespace()+" "+settings.version()+", "+utc("yyyy-MM-dd HH:mm:ss", new Date())+" UTC");
		report.add("Nothing was uploaded. Signatures and checksums are those a real upload would send.");
		if(!settings.isTrue("maven.sign", true) || (settings.isSnapshot() && !settings.isTrue("maven.snapshot.sign", false)))
			report.add("Not signed: "+(settings.isTrue("maven.sign", true) ? "maven.snapshot.sign=false (snapshots need no signature)" : "maven.sign=false")+".");
		if(settings.isSnapshot()) {
			report.add("Target: "+settings.get("maven.snapshot.url", MavenRepository.DEFAULT_SNAPSHOT_URL));
			report.add("Build number 1: the snapshot repository is not queried, a real upload continues its build numbers.");
			LocalTarget target = new LocalTarget(repositoryDir);
			for(File dir : artifacts)
				uploadSnapshot(settings, target, dir);
			report.add("");
			report.addAll(target.written);
			report.add("");
			report.add(artifacts.size()+" snapshot artifacts");
		}else {
			String publishingType = publishingType(settings);
			boolean publish = publishingType.equals(MavenSettings.USER_MANAGED) && settings.isTrue("maven.publish", false);
			report.add("Target: "+settings.get("maven.url", MavenRepository.DEFAULT_URL)+", publishing type "+publishingType
					+(publish ? ", published after validation" : publishingType.equals(MavenSettings.USER_MANAGED) ? ", published with 'ant maven.publish'" : ""));
			report.add("Not checked: whether an artifact is published already (needs the repository); a real upload skips those.");
			State state = new State(settings);
			int count = 0;
			int skipped = 0;
			for(File dir : artifacts) {
				String artifactId = dir.getParentFile().getName();
				String deploymentName = artifactId+"-"+settings.version();
				report.add("");
				String open = state.openDeployment(deploymentName);
				if(open!=null) {
					report.add(deploymentName+": skipped, uploaded already (deployment "+open+", "+state.state(open)+")");
					++skipped;
					continue;
				}
				sign(settings, dir);
				File bundle = bundle(settings, staging, dir, deploymentName);
				File target = new File(bundles, bundle.getName());
				bundles.mkdirs();
				try {
					Files.move(bundle.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
				} catch (IOException e) {
					throw new BuildException("Unable to move "+bundle+" to "+target+": "+e.getMessage(), e);
				}
				report.add(deploymentName+": bundle "+target.getName()+" ("+size(target)+")");
				File versionDir = new File(repositoryDir, settings.namespacePath()+"/"+artifactId+"/"+settings.version());
				versionDir.mkdirs();
				File[] files = dir.listFiles();
				Arrays.sort(files);
				for(File file : files) {
					if(!file.isFile())
						continue;
					linkOrCopy(file, new File(versionDir, file.getName()));
					report.add("    "+file.getName()+"  "+size(file));
				}
				++count;
			}
			report.add("");
			report.add(count+" deployments, "+skipped+" skipped");
		}
		try {
			Files.write(reportFile.toPath(), report, StandardCharsets.UTF_8);
		} catch (IOException e) {
			throw new BuildException("Unable to write "+reportFile+": "+e.getMessage(), e);
		}
		for(String line : report)
			log(line, Project.MSG_INFO);
		log("Sandbox: "+sandbox+" (report "+reportFile.getName()+", Maven layout in repository, bundles in bundles)", Project.MSG_INFO);
	}

	private static String size(File file) {
		long length = file.length();
		return length<10240 ? length+" bytes" : ((length+1023)/1024)+" KiB";
	}

	/** Hard link, else copy (the staged files are hard links or copies of the deployed ones). */
	private static void linkOrCopy(File source, File target) {
		try {
			Files.deleteIfExists(target.toPath());
			target.getParentFile().mkdirs();
			try {
				Files.createLink(target.toPath(), source.toPath());
			} catch (IOException | UnsupportedOperationException e) {
				Files.copy(source.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
			}
		} catch (IOException e) {
			throw new BuildException("Unable to copy "+source+" to "+target+": "+e.getMessage(), e);
		}
	}

	/** Waits until the deployments are validated (maven.status.poll / maven.status.timeout), then publishes them. */
	private void publishWhenValidated(MavenSettings settings, MavenRepository repository, State state, List<String> ids) {
		MavenRepository.sleep(settings.getDuration("maven.wait.before.publish", "60s"));
		long poll = settings.getDuration("maven.status.poll", "10s");
		long deadline = System.currentTimeMillis()+settings.getDuration("maven.status.timeout", "30m");
		long waitBetween = settings.getDuration("maven.wait.between.uploads", "5s");
		List<String> pending = new ArrayList<>(ids);
		boolean first = true;
		while(!pending.isEmpty()) {
			for(String id : new ArrayList<>(pending)) {
				StringBuilder details = new StringBuilder();
				String deploymentState = repository.status(id, details);
				state.put(id, deploymentState==null ? "UNKNOWN" : deploymentState, state.name(id));
				if("VALIDATED".equals(deploymentState)) {
					if(!first)
						MavenRepository.sleep(waitBetween);
					first = false;
					repository.publish(id);
					state.put(id, "PUBLISHING", state.name(id));
					log("Publishing "+state.name(id)+" (deployment "+id+")", Project.MSG_INFO);
					pending.remove(id);
				}else if(deploymentState==null || !OPEN_STATES.contains(deploymentState)) {
					log(state.name(id)+" (deployment "+id+"): "+deploymentState+" "+details, Project.MSG_ERR);
					pending.remove(id);
				}
			}
			state.save();
			if(!pending.isEmpty()) {
				if(System.currentTimeMillis()>deadline) {
					log("Not validated in time: "+pending+"; publish them later with 'ant maven.publish'.", Project.MSG_WARN);
					break;
				}
				MavenRepository.sleep(poll);
			}
		}
		MavenRepository.sleep(settings.getDuration("maven.wait.after.publish", "5s"));
	}

	/** Signs all files of an artifact (maven.sign, default true) and writes their checksums (maven.checksums, default md5,sha1). */
	private void sign(MavenSettings settings, File dir) {
		List<File> files = new ArrayList<>();
		for(File file : dir.listFiles()) {
			if(file.isFile() && !isSignatureFile(file.getName()))
				files.add(file);
		}
		List<String> checksums = MavenSettings.split(settings.get("maven.checksums", "md5,sha1"));
		for(File file : files) {
			for(String algorithm : checksums)
				writeChecksum(file, algorithm);
		}
		if(!settings.isTrue("maven.sign", true))
			return;
		// created once per run: the key is unlocked (or the passphrase asked) only once
		if(signer==null)
			signer = MavenSigner.create(this, settings);
		signer.signAll(files);
	}
	private static boolean isSignatureFile(String name) {
		for(String suffix : SIGNATURE_SUFFIXES) {
			if(name.endsWith(suffix))
				return true;
		}
		return false;
	}

	private static String digestAlgorithm(String algorithm) {
		switch(algorithm.toLowerCase()) {
		case "md5": return "MD5";
		case "sha1": return "SHA-1";
		case "sha256": return "SHA-256";
		case "sha512": return "SHA-512";
		default: throw new BuildException("maven.checksums: unknown algorithm "+algorithm+" (md5, sha1, sha256, sha512)");
		}
	}

	static String checksum(File file, String algorithm) {
		try(InputStream in = new FileInputStream(file)){
			MessageDigest digest = MessageDigest.getInstance(digestAlgorithm(algorithm));
			byte[] chunk = new byte[65536];
			int n;
			while((n = in.read(chunk))>0)
				digest.update(chunk, 0, n);
			return hex(digest.digest());
		} catch (BuildException e) {
			throw e;
		} catch (Exception e) {
			throw new BuildException("Checksum of "+file+" failed: "+e.getMessage(), e);
		}
	}

	static String checksum(byte[] content, String algorithm) {
		try {
			return hex(MessageDigest.getInstance(digestAlgorithm(algorithm)).digest(content));
		} catch (java.security.NoSuchAlgorithmException e) {
			throw new BuildException(e);
		}
	}

	private static String hex(byte[] bytes) {
		StringBuilder result = new StringBuilder();
		for(byte b : bytes)
			result.append(String.format("%02x", b & 0xff));
		return result.toString();
	}

	private static void writeChecksum(File file, String algorithm) {
		File target = new File(file.getPath()+"."+algorithm.toLowerCase());
		try {
			Files.write(target.toPath(), checksum(file, algorithm).getBytes(StandardCharsets.US_ASCII));
		} catch (IOException e) {
			throw new BuildException("Unable to write "+target+": "+e.getMessage(), e);
		}
	}

	/** The bundle of an artifact: its files in the Maven layout <namespace path>/<artifactId>/<version>/. */
	private static File bundle(MavenSettings settings, File staging, File dir, String deploymentName) {
		File bundles = new File(staging, "bundles");
		bundles.mkdirs();
		File bundle = new File(bundles, deploymentName+"-bundle.zip");
		String prefix = settings.namespacePath()+"/"+dir.getParentFile().getName()+"/"+settings.version()+"/";
		try(ZipOutputStream zip = new ZipOutputStream(new FileOutputStream(bundle))){
			File[] files = dir.listFiles();
			Arrays.sort(files);
			byte[] chunk = new byte[65536];
			for(File file : files) {
				if(!file.isFile())
					continue;
				zip.putNextEntry(new ZipEntry(prefix+file.getName()));
				try(InputStream in = new FileInputStream(file)){
					int n;
					while((n = in.read(chunk))>0)
						zip.write(chunk, 0, n);
				}
				zip.closeEntry();
			}
		} catch (IOException e) {
			throw new BuildException("Unable to create "+bundle+": "+e.getMessage(), e);
		}
		return bundle;
	}

	// ---------------------------------------------------------------------------------------------------------
	// snapshots

	private static final Pattern BUILD_NUMBER = Pattern.compile("<buildNumber>\\s*(\\d+)\\s*</buildNumber>");
	private static final Pattern VERSION = Pattern.compile("<version>\\s*([^<\\s]+)\\s*</version>");

	/** Where the snapshot files go: the snapshot repository or the sandbox. Paths are relative to the repository root. */
	private interface SnapshotTarget {
		String get(String path);
		void put(String path, File file);
		void put(String path, byte[] content);
		String location(String path);
	}

	private static SnapshotTarget remote(MavenSettings settings, MavenRepository repository) {
		final String root = MavenRepository.trimSlash(settings.get("maven.snapshot.url", MavenRepository.DEFAULT_SNAPSHOT_URL));
		return new SnapshotTarget() {
			@Override
			public String get(String path) {
				return repository.get(root+"/"+path);
			}
			@Override
			public void put(String path, File file) {
				repository.put(root+"/"+path, file);
			}
			@Override
			public void put(String path, byte[] content) {
				repository.put(root+"/"+path, content);
			}
			@Override
			public String location(String path) {
				return root+"/"+path;
			}
		};
	}

	/** Snapshot target of the sandbox: a local directory in Maven layout; records what is written. */
	private static final class LocalTarget implements SnapshotTarget {
		private final File root;
		final List<String> written = new ArrayList<>();

		LocalTarget(File root) {
			this.root = root;
		}
		@Override
		public String get(String path) {
			File file = new File(root, path);
			if(!file.isFile())
				return null;
			try {
				return new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8);
			} catch (IOException e) {
				throw new BuildException("Unable to read "+file+": "+e.getMessage(), e);
			}
		}
		@Override
		public void put(String path, File file) {
			File target = new File(root, path);
			linkOrCopy(file, target);
			written.add(path+"  "+size(target));
		}
		@Override
		public void put(String path, byte[] content) {
			File target = new File(root, path);
			target.getParentFile().mkdirs();
			try {
				Files.write(target.toPath(), content);
			} catch (IOException e) {
				throw new BuildException("Unable to write "+target+": "+e.getMessage(), e);
			}
			written.add(path+"  "+size(target));
		}
		@Override
		public String location(String path) {
			return new File(root, path).getPath();
		}
	}

	/** Uploads the files of a snapshot artifact like maven deploy: timestamped names and maven-metadata.xml. */
	private void uploadSnapshot(MavenSettings settings, SnapshotTarget repository, File dir) {
		String artifactId = dir.getParentFile().getName();
		String version = settings.version();
		String baseVersion = version.substring(0, version.length()-"-SNAPSHOT".length());
		String artifactUrl = settings.namespacePath()+"/"+artifactId;
		String versionUrl = artifactUrl+"/"+version;
		int buildNumber = 1;
		String metadata = repository.get(versionUrl+"/maven-metadata.xml");
		if(metadata!=null) {
			Matcher matcher = BUILD_NUMBER.matcher(metadata);
			if(matcher.find())
				buildNumber = Integer.parseInt(matcher.group(1))+1;
		}
		Date now = new Date();
		String timestamp = utc("yyyyMMdd.HHmmss", now);
		String updated = utc("yyyyMMddHHmmss", now);
		String unique = baseVersion+"-"+timestamp+"-"+buildNumber;
		List<String> checksums = MavenSettings.split(settings.get("maven.checksums", "md5,sha1"));
		boolean sign = settings.isTrue("maven.snapshot.sign", false);
		if(sign)
			sign(settings, dir);
		StringBuilder snapshotVersions = new StringBuilder();
		String prefix = artifactId+"-"+version;
		File[] files = dir.listFiles();
		Arrays.sort(files);
		log("Snapshot "+settings.namespace()+":"+artifactId+":"+unique+" -> "+repository.location(versionUrl), Project.MSG_INFO);
		for(File file : files) {
			String name = file.getName();
			if(!file.isFile() || !name.startsWith(prefix) || name.endsWith(".md5") || name.endsWith(".sha1")
					|| name.endsWith(".sha256") || name.endsWith(".sha512"))
				continue;
			String rest = name.substring(prefix.length()); // e.g. .jar, -sources.jar, .pom, .jar.asc
			String target = artifactId+"-"+unique+rest;
			repository.put(versionUrl+"/"+target, file);
			for(String algorithm : checksums)
				repository.put(versionUrl+"/"+target+"."+algorithm.toLowerCase(), checksum(file, algorithm).getBytes(StandardCharsets.US_ASCII));
			if(!rest.endsWith(".asc")) {
				String classifier = null;
				String extension = rest.substring(rest.indexOf('.')+1);
				if(rest.startsWith("-"))
					classifier = rest.substring(1, rest.indexOf('.'));
				snapshotVersions.append("      <snapshotVersion>\n");
				if(classifier!=null)
					snapshotVersions.append("        <classifier>").append(classifier).append("</classifier>\n");
				snapshotVersions.append("        <extension>").append(extension).append("</extension>\n")
						.append("        <value>").append(unique).append("</value>\n")
						.append("        <updated>").append(updated).append("</updated>\n")
						.append("      </snapshotVersion>\n");
			}
		}
		String versionMetadata = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<metadata modelVersion=\"1.1.0\">\n"
				+"  <groupId>"+settings.namespace()+"</groupId>\n  <artifactId>"+artifactId+"</artifactId>\n  <version>"+version+"</version>\n"
				+"  <versioning>\n    <snapshot>\n      <timestamp>"+timestamp+"</timestamp>\n      <buildNumber>"+buildNumber+"</buildNumber>\n    </snapshot>\n"
				+"    <lastUpdated>"+updated+"</lastUpdated>\n    <snapshotVersions>\n"+snapshotVersions+"    </snapshotVersions>\n  </versioning>\n</metadata>\n";
		putMetadata(repository, versionUrl, versionMetadata, checksums);
		TreeSet<String> versions = new TreeSet<>();
		String artifactMetadata = repository.get(artifactUrl+"/maven-metadata.xml");
		if(artifactMetadata!=null) {
			Matcher matcher = VERSION.matcher(artifactMetadata.replaceAll("(?s)<versioning>.*?<versions>", "<versions>"));
			while(matcher.find())
				versions.add(matcher.group(1));
		}
		versions.add(version);
		StringBuilder versionList = new StringBuilder();
		for(String v : versions)
			versionList.append("      <version>").append(v).append("</version>\n");
		putMetadata(repository, artifactUrl, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<metadata>\n"
				+"  <groupId>"+settings.namespace()+"</groupId>\n  <artifactId>"+artifactId+"</artifactId>\n"
				+"  <versioning>\n    <latest>"+version+"</latest>\n    <versions>\n"+versionList+"    </versions>\n"
				+"    <lastUpdated>"+updated+"</lastUpdated>\n  </versioning>\n</metadata>\n", checksums);
	}

	private static void putMetadata(SnapshotTarget repository, String url, String metadata, List<String> checksums) {
		byte[] content = metadata.getBytes(StandardCharsets.UTF_8);
		repository.put(url+"/maven-metadata.xml", content);
		for(String algorithm : checksums)
			repository.put(url+"/maven-metadata.xml."+algorithm.toLowerCase(), checksum(content, algorithm).getBytes(StandardCharsets.US_ASCII));
	}

	private static String utc(String pattern, Date date) {
		SimpleDateFormat format = new SimpleDateFormat(pattern);
		format.setTimeZone(TimeZone.getTimeZone("UTC"));
		return format.format(date);
	}

	// ---------------------------------------------------------------------------------------------------------
	// recorded deployments

	private void status(MavenSettings settings) {
		State state = new State(settings);
		if(state.ids().isEmpty()) {
			log("No deployments recorded in "+state.file+".", Project.MSG_INFO);
			return;
		}
		MavenRepository repository = new MavenRepository(this, settings, settings.credentials());
		for(String id : state.ids()) {
			StringBuilder details = new StringBuilder();
			String deploymentState = repository.status(id, details);
			log(state.name(id)+" "+id+": "+(deploymentState==null ? "unknown" : deploymentState)
					+("FAILED".equals(deploymentState) ? " "+details : ""), "FAILED".equals(deploymentState) ? Project.MSG_ERR : Project.MSG_INFO);
			if(deploymentState==null || "PUBLISHED".equals(deploymentState))
				state.remove(id);
			else
				state.put(id, deploymentState, state.name(id));
		}
		state.save();
	}

	private void publishRecorded(MavenSettings settings) {
		State state = new State(settings);
		MavenRepository repository = new MavenRepository(this, settings, settings.credentials());
		List<String> validated = new ArrayList<>();
		for(String id : state.ids()) {
			String deploymentState = repository.status(id, null);
			if("VALIDATED".equals(deploymentState))
				validated.add(id);
			else if(deploymentState==null || "PUBLISHED".equals(deploymentState))
				state.remove(id);
			else
				state.put(id, deploymentState, state.name(id));
		}
		long waitBetween = settings.getDuration("maven.wait.between.uploads", "5s");
		boolean first = true;
		for(String id : validated) {
			if(!first)
				MavenRepository.sleep(waitBetween);
			first = false;
			repository.publish(id);
			state.put(id, "PUBLISHING", state.name(id));
			log("Publishing "+state.name(id)+" (deployment "+id+")", Project.MSG_INFO);
		}
		state.save();
		if(validated.isEmpty())
			log("No validated deployments to publish.", Project.MSG_INFO);
	}

	private void drop(MavenSettings settings) {
		State state = new State(settings);
		MavenRepository repository = new MavenRepository(this, settings, settings.credentials());
		boolean all = settings.isTrue("maven.drop.all", false);
		for(String id : state.ids()) {
			String deploymentState = repository.status(id, null);
			if(deploymentState==null || "PUBLISHED".equals(deploymentState)) {
				state.remove(id);
			}else if("FAILED".equals(deploymentState) || (all && !"PUBLISHING".equals(deploymentState))) {
				repository.drop(id);
				state.remove(id);
				log("Dropped "+state.nameOf(id)+" (deployment "+id+", "+deploymentState+")", Project.MSG_INFO);
			}
		}
		state.save();
	}

	/** The recorded deployments: id=state|deployment name. */
	private static final class State{
		final File file;
		private final Map<String,String[]> entries = new LinkedHashMap<>();
		private final Map<String,String> removedNames = new LinkedHashMap<>();

		State(MavenSettings settings) {
			file = settings.get("maven.state.file")!=null
					? new File(settings.get("maven.state.file"))
					: new File(settings.file().getParentFile(), "maven-deployments.properties");
			if(file.isFile()) {
				Properties properties = new Properties();
				try(InputStreamReader reader = new InputStreamReader(new FileInputStream(file), StandardCharsets.UTF_8)){
					properties.load(reader);
				} catch (IOException e) {
					throw new BuildException("Unable to read "+file+": "+e.getMessage(), e);
				}
				for(String id : new TreeSet<>(properties.stringPropertyNames())) {
					String[] value = properties.getProperty(id).split("\\|", 2);
					entries.put(id, new String[] {value[0], value.length>1 ? value[1] : ""});
				}
			}
		}

		List<String> ids() {
			return new ArrayList<>(entries.keySet());
		}

		String state(String id) {
			String[] entry = entries.get(id);
			return entry==null ? null : entry[0];
		}

		String name(String id) {
			String[] entry = entries.get(id);
			return entry==null ? "" : entry[1];
		}

		String nameOf(String id) {
			String name = removedNames.get(id);
			return name!=null ? name : name(id);
		}

		/** An open (not failed, not published) deployment of this name. */
		String openDeployment(String name) {
			for(Map.Entry<String,String[]> entry : entries.entrySet()) {
				if(entry.getValue()[1].equals(name) && OPEN_STATES.contains(entry.getValue()[0]))
					return entry.getKey();
			}
			return null;
		}

		void put(String id, String state, String name) {
			entries.put(id, new String[] {state, name});
		}

		void remove(String id) {
			String[] entry = entries.remove(id);
			if(entry!=null)
				removedNames.put(id, entry[1]);
		}

		void save() {
			Properties properties = new Properties();
			for(Map.Entry<String,String[]> entry : entries.entrySet())
				properties.setProperty(entry.getKey(), entry.getValue()[0]+"|"+entry.getValue()[1]);
			try {
				if(properties.isEmpty()) {
					Files.deleteIfExists(file.toPath());
					return;
				}
				try(OutputStreamWriter writer = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.UTF_8)){
					properties.store(writer, "Maven deployments (maven-upload), not under version control");
				}
			} catch (IOException e) {
				throw new BuildException("Unable to write "+file+": "+e.getMessage(), e);
			}
		}
	}

	public void setAction(String action) {
		this.action = action;
	}

	public void setProperty(String property) {
		this.property = property;
	}

	public void setStagingDirectory(String stagingDirectory) {
		this.stagingDirectory = stagingDirectory;
	}
}
