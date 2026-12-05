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

import java.io.FilterInputStream;
import java.io.FilterOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;

import org.apache.tools.ant.Project;

/**
 * Progress display of a synchronization step: a background thread reports every few seconds (property
 * sync.progress.interval, seconds, default 5; 0 disables it) how far the step is, so that a slow transfer can be
 * told apart from a hanging one: transferred bytes and files of the total, rate, the current file and how long
 * no data has arrived. Reports go to the ant log (or stdout without project).
 */
final class SyncProgress implements AutoCloseable {
	private final Project project;
	private final String label;
	private final int totalFiles;
	private final long totalBytes;
	private final long start = System.currentTimeMillis();
	private final AtomicLong bytes = new AtomicLong();
	private final AtomicInteger files = new AtomicInteger();
	private volatile String current;
	private volatile String status;
	private volatile long lastData = System.currentTimeMillis();
	private final Thread reporter;

	/**
	 * @param totalFiles number of files to transfer, -1 if unknown
	 * @param totalBytes number of bytes to transfer, -1 if unknown
	 */
	SyncProgress(Project project, String label, int totalFiles, long totalBytes) {
		this.project = project;
		this.label = label;
		this.totalFiles = totalFiles;
		this.totalBytes = totalBytes;
		long interval = interval(project);
		if(interval>0) {
			reporter = new Thread(()->{
				try {
					while(!Thread.currentThread().isInterrupted()) {
						Thread.sleep(interval);
						log(report(false));
					}
				} catch (InterruptedException e) {
				}
			}, "qtjambi-sync-progress");
			reporter.setDaemon(true);
			reporter.start();
		}else {
			reporter = null;
		}
	}

	private static long interval(Project project) {
		String value = project==null ? null : project.getProperty("sync.progress.interval");
		if(value!=null) {
			try {
				return (long)(Double.parseDouble(value.trim())*1000);
			} catch (NumberFormatException e) {
			}
		}
		return 5000;
	}

	/** Bytes transferred. */
	void bytes(long n) {
		if(n>0) {
			bytes.addAndGet(n);
			lastData = System.currentTimeMillis();
		}
	}

	/** Starts the next file. */
	void file(String name) {
		current = name;
		files.incrementAndGet();
		lastData = System.currentTimeMillis();
	}

	private volatile boolean silentStep;

	/**
	 * For steps that report nothing while running (a tool without output, waiting for a device): only the
	 * elapsed time is reported, without "no data for ...".
	 */
	SyncProgress silent() {
		silentStep = true;
		return this;
	}

	/** Free text instead of the counters (e.g. the progress line of rsync). */
	void status(String status) {
		this.status = status;
		lastData = System.currentTimeMillis();
	}

	OutputStream wrap(OutputStream out) {
		return new FilterOutputStream(out) {
			@Override
			public void write(byte[] b, int off, int len) throws IOException {
				out.write(b, off, len);
				bytes(len);
			}
			@Override
			public void write(int b) throws IOException {
				out.write(b);
				bytes(1);
			}
		};
	}

	InputStream wrap(InputStream in) {
		return new FilterInputStream(in) {
			@Override
			public int read(byte[] b, int off, int len) throws IOException {
				int n = in.read(b, off, len);
				bytes(n);
				return n;
			}
			@Override
			public int read() throws IOException {
				int n = in.read();
				if(n>=0)
					bytes(1);
				return n;
			}
		};
	}

	private String report(boolean finished) {
		long now = System.currentTimeMillis();
		long seconds = Math.max(1, (now-start)/1000);
		StringBuilder text = new StringBuilder("  ").append(label).append(": ");
		if(status!=null) {
			text.append(status);
		}else {
			long transferred = bytes.get();
			text.append(size(transferred));
			if(totalBytes>=0) {
				text.append(" of ").append(size(totalBytes));
				if(totalBytes>0)
					text.append(" (").append(Math.min(100, transferred*100/totalBytes)).append("%)");
			}
			text.append(", ").append(Math.max(0, files.get() - (finished ? 0 : 1)));
			if(totalFiles>=0)
				text.append(" of ").append(totalFiles);
			text.append(" files, ").append(size(transferred/seconds)).append("/s");
		}
		text.append(", ").append(duration(seconds));
		if(!finished) {
			long idle = (now-lastData)/1000;
			if(idle>=10 && !silentStep)
				text.append(", no data for ").append(duration(idle));
			String file = current;
			if(file!=null && status==null)
				text.append(", ").append(file);
		}else {
			text.append(" - done");
		}
		return text.toString();
	}

