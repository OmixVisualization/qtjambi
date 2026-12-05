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
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.Base64;
import java.util.UUID;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * HTTP access to the repository: the publisher API of the Central Portal (maven.url) for releases and the
 * snapshot repository (maven.snapshot.url). Requests are retried on connection errors and on 429/5xx.
 * The authorization header is never logged.
 */
final class MavenRepository {
	static final String DEFAULT_URL = "https://central.sonatype.com/api/v1/publisher";
	static final String DEFAULT_SNAPSHOT_URL = "https://central.sonatype.com/repository/maven-snapshots";
	static final class Response{
		final int status;
		final String body;
		Response(int status, String body) {
			this.status = status;
			this.body = body;
		}
		boolean ok() {
			return status/100==2;
		}
	}

	/** A request body: bytes, or a file wrapped into multipart/form-data. */
	private interface Body{
		long length();
		String contentType();
		void write(OutputStream out) throws IOException;
	}

	private final Task task;
	private final MavenSettings settings;
	private final String authorization;
	private final String apiUrl;
	private final int retries;
	private final long retryWait;
	private final int timeout;

	MavenRepository(Task task, MavenSettings settings, MavenSettings.Credentials credentials) {
		this.task = task;
		this.settings = settings;
		this.authorization = "Basic "+Base64.getEncoder().encodeToString((credentials.username+":"+credentials.password).getBytes(StandardCharsets.UTF_8));
		this.apiUrl = trimSlash(settings.get("maven.url", DEFAULT_URL));
		this.retries = settings.getInt("maven.retry.count", 2);
		this.retryWait = settings.getDuration("maven.retry.wait", "4m");
		this.timeout = (int)Math.min(Integer.MAX_VALUE, settings.getDuration("maven.timeout", "10m"));
		task.log("Repository credentials from "+credentials.source, Project.MSG_VERBOSE);
	}

	static String trimSlash(String url) {
		return url.endsWith("/") ? url.substring(0, url.length()-1) : url;
	}

	private static String encode(String value) {
		try {
			return URLEncoder.encode(value, "UTF-8");
		} catch (java.io.UnsupportedEncodingException e) {
			throw new IllegalStateException(e);
		}
	}

	// ---------------------------------------------------------------------------------------------------------
	// Central Portal publisher API

	/** Uploads a bundle, returns the deployment id. */
	String upload(File bundle, String name, String publishingType) {
		Response response = send("POST", apiUrl+"/upload?name="+encode(name)+"&publishingType="+encode(publishingType), multipart(bundle));
		if(!response.ok())
			throw new BuildException("Upload of "+bundle.getName()+" failed: HTTP "+response.status+" "+response.body);
		return response.body.trim();
	}

	/** The deployment state (PENDING, VALIDATING, VALIDATED, PUBLISHING, PUBLISHED, FAILED), null if unknown. */
	String status(String id, StringBuilder details) {
		Response response = send("POST", apiUrl+"/status?id="+encode(id), null);
		if(response.status==404)
			return null;
		if(!response.ok())
			throw new BuildException("Status of deployment "+id+" failed: HTTP "+response.status+" "+response.body);
		if(details!=null)
			details.append(response.body);
		return jsonString(response.body, "deploymentState");
	}

	void publish(String id) {
		Response response = send("POST", apiUrl+"/deployment/"+encode(id), null);
		if(!response.ok())
			throw new BuildException("Publishing deployment "+id+" failed: HTTP "+response.status+" "+response.body);
	}

	void drop(String id) {
		Response response = send("DELETE", apiUrl+"/deployment/"+encode(id), null);
		if(!response.ok() && response.status!=404)
			throw new BuildException("Dropping deployment "+id+" failed: HTTP "+response.status+" "+response.body);
	}

	/** Whether namespace:name:version is published already. */
	boolean isPublished(String namespace, String name, String version) {
		Response response = send("GET", apiUrl+"/published?namespace="+encode(namespace)+"&name="+encode(name)+"&version="+encode(version), null);
		if(!response.ok())
			throw new BuildException("Query of "+namespace+":"+name+":"+version+" failed: HTTP "+response.status+" "+response.body);
		return "true".equals(jsonValue(response.body, "published"));
	}

	static String jsonString(String json, String key) {
		Matcher matcher = Pattern.compile("\""+Pattern.quote(key)+"\"\\s*:\\s*\"((?:[^\"\\\\]|\\\\.)*)\"").matcher(json);
		return matcher.find() ? matcher.group(1) : null;
	}

	static String jsonValue(String json, String key) {
		Matcher matcher = Pattern.compile("\""+Pattern.quote(key)+"\"\\s*:\\s*([a-zA-Z0-9.\\-]+)").matcher(json);
		return matcher.find() ? matcher.group(1) : null;
	}

	// ---------------------------------------------------------------------------------------------------------
	// plain repository access (snapshots)

	/** The content of a repository file, null if it does not exist. */
	String get(String url) {
		Response response = send("GET", url, null);
		if(response.status==404)
			return null;
		if(!response.ok())
			throw new BuildException("GET "+url+" failed: HTTP "+response.status+" "+response.body+hint(response.status));
		return response.body;
	}

