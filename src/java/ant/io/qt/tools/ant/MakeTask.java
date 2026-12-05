/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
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
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

package io.qt.tools.ant;

import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;
import org.apache.tools.ant.Task;

import io.qt.tools.ant.OSInfo.OperationSystem;

public class MakeTask extends Task {

    private String msg = "";
    private String target;
    private String dir = ".";
    private boolean silent = false;
    private boolean failOnError = true;
    private boolean isTools;

    private String makeName(OSInfo osInfo) {
    	String compilerError = (String)PropertyHelper.getProperty(getProject(), "qtjambi.compiler.error");
    	if(compilerError!=null && !compilerError.isEmpty())
    		throw new BuildException(compilerError);
        if(isTools) {
            String make = System.getenv("MAKE");
            if(make !=  null)
                return make;
        	String compilerPathValue = (String)PropertyHelper.getProperty(getProject(), "tools.compiler.path");
        	if(compilerPathValue!=null && !compilerPathValue.isEmpty()) {
	        	switch(osInfo.os()) {
		        case Windows:
		            String compiler = (String)PropertyHelper.getProperty(getProject(), Constants.TOOLS_COMPILER);
		
		            if(FindCompiler.Compiler.MinGW.toString().equals(compiler)
	            			|| FindCompiler.Compiler.MinGW_W64.toString().equals(compiler)
	            			|| FindCompiler.Compiler.LLVM_MinGW_W64.toString().equals(compiler))
		                return new File(compilerPathValue, "mingw32-make.exe").getAbsolutePath();
		            return new File(compilerPathValue, "nmake.exe").getAbsolutePath();
				default:
					break;
		        }
	        	return new File(compilerPathValue, osInfo.os()==OSInfo.OperationSystem.Windows ? "make.exe" : "make").getAbsolutePath();
        	}else {
        		switch(osInfo.os()) {
    	        case Windows:
    	            String compiler = (String)PropertyHelper.getProperty(getProject(), Constants.COMPILER);
    	
    	            if(FindCompiler.Compiler.MinGW.toString().equals(compiler) 
    	            		|| FindCompiler.Compiler.MinGW_W64.toString().equals(compiler)
    	            		|| FindCompiler.Compiler.LLVM_MinGW_W64.toString().equals(compiler))
    	                return "mingw32-make";
    	            if(!"false".equalsIgnoreCase((String)PropertyHelper.getProperty(getProject(), "parallel"))) {
	    	            String qtdir = (String)PropertyHelper.getProperty(getProject(), "qtjambi.qtdir");
	    	            if(qtdir!=null) {
	    	            	File jom = new File(qtdir);
	    	            	jom = new File(jom.getParentFile().getParentFile(), "Tools\\QtCreator\\bin\\jom\\jom.exe");
	    	            	if(jom.exists())
	    	            		return jom.getAbsolutePath();
	    	            }
    	            }
    	            return "nmake";
    			default:
    				break;
    	        }
    	        return "make";
        	}
        }else {
	        String make_tool = (String)PropertyHelper.getProperty(getProject(), "make.tool");
	        if(make_tool!=null && !make_tool.isEmpty()){
	            return make_tool;
	        }
	        if(CrossHost.of(getProject())!=null)
	        	return "make"; // make on the cross host

	        if(osInfo.crossOS()!=osInfo.os() && osInfo.crossOS()==OperationSystem.Android) {
	        	String ndkRoot = (String)PropertyHelper.getProperty(getProject(), "qtjambi.android.ndk");
	        	if(ndkRoot!=null && !ndkRoot.isEmpty()) {
	        		File nrkRootFile = new File(ndkRoot);
	        		if(nrkRootFile.isDirectory()) {
		    	        switch(osInfo.os()) {
		    	        case Windows:
		    	        	return nrkRootFile.getAbsolutePath() + "\\prebuilt\\windows-x86_64\\bin\\make.exe";
		    	        case MacOS:
		    	        	return nrkRootFile.getAbsolutePath() + "/prebuilt/darwin-x86_64/bin/make";
		    	        case Linux:
		    	        	return nrkRootFile.getAbsolutePath() + "/prebuilt/linux-x86_64/bin/make";
		    			default:
		    				break;
		    	        }
	        		}
	        	}
	        }
	        String make = System.getenv("MAKE");
	        if(make !=  null)
	            return make;
	        switch(osInfo.os()) {
	        case Windows:
	            String compiler = (String)PropertyHelper.getProperty(getProject(), Constants.COMPILER);
	
	            if(FindCompiler.Compiler.MinGW.toString().equals(compiler) 
	            		|| FindCompiler.Compiler.MinGW_W64.toString().equals(compiler)
	            		|| FindCompiler.Compiler.LLVM_MinGW_W64.toString().equals(compiler))
	                return "mingw32-make";
	            String qtdir = (String)PropertyHelper.getProperty(getProject(), "qtjambi.qtdir");
	            if(qtdir!=null) {
	            	File jom = new File(qtdir);
	            	jom = new File(jom.getParentFile().getParentFile(), "Tools\\QtCreator\\bin\\jom\\jom.exe");
	            	if(jom.exists())
	            		return jom.getAbsolutePath();
	            }
	            return "nmake";
			default:
				break;
	        }
	        return "make";
        }
    }