	private void log(String text) {
		if(project!=null)
			project.log(text, Project.MSG_INFO);
		else
			System.out.println(text);
	}

	private static String size(long bytes) {
		if(bytes<1024)
			return bytes + " B";
		if(bytes<1024L*1024)
			return String.format("%.1f KB", bytes/1024.0);
		if(bytes<1024L*1024*1024)
			return String.format("%.1f MB", bytes/(1024.0*1024));
		return String.format("%.2f GB", bytes/(1024.0*1024*1024));
	}

	private static String duration(long seconds) {
		return seconds<60 ? seconds + " s" : String.format("%d:%02d min", seconds/60, seconds%60);
	}

	/** rsync option for an overall progress line (rsync 3.1 or later). */
	static final java.util.List<String> RSYNC_PROGRESS = java.util.Arrays.asList("--info=progress2", "--no-inc-recursive");

	/**
	 * Runs rsync (with {@link #RSYNC_PROGRESS} if supported) and reports its latest progress line
	 * ("1,234,567  45%  12.34MB/s  0:00:10 (xfr#12, to-chk=100/2000)") every interval.
	 */
	static void runRsync(Project project, String label, java.util.List<String> command) throws IOException {
		try(SyncProgress progress = new SyncProgress(project, label, -1, -1)){
			progress.status("comparing files");
			Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
			process.getOutputStream().close();
			StringBuilder output = new StringBuilder();
			StringBuilder line = new StringBuilder();
			try(java.io.Reader in = new java.io.InputStreamReader(process.getInputStream(), java.nio.charset.StandardCharsets.UTF_8)){
				int c;
				while((c = in.read())>=0) {
					if(c=='\r' || c=='\n') {
						String text = line.toString().trim();
						line.setLength(0);
						if(text.matches("[\\d,.]+\\s+\\d+%.*"))
							progress.status(text.replaceAll("\\s+", " "));
						else if(!text.isEmpty() && output.length()<20000)
							output.append(text).append('\n');
					}else {
						line.append((char)c);
					}
				}
			}
			int exit = process.waitFor();
			if(exit!=0)
				throw new IOException(String.join(" ", command) + " failed (" + exit + "): " + output.toString().trim());
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new IOException(e);
		}
	}

	/**
	 * Runs a command whose output lists one processed file per line (e.g. tar -v) and reports the number of files
	 * and the latest one every interval.
	 */
	static void runCountingLines(Project project, String label, java.util.List<String> command) throws IOException {
		try(SyncProgress progress = new SyncProgress(project, label, -1, -1)){
			Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
			process.getOutputStream().close();
			StringBuilder output = new StringBuilder();
			try(java.io.BufferedReader in = new java.io.BufferedReader(new java.io.InputStreamReader(process.getInputStream(), java.nio.charset.StandardCharsets.UTF_8))){
				String line;
				while((line = in.readLine())!=null) {
					line = line.trim();
					if(line.isEmpty())
						continue;
					progress.file(line);
					if(output.length()<20000)
						output.append(line).append('\n');
				}
			}
			int exit = process.waitFor();
			if(exit!=0)
				throw new IOException(String.join(" ", command) + " failed (" + exit + "): " + output.toString().trim());
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new IOException(e);
		}
	}

	/** Stops the reports; with a report of the totals if the step took longer than one report interval. */
	@Override
	public void close() {
		if(reporter!=null) {
			reporter.interrupt();
			if(System.currentTimeMillis()-start >= interval(project))
				log(report(true));
		}
	}
}
