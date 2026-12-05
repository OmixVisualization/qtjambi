package io.qt.tools.ant;

import java.util.*;

import org.apache.tools.ant.*;

public class DependenciesToClassPathTask extends Task {
	
	@Override
	public void execute() throws BuildException {
		PropertyHelper props = PropertyHelper.getPropertyHelper(getProject());
		if(dependencies!=null && !dependencies.isEmpty()) {
			List<String> moduleList = new ArrayList<>();
			List<String> jarList = new ArrayList<>();
			List<String> unavailableModules = new ArrayList<>();
			Set<String> skippedModules = new HashSet<>();
			String skipped = AntUtil.getPropertyAsString(props, "skipped.qtjambi.modules");
			if (skipped != null) {
				for (String s : skipped.split(",")) {
					skippedModules.add("qtjambi."+s);
				}
			}
			for(String dep : dependencies.split(",")) {
				dep = dep.trim();
				if(!dep.isEmpty()) {
					moduleList.add(dep);
					if(skippedModules.contains(dep))
						unavailableModules.add(dep);
					dep = dep.replace('.', '-');
					jarList.add(dep + "-" + jarVersion + ".jar");
				}
			}
			if(!unavailableModules.isEmpty()) {
				throw new BuildException("Module "+module+" has unavailable dependencies: "+String.join(", ", unavailableModules));
			}
			// javac resolves the requires transitive of the dependencies: their modules have to be on the module path, too.
			// They are built before the direct dependencies, so waiting for these is sufficient.
			List<String> pending = new ArrayList<>(moduleList);
			Set<String> visited = new HashSet<>(moduleList);
			while(!pending.isEmpty()) {
				for(String dep : requiredModules(props, pending.remove(0))) {
					if(!visited.add(dep) || dep.equals(module) || skippedModules.contains(dep))
						continue;
					pending.add(dep);
					jarList.add(dep.replace('.', '-') + "-" + jarVersion + ".jar");
				}
			}
			dependencies = String.join(",", jarList);
			ThreadedSubantTask.waitForModules(getProject(), moduleList);
		}
		props.setProperty(property, dependencies, true);
	}
	
	/** qtjambi.required.modules of the module's build.properties (generator output, else source directory). */
	private static List<String> requiredModules(PropertyHelper props, String module) {
		List<String> result = new ArrayList<>();
		java.io.File buildProperties = null;
		String generatorDir = AntUtil.getPropertyAsString(props, "qtjambi.generator.outputdir");
		if(generatorDir!=null)
			buildProperties = new java.io.File(generatorDir, "java/"+module+"/build.properties");
		if(buildProperties==null || !buildProperties.isFile()) {
			String sourceDir = AntUtil.getPropertyAsString(props, "java.srcdir");
			if(sourceDir!=null)
				buildProperties = new java.io.File(sourceDir, "modules/"+module+"/build.properties");
		}
		if(buildProperties!=null && buildProperties.isFile()) {
			Properties properties = new Properties();
			try(java.io.FileInputStream stream = new java.io.FileInputStream(buildProperties)){
				properties.load(stream);
			} catch (java.io.IOException e) {
				return result;
			}
			for(String m : properties.getProperty("qtjambi.required.modules", "").split(",")) {
				m = m.trim();
				if(!m.isEmpty())
					result.add(m);
			}
		}
		return result;
	}

	private String property;
	private String dependencies;
	private String module;
	public String getModule() {
		return module;
	}
	public void setModule(String module) {
		this.module = module;
	}
	public void setDependencies(String dependencies) {
		this.dependencies = dependencies;
	}
	public void setJarVersion(String jarVersion) {
		this.jarVersion = jarVersion;
	}

	private String jarVersion;
	
	public void setProperty(String property) {
		this.property = property;
	}
}
