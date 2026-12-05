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
package io.qt.autotests;

import java.util.Iterator;
import java.util.NoSuchElementException;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QDir;
import io.qt.core.QDirIterator;
import io.qt.core.QDirListing;
import io.qt.core.QDirListing.DirEntry;
import io.qt.core.QLibraryInfo;

public class TestQDirListingQt68 extends ApplicationInitializer {
	
	@Test
    public void test() throws IllegalAccessException {
		QDirIterator dirIterator = new QDirIterator(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath), QDir.Filter.NoDotAndDotDot.combined(QDir.Filter.AllEntries));
		QDirListing listing = new QDirListing(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath));
		QDirListing.Sentinel end = listing.constEnd();
		for(QDirListing.ConstIterator iter = listing.constBegin(); !iter.equals(end); iter.advance()){
			Assertions.assertTrue(dirIterator.hasNext());
			Assertions.assertEquals(dirIterator.next(), iter.get().absoluteFilePath());
		}
		dirIterator = new QDirIterator(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath), QDir.Filter.NoDotAndDotDot.combined(QDir.Filter.AllEntries));
		for(DirEntry entry : listing) {
			Assertions.assertTrue(dirIterator.hasNext());
			Assertions.assertEquals(dirIterator.next(), entry.absoluteFilePath());			
		}
		Iterator<DirEntry> iterator = listing.iterator();
		dirIterator = new QDirIterator(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath), QDir.Filter.NoDotAndDotDot.combined(QDir.Filter.AllEntries));
		while(iterator.hasNext()) {
			Assertions.assertTrue(dirIterator.hasNext());
			Assertions.assertEquals(dirIterator.next(), iterator.next().absoluteFilePath());
		}
		listing = new QDirListing(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath));
		QDirListing.ConstIterator iter = listing.constBegin();
		// The plugins path may be empty or missing (e.g. unresolvable Qt prefix under qemu emulation):
		// dereferencing begin of an empty listing is not possible, so the dispose check needs an entry.
		if(!iter.equals(listing.constEnd())) {
			QDirListing.DirEntry entry = iter.get();
			listing.dispose();
			Assertions.assertTrue(iter.isDisposed());
			Assertions.assertTrue(entry.isDisposed());
		}else {
			listing.dispose();
			Assertions.assertTrue(iter.isDisposed());
		}
		listing = new QDirListing(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath));
		iter = listing.constBegin();
		end = listing.constEnd();
		try {
			end.get();
			Assertions.fail("NoSuchElementException expected to be thrown.");
		} catch (NoSuchElementException e) {
		}
		try {
			end.advance();
			Assertions.fail("UnsupportedOperationException expected to be thrown.");
		} catch (UnsupportedOperationException e) {
		}
		try {
			end.advance(-1);
			Assertions.fail("UnsupportedOperationException expected to be thrown.");
		} catch (UnsupportedOperationException e) {
		}
    }
}
