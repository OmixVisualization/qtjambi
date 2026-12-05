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
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Finds the root directory of a Qt installation made by the Qt installer (containing &lt;version&gt;/&lt;kit&gt;)
 * on Windows: C:\Qt, the uninstall entry of the Qt MaintenanceTool, the Qt versions registered
 * in Qt Creator, and qmake in PATH.
 */
final class QtLocator {
	private QtLocator() {}

	private static File found;
	private static boolean searched;

	/** @return the Qt installation root or null */
	static synchronized File findWindowsQtRoot() {
		if(!searched) {
			searched = true;
			for(File candidate : new java.util.LinkedHashSet<>(candidates())) {
				if(isQtRoot(candidate)) {
					found = candidate.getAbsoluteFile();
					break;
				}
			}
		}
		return found;
	}

	/** A Qt installation root contains at least one &lt;major&gt;.&lt;minor&gt;.&lt;patch&gt;/&lt;kit&gt;/bin/qmake. */
	static boolean isQtRoot(File dir) {
		File[] versions = dir.listFiles(f->f.isDirectory() && f.getName().matches("\\d+\\.\\d+\\.\\d+"));
		if(versions==null)
			return false;
		for(File version : versions) {
			File[] kits = version.listFiles(File::isDirectory);
			if(kits==null)
				continue;
			for(File kit : kits) {
				if(new File(kit, "bin\\qmake.exe").isFile() || new File(kit, "bin\\qmake.bat").isFile())
					return true;
			}
		}
		return false;
	}

	private static List<File> candidates() {
		List<File> result = new ArrayList<>();
		result.add(new File("C:\\Qt"));
		// uninstall entry of the Qt online installer (MaintenanceTool.exe in the installation root)
		for(String root : Arrays.asList("HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",
										"HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",
										"HKLM\\Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall")) {
			String output = run("reg.exe", "query", root, "/s", "/f", "MaintenanceTool.exe", "/d");
			if(output!=null) {
				Matcher matcher = Pattern.compile("(?i)([A-Z]:\\\\[^\"\\r\\n]*?)\\\\MaintenanceTool\\.exe").matcher(output);
				while(matcher.find())
					result.add(new File(matcher.group(1)));
			}
		}
		// Qt versions registered in Qt Creator: <root>/<version>/<kit>/bin/qmake.exe
		String appData = System.getenv("APPDATA");
		if(appData!=null) {
			File qtversions = new File(appData, "QtProject\\qtcreator\\qtversion.xml");
			if(qtversions.isFile()) {
				try {
					String xml = new String(Files.readAllBytes(qtversions.toPath()), StandardCharsets.UTF_8);
					Matcher matcher = Pattern.compile("key=\"QMakePath\">([^<]+)<").matcher(xml);
					while(matcher.find()) {
						File root = rootOfQmake(new File(matcher.group(1)));
						if(root!=null)
							result.add(root);
					}
				} catch (IOException e) {
				}
			}
		}
		// qmake in PATH
		String path = System.getenv("PATH");
		if(path!=null) {
			for(String dir : path.split(File.pathSeparator)) {
				File qmake = new File(dir.replace("\"", ""), "qmake.exe");
				if(qmake.isFile()) {
					File root = rootOfQmake(qmake);
					if(root!=null)
						result.add(root);
				}
			}
		}
		return result;
	}

	/** &lt;root&gt;/&lt;version&gt;/&lt;kit&gt;/bin/qmake.exe to &lt;root&gt; */
	private static File rootOfQmake(File qmake) {
		File bin = qmake.getAbsoluteFile().getParentFile();
		File kit = bin==null ? null : bin.getParentFile();
		File version = kit==null ? null : kit.getParentFile();
		if(version==null || !version.getName().matches("\\d+\\.\\d+\\.\\d+"))
			return null;
		return version.getParentFile();
	}

	private static String run(String... command) {
		try {
			Process process = new ProcessBuilder(command).redirectError(ProcessBuilder.Redirect.to(new File("NUL"))).start();
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				byte[] buffer = new byte[8192];
				int n;
				while((n = in.read(buffer))>0)
					out.write(buffer, 0, n);
			}
			process.waitFor();
			return new String(out.toByteArray(), Charset.defaultCharset());
		} catch (IOException e) {
			return null;
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			return null;
		}
	}
}
