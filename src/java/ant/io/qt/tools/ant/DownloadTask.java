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
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * <code>&lt;download src="..." dest="..."/&gt;</code>: downloads a file like Ant's &lt;get&gt;, with
 * <ul>
 * <li>progress reports every sync.progress.interval seconds (transferred data of the total, rate, "no data for
 *     &lt;n&gt; s" if the connection stalls),</li>
 * <li>the Windows certificate store in addition to the JDK's (TLS-inspecting proxies),</li>
 * <li>no partial file: the download goes to &lt;dest&gt;.part, which is renamed when complete and deleted on failure.</li>
 * </ul>
 * A failure throws a BuildException (handled by &lt;trycatch&gt; where the build continues without the file).
 */
public class DownloadTask extends Task {
	private String src;
	private File dest;

	public void setSrc(String src) { this.src = src; }
	public void setDest(File dest) { this.dest = dest; }

	@Override
	public void execute() throws BuildException {
		if(src==null || src.isEmpty())
			throw new BuildException("src is required", getLocation());
		if(dest==null)
			throw new BuildException("dest is required", getLocation());
		File target = dest.getAbsoluteFile();
		target.getParentFile().mkdirs();
		File part = new File(target.getParentFile(), target.getName() + ".part");
		AntUtil.log(this, "Downloading " + src + " to " + target, Project.MSG_INFO);
		boolean done = false;
		try {
			java.net.HttpURLConnection connection = JdkProvider.connect(src);
			try(SyncProgress progress = new SyncProgress(getProject(), "download " + target.getName(), 1, connection.getContentLengthLong());
					InputStream in = progress.wrap(connection.getInputStream()); OutputStream out = Files.newOutputStream(part.toPath())){
				progress.file(target.getName());
				byte[] buffer = new byte[1<<16];
				int n;
				while((n = in.read(buffer))>0)
					out.write(buffer, 0, n);
			}
			Files.move(part.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
			done = true;
		} catch (IOException e) {
			throw new BuildException("Unable to download " + src + ": " + e.getMessage(), e, getLocation());
		} finally {
			if(!done) {
				try {
					Files.deleteIfExists(part.toPath());
				} catch (IOException e) {
					AntUtil.log(this, "Unable to delete " + part + ": " + e.getMessage(), Project.MSG_WARN);
				}
			}
		}
	}
}
