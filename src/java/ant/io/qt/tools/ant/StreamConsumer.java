/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.PrintStream;

import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

public class StreamConsumer extends Thread {

    public StreamConsumer(InputStream in, PrintStream out) {
        this.in = in;
        this.out = out;
        this.project = null;
        this.task = null;
        this.level = Project.MSG_INFO;
    }

    /**
     * Logs each line through the project, labeled with the task's name (like ant's own exec task).
     * Writing to System.out would label the lines with the outermost task of the top-level project
     * (e.g. foreach-version), because antcall runs the targets in sub projects.
     */
    public StreamConsumer(InputStream in, Project project, Task task, int level) {
        this.in = in;
        this.out = null;
        this.project = project;
        this.task = task;
        this.level = level;
    }

    @Override
    public void run() {
        BufferedReader reader = null;
        String line;
        if(in!=null) try {
            reader = new BufferedReader(new InputStreamReader(in));
            while((line = reader.readLine()) != null) {
                if(project != null) {
                    if(task != null)
                        AntUtil.log(project, task, line, level);
                    else
                        project.log(line, level);
                }else if(out != null)
                    out.println(line);
            }
            reader.close();
            reader = null;
            in.close();
            in = null;
        } catch(IOException e) {
            e.printStackTrace();
        } finally {
            if(reader != null) {
                try {
                    reader.close();
                } catch(IOException eat) {
                }
                reader = null;
            }
            if(in != null) {
                try {
                    in.close();
                } catch(IOException eat) {
                }
                in = null;
            }
        }
    }

    private final PrintStream out;
    private final Project project;
    private final Task task;
    private final int level;
    private InputStream in;
}