	void put(String url, File file) {
		check(url, send("PUT", url, fileBody(file)));
	}

	void put(String url, byte[] content) {
		check(url, send("PUT", url, bytesBody(content, "application/octet-stream")));
	}

	private static void check(String url, Response response) {
		if(!response.ok())
			throw new BuildException("PUT "+url+" failed: HTTP "+response.status+" "+response.body+hint(response.status));
	}

	/** Likely cause of a refused snapshot request. */
	private static String hint(int status) {
		switch(status) {
		case 401: return " (credentials rejected: user token of the Central Portal expected, see maven.credentials)";
		case 403: return " (not allowed: are SNAPSHOTs enabled for the namespace in the Central Portal, does the token belong to its account?)";
		default: return "";
		}
	}

	// ---------------------------------------------------------------------------------------------------------

	private Response send(String method, String url, Body body) {
		for(int attempt = 0;; ++attempt) {
			try {
				Response response = sendOnce(method, url, body);
				if((response.status==429 || response.status/100==5) && attempt<retries) {
					waitBeforeRetry(method+" "+url+": HTTP "+response.status, attempt);
					continue;
				}
				return response;
			} catch (IOException e) {
				if(attempt>=retries)
					throw new BuildException(method+" "+url+" failed: "+e, e);
				waitBeforeRetry(method+" "+url+": "+e.getMessage(), attempt);
			}
		}
	}

	private void waitBeforeRetry(String reason, int attempt) {
		task.log(reason+", retrying in "+(retryWait/1000)+" s ("+(attempt+1)+"/"+retries+")", Project.MSG_WARN);
		sleep(retryWait);
	}

	static void sleep(long millis) {
		if(millis<=0)
			return;
		try {
			Thread.sleep(millis);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException("interrupted", e);
		}
	}

	private Response sendOnce(String method, String url, Body body) throws IOException {
		HttpURLConnection connection = (HttpURLConnection)new URL(url).openConnection();
		try {
			connection.setRequestMethod(method);
			connection.setConnectTimeout(Math.min(timeout, 60000));
			connection.setReadTimeout(timeout);
			connection.setRequestProperty("Authorization", authorization);
			connection.setRequestProperty("Accept", "*/*");
			connection.setRequestProperty("User-Agent", "qtjambi-ant-maven-upload");
			if(body!=null) {
				connection.setDoOutput(true);
				connection.setRequestProperty("Content-Type", body.contentType());
				connection.setFixedLengthStreamingMode(body.length());
				try(OutputStream out = connection.getOutputStream()){
					body.write(out);
				}
			}else if("POST".equals(method)) {
				connection.setDoOutput(true);
				connection.setFixedLengthStreamingMode(0);
				connection.getOutputStream().close();
			}
			int status = connection.getResponseCode();
			InputStream in = status>=400 ? connection.getErrorStream() : connection.getInputStream();
			String text = "";
			if(in!=null) {
				try(InputStream stream = in){
					ByteArrayOutputStream buffer = new ByteArrayOutputStream();
					byte[] chunk = new byte[8192];
					int n;
					while((n = stream.read(chunk))>0)
						buffer.write(chunk, 0, n);
					text = new String(buffer.toByteArray(), StandardCharsets.UTF_8);
				}
			}
			return new Response(status, text);
		}finally {
			connection.disconnect();
		}
	}

	private static Body bytesBody(byte[] content, String contentType) {
		return new Body() {
			public long length() { return content.length; }
			public String contentType() { return contentType; }
			public void write(OutputStream out) throws IOException { out.write(content); }
		};
	}

	private static Body fileBody(File file) {
		return new Body() {
			public long length() { return file.length(); }
			public String contentType() { return "application/octet-stream"; }
			public void write(OutputStream out) throws IOException { copy(file, out); }
		};
	}

	private static Body multipart(File file) {
		String boundary = "----"+UUID.randomUUID();
		byte[] head = ("--"+boundary+"\r\n"
				+"Content-Disposition: form-data; name=\"bundle\"; filename=\""+file.getName()+"\"\r\n"
				+"Content-Type: application/octet-stream\r\n\r\n").getBytes(StandardCharsets.UTF_8);
		byte[] tail = ("\r\n--"+boundary+"--\r\n").getBytes(StandardCharsets.UTF_8);
		return new Body() {
			public long length() { return head.length+file.length()+tail.length; }
			public String contentType() { return "multipart/form-data; boundary="+boundary; }
			public void write(OutputStream out) throws IOException {
				out.write(head);
				copy(file, out);
				out.write(tail);
			}
		};
	}

	private static void copy(File file, OutputStream out) throws IOException {
		try(InputStream in = new FileInputStream(file)){
			byte[] chunk = new byte[65536];
			int n;
			while((n = in.read(chunk))>0)
				out.write(chunk, 0, n);
		}
	}

	MavenSettings settings() {
		return settings;
	}
}