    @Override
    public void execute() throws BuildException {
    	OSInfo osInfo = OSInfo.instance(getProject());
        AntUtil.log(this, msg, Project.MSG_INFO);

        String makeName = makeName(osInfo);
        List<String> commandArray = new ArrayList<String>();
        commandArray.add(makeName);

        if(silent && osInfo.os() != OSInfo.OperationSystem.Windows) {
            commandArray.add("-s");
        }

        try {
            final String makeOptions = System.getenv("MAKEOPTS");
            List<String> list = Util.safeSplitStringTokenizer(makeOptions);
            if(list != null)
                commandArray.addAll(list);
        } catch(SecurityException e) {
        }
        try {
	        String makeOptions = (String)PropertyHelper.getProperty(getProject(), "make.args");
            List<String> list = Util.safeSplitStringTokenizer(makeOptions);
            if(list != null)
                commandArray.addAll(list);
        } catch(SecurityException e) {
        }

        PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(getProject());
        if (!"false".equalsIgnoreCase(AntUtil.getPropertyAsString(propertyHelper, "parallel"))
        		&& !makeName.endsWith("nmake.exe")
        		&& !makeName.endsWith("jom.exe")) {
        	boolean hasJArg = false;
        	for(String arg : commandArray) {
        		if(arg.startsWith("-j")) {
        			hasJArg = true;
        			break;
        		}
        	}
        	// jobs@<spec> limits the job count (on a cross host the local processor count does not apply anyway)
        	int jobs = Constants.buildJobs(getProject());
        	if(jobs<=0)
        		jobs = Runtime.getRuntime().availableProcessors();
        	if(!hasJArg && !makeName.endsWith("nmake") && !makeName.endsWith("nmake.exe") && jobs>1) {
        		commandArray.add("-j"+jobs);
        	}
        }

        if(target != null && !target.isEmpty())
            commandArray.add(target);

        String ldpath = AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR);
        try {
            File dirExecute = null;
            if(dir != null)
                dirExecute = new File(dir);
            if(isTools) {
            	String compilerPathValue = (String)PropertyHelper.getProperty(getProject(), "tools.compiler.path");
            	// environment of the host toolchain (e.g. MSVC loaded from vcvarsall.bat)
            	Map<String, String> env = Toolchain.environment(getProject(), true);
            	if(compilerPathValue!=null && !compilerPathValue.isEmpty()) {
            		String path = env.get("PATH");
            		env.put("PATH", new File(compilerPathValue).getAbsolutePath() + (path==null || path.isEmpty() ? "" : File.pathSeparator + path));
            	}
            	Exec.execute(this, commandArray, dirExecute, getProject(), null, ldpath, env);
            }else if(CrossHost.of(getProject())!=null) {
            	// make runs on the cross host (e.g. inside of WSL); the local environment is not passed through
            	CrossHost crossHost = CrossHost.of(getProject());
            	File workDir = Util.makeCanonical(dirExecute==null ? new File(".") : dirExecute);
            	crossHost.pushBuildInputs(getProject()); // sources and generator output into the host's working directory
            	crossHost.mkdirs(workDir);
            	try {
            		Exec.execute(this, crossHost.command(workDir, crossHost.buildEnvironment(getProject()), commandArray), dirExecute, getProject(), null, null, new TreeMap<>());
            	}finally {
            		crossHost.pullBuildResults(getProject()); // libraries etc. back for bundling the native jars here
            	}
            }else {
            	String path = null;
            	Map<String, String> newEnv = null;
            	if(osInfo.crossOS()!=osInfo.os() && osInfo.crossOS()==OperationSystem.Android) {
    	        	String ndkRoot = (String)PropertyHelper.getProperty(getProject(), "qtjambi.android.ndk");
    	        	if(ndkRoot!=null) {
    	        		newEnv = new TreeMap<>();
    	        		newEnv.put("ANDROID_NDK_ROOT", ndkRoot.replace('\\', '/'));
    	        		File nrkRootFile = new File(ndkRoot);
    	        		// NDK host tools of this machine (the NDK has x86_64 host binaries only, also for arm64 Macs)
    	        		String hostTag = null;
    	    	        switch(osInfo.os()) {
    	    	        case Windows: hostTag = "windows-x86_64"; break;
    	    	        case MacOS: hostTag = "darwin-x86_64"; break;
    	    	        case Linux: hostTag = "linux-x86_64"; break;
    	    			default: break;
    	    	        }
    	    	        if(hostTag!=null) {
    	    	        	path = new File(nrkRootFile, "prebuilt" + File.separator + hostTag + File.separator + "bin").getAbsolutePath()
    	    	        			+ File.pathSeparator
    	    	        			+ new File(nrkRootFile, "toolchains" + File.separator + "llvm" + File.separator + "prebuilt" + File.separator + hostTag + File.separator + "bin").getAbsolutePath();
    	    	        	// Exec ignores the path argument with an environment: the NDK tools first on the PATH of this process
    	    	        	String systemPath = Toolchain.getEnv(System.getenv(), "PATH");
    	    	        	newEnv.put("PATH", path + (systemPath==null || systemPath.isEmpty() ? "" : File.pathSeparator + systemPath));
    	    	        }
    	        	}
    	        }
            	Exec.execute(this, commandArray, dirExecute, getProject(), path, ldpath, newEnv);
            }
        } catch(BuildException e) {
            if(failOnError)
                throw e;
            else
                AntUtil.log(this, e.getMessage() + "; failOnError=" + failOnError + "; continuing", e, Project.MSG_ERR);
        }
    }

    public void setMessage(String msg) {
        this.msg = msg;
    }

    public void setTarget(String target) {
        this.target = target;
    }

    public void setSilent(boolean silent) {
        this.silent = silent;
    }

    public void setDir(String dir) {
        this.dir = dir;
    }

    public void setFailOnError(boolean failOnError) {
        this.failOnError = failOnError;
    }
    
    public void setTools(boolean tools) {
    	isTools = tools;
    }
}
