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
package io.qt.internal;

import java.io.File;
import java.util.List;

/**
 * Extracts the native libraries of all native bundles on the class path into a deployment directory,
 * e.g. to populate the machine-wide deployment directory (io.qt.deploymentdir=common) in advance.
 * <p>
 * Usage: {@code java -cp <jars> io.qt.internal.LibraryExtractor [<directory>|user|common]}
 * or with {@code -Dio.qt.deploymentdir=...}.
 * No library is loaded and no Qt application is created.
 * @hidden
 */
public final class LibraryExtractor {

	private LibraryExtractor() {}

	public static void main(String[] args) throws Throwable {
		String target = null;
		for (String arg : args) {
			if(!arg.startsWith("-")) {
				target = arg;
			}
		}
		if(target==null) {
			String deploymentdir = System.getProperty("io.qt.deploymentdir", "");
			if(!deploymentdir.isEmpty()) {
				target = deploymentdir;
			}
		}
		if(target==null || "temp".equalsIgnoreCase(target) || "tmp".equalsIgnoreCase(target)) {
			System.err.println("Either specify target directory path (or user or common) as program argument or by using -Dio.qt.deploymentdir JVM argument.");
			System.exit(-1);
			return;
		}
		if("user".equalsIgnoreCase(target) || "common".equalsIgnoreCase(target)) {
			System.setProperty("io.qt.deploymentdir", target.toLowerCase());
		}else {
			File targetDirectory = new File(target);
			if(!targetDirectory.isDirectory()) {
				if(!targetDirectory.mkdirs()) {
					System.err.println("Unable to create directory "+targetDirectory.getAbsolutePath());
					System.exit(-1);
					return;
				}
			}
			System.setProperty("io.qt.deploymentdir", targetDirectory.getAbsolutePath());
		}
		System.setProperty("io.qt.no-library-shutdown-hook", "true");
		// Only extract: initializing QtJambi modules would require their native libraries to be loaded.
		// The property has to be set before LibraryUtility is initialized, and initialization has to start at
		// QtJambi_LibraryUtilities (as in a regular start) because LibraryUtility depends on its properties.
		System.setProperty("io.qt.internal.extract-only", "true");
		Class.forName("io.qt.internal.QtJambi_LibraryUtilities");
		List<String> failures = LibraryUtility.extractAll(System.out);
		if(!failures.isEmpty()) {
			for (String failure : failures) {
				System.err.println("Unable to extract "+failure);
			}
			System.exit(1);
		}
	}

}
