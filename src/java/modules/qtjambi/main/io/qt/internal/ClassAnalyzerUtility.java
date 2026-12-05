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
package io.qt.internal;

import java.io.Serializable;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandleInfo;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.invoke.MethodHandles.Lookup;
import java.lang.reflect.AnnotatedElement;
import java.lang.reflect.Array;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.GenericArrayType;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.lang.reflect.Parameter;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.Proxy;
import java.lang.reflect.Type;
import java.lang.reflect.TypeVariable;
import java.lang.reflect.WildcardType;
import java.util.AbstractMap;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.function.Function;

import io.qt.InternalAccess;
import io.qt.NativeAccess;
import io.qt.QMissingVirtualOverridingException;
import io.qt.QNonVirtualOverridingException;
import io.qt.QtDeclaredFinal;
import io.qt.QtFinalOverride;
import io.qt.QtInvokable;
import io.qt.QtObject;
import io.qt.QtObjectInterface;
import io.qt.QtSignalEmitterInterface;
import io.qt.QtUninvokable;
import io.qt.QtUtilities;
import io.qt.StrictNonNull;
import io.qt.core.QDataStream;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QMetaType;
import io.qt.core.QObject;
import io.qt.internal.SignalUtility.AbstractSignal;
import io.qt.internal.CoreUtility.LambdaInfo;

/**
 * @hidden
 */
final class ClassAnalyzerUtility {

	private ClassAnalyzerUtility() {
		throw new RuntimeException();
	}

	static final boolean useAnnotatedType;
	private static final Map<Class<?>, LambdaInfo.MethodInfo> lambdaSlotHandles;
	static {
		QtJambi_LibraryUtilities.initialize();
		boolean _useAnnotatedType = false;
		try {
			java.lang.reflect.AnnotatedType.class.hashCode();
			_useAnnotatedType = true;
		}catch(Throwable t) {}
		useAnnotatedType = _useAnnotatedType;
		lambdaSlotHandles = Collections.synchronizedMap(new HashMap<>());
	}
	private static final Map<Class<?>, Boolean> isClassGenerated = new HashMap<>();
	private static final Map<Class<?>, Function<Object,Object>> lambdaWriteReplaceHandles = Collections.synchronizedMap(new HashMap<>());
	private static final Map<Class<?>, Function<QtObjectInterface,io.qt.MemberAccess<?>>> memberAccessFactories = Collections.synchronizedMap(new HashMap<>());
	private static interface Check {
		void check() throws Exception;
	}
	private static final Map<Map.Entry<Class<? extends QtObjectInterface>, Class<?>>, Check> checkedClasses = Collections.synchronizedMap(new HashMap<>());

	private final static class Throwing implements Check {
		public Throwing(Exception exn) {
			super();
			this.exn = exn;
		}

		public void check() throws Exception {
			StackTraceElement[] st = Thread.currentThread().getStackTrace();
			st = Arrays.copyOfRange(st, 2, st.length - 2);
			exn.setStackTrace(st);
			throw exn;
		}

		private final Exception exn;
	}

	private static final java.util.Set<Class<?>> unresolvableClasses = Collections.synchronizedSet(new java.util.HashSet<>());

	private static void reportUnresolvable(Class<?> cls, Throwable t) {
		if(unresolvableClasses.add(cls)) {
			java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.FINE,
					"Methods of "+cls.getName()+" are not accessible by reflection: "+t, t);
		}
	}

	/**
	 * Class.getDeclaredMethods() resolves the parameter and return types of all methods.
	 * A generated class may use types of a module required static (module-info) which is not
	 * resolved at runtime. Then its methods are not accessible by reflection and the result is empty.
	 */
	static Method[] getDeclaredMethods(Class<?> cls) {
		try {
			return cls.getDeclaredMethods();
		}catch(LinkageError | TypeNotPresentException e) {
			reportUnresolvable(cls, e);
			return new Method[0];
		}
	}

	/**
	 * Class.getMethods() without failing on unresolvable types:
	 * then the public methods of all resolvable classes and interfaces of the hierarchy.
	 */
	static Method[] getMethods(Class<?> cls) {
		try {
			return cls.getMethods();
		}catch(LinkageError | TypeNotPresentException e) {
			reportUnresolvable(cls, e);
			Map<List<Object>,Method> methods = new java.util.LinkedHashMap<>();
			List<Class<?>> pending = new ArrayList<>();
			java.util.Set<Class<?>> visited = new java.util.HashSet<>();
			pending.add(cls);
			while(!pending.isEmpty()) {
				Class<?> c = pending.remove(0);
				if(c==null || !visited.add(c))
					continue;
				for(Method method : getDeclaredMethods(c)) {
					if(Modifier.isPublic(method.getModifiers())) {
						List<Object> key = new ArrayList<>();
						key.add(method.getName());
						key.addAll(Arrays.asList(method.getParameterTypes()));
						// the most derived declaration wins
						methods.putIfAbsent(key, method);
					}
				}
				pending.add(c.getSuperclass());
				pending.addAll(Arrays.asList(c.getInterfaces()));
			}
			return methods.values().toArray(new Method[methods.size()]);
		}
	}

	private static Class<?> findDefaultImplementation(Class<? extends QtObjectInterface> interfaceClass) {
		for (Class<?> cls : interfaceClass.getClasses()) {
			if (interfaceClass.isAssignableFrom(cls) && "Impl".equals(cls.getSimpleName())) {
				return cls;
			}
		}
		return null;
	}
	
	private static Method findAccessibleMethod(Method virtualProtectedMethod, Class<?> implementationClass) {
		if (implementationClass == null || isGeneratedClass(implementationClass))
			return null;
		Method method = findDeclaredMethod(implementationClass, false, virtualProtectedMethod.getName(), null, virtualProtectedMethod.getParameterTypes());
		if (method == null) {
			return findAccessibleMethod(virtualProtectedMethod, implementationClass.getSuperclass());
		} else {
			if (virtualProtectedMethod.getReturnType() != method.getReturnType()) {
				return null;
			}
			int mod = method.getModifiers();
			return (Modifier.isPublic(mod) || Modifier.isProtected(mod)) && !Modifier.isStatic(mod) ? method : null;
		}
	}

	@NativeAccess
	private static void checkImplementation(Class<? extends QtObjectInterface> originalType, Class<?> subType) throws Exception {
		Map.Entry<Class<? extends QtObjectInterface>, Class<?>> _pair = new AbstractMap.SimpleEntry<>(originalType, subType);
		checkedClasses.computeIfAbsent(_pair, pair -> {
			Class<?> cls = pair.getKey();
			if(cls.isInterface()) {
				cls = findDefaultImplementation(pair.getKey());
				if (cls == null) {
					if(pair.getKey()!=pair.getValue())
						return new Throwing(new ClassNotFoundException("Implementation of " + pair.getKey().getName()));
				}
			}
			List<Method> virtualProtectedMethods = new ArrayList<>();
			List<Method> finalMethods = new ArrayList<>();
			if(pair.getKey().isInterface()) {
				while (cls != null) {
					for (Method method : getDeclaredMethods(cls)) {
						int mod = method.getModifiers();
						if (!Modifier.isStatic(mod)) {
							boolean isFinal = method.isAnnotationPresent(QtDeclaredFinal.class) || Modifier.isFinal(mod);
							if (!isFinal && Modifier.isProtected(mod) && Modifier.isAbstract(mod) && !virtualProtectedMethods.contains(method)) {
								virtualProtectedMethods.add(method);
							} else if (isFinal && !Modifier.isPrivate(mod) && !finalMethods.contains(method)) {
								finalMethods.add(method);
							}
						}
					}
					if (cls == QtObject.class)
						break;
					cls = cls.getSuperclass();
				}
			}else if(pair.getKey()!=pair.getValue() && !isGeneratedClass(pair.getValue())){
				while (cls != null) {
					for (Method method : getDeclaredMethods(cls)) {
						int mod = method.getModifiers();
						if (!Modifier.isStatic(mod)) {
							boolean isFinal = method.isAnnotationPresent(QtDeclaredFinal.class);
							if (isFinal && !finalMethods.contains(method)) {
								finalMethods.add(method);
							}
						}
					}
					cls = cls.getSuperclass();
					if (cls == QtObject.class)
						break;
				}
			}
			if(!virtualProtectedMethods.isEmpty() || !finalMethods.isEmpty()) {
				List<Method> missingMethods = new ArrayList<>();
				List<Method> nonFinalMethods = new ArrayList<>();
				List<Method> nonOverridableMethods = new ArrayList<>();
				for (Method method : virtualProtectedMethods) {
					if (findAccessibleMethod(method, pair.getValue()) == null) {
						missingMethods.add(method);
					}
				}
				for (Method method : finalMethods) {
					Method implMethod = findAccessibleMethod(method, pair.getValue());
					if (Modifier.isProtected(method.getModifiers())) {
						if (implMethod != null && implMethod.getDeclaringClass() != pair.getKey()
								&& implMethod.getDeclaringClass() != QtObjectInterface.class
								&& !Modifier.isFinal(implMethod.getModifiers())
								&& !nonFinalMethods.contains(implMethod)) {
							nonFinalMethods.add(implMethod);
						}
					} else if (implMethod != null) {
						// a java.lang.reflect.Proxy (e.g. of QFunctionPointer.cast) implements every interface method;
						// its handler passes the final ones (dispose(), isDisposed()) on to the interface's default methods
						if (!Proxy.isProxyClass(pair.getValue())
								&& implMethod.getDeclaringClass() != pair.getKey()
								&& implMethod.getDeclaringClass() != QtObject.class
								&& !isGeneratedClass(implMethod.getDeclaringClass())
								&& !implMethod.isAnnotationPresent(QtFinalOverride.class)
								&& !nonOverridableMethods.contains(implMethod)) {
							nonOverridableMethods.add(implMethod);
						}
					}
				}
				if (missingMethods.size() == 1) {
					Method method = missingMethods.get(0);
					StringBuilder builder = new StringBuilder();
					if (Modifier.isPublic(method.getModifiers())) {
						builder.append("public ");
					} else if (Modifier.isProtected(method.getModifiers())) {
						builder.append("protected ");
					}
					builder.append(method.getReturnType().getName().replace('$', '.'));
					builder.append(' ');
					builder.append(method.getName());
					builder.append('(');
					try {
						Parameter[] ptypes = method.getParameters();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getType().getName().replace('$', '.'));
							builder.append(' ');
							builder.append(ptypes[i].getName());
						}
					}catch(java.lang.reflect.MalformedParametersException e) {
						Class<?>[] ptypes = method.getParameterTypes();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getName().replace('$', '.'));
							builder.append(' ');
							builder.append("arg__"+(i+1));
						}
					}
					builder.append(')');
					return new Throwing(new QMissingVirtualOverridingException(String.format(
							"Incomplete %1$s subtype: Class %2$s needs to implement virtual method: %3$s",
							pair.getKey().getSimpleName(), pair.getValue().getName(), builder)));
				} else if (missingMethods.size() > 1) {
					StringBuilder builder = new StringBuilder();
					for (Method method : missingMethods) {
						if (builder.length() != 0) {
							builder.append(',');
							builder.append(' ');
						}
						if (Modifier.isPublic(method.getModifiers())) {
							builder.append("public ");
						} else if (Modifier.isProtected(method.getModifiers())) {
							builder.append("protected ");
						}
						builder.append(method.getReturnType().getName().replace('$', '.'));
						builder.append(' ');
						builder.append(method.getName());
						builder.append('(');
						try {
							Parameter[] ptypes = method.getParameters();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getType().getName().replace('$', '.'));
								builder.append(' ');
								builder.append(ptypes[i].getName());
							}
						}catch(java.lang.reflect.MalformedParametersException e) {
							Class<?>[] ptypes = method.getParameterTypes();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getName().replace('$', '.'));
								builder.append(' ');
								builder.append("arg__"+(i+1));
							}
						}
						builder.append(')');
					}
					return new Throwing(new QMissingVirtualOverridingException(String.format(
							"Incomplete %1$s subtype: Class %2$s needs to implement following virtual methods: %3$s",
							pair.getKey().getSimpleName(), pair.getValue().getName(), builder)));
				}
	
				if (nonFinalMethods.size() == 1) {
					Method method = nonFinalMethods.get(0);
					StringBuilder builder = new StringBuilder();
					if (Modifier.isPublic(method.getModifiers())) {
						builder.append("public ");
					} else if (Modifier.isProtected(method.getModifiers())) {
						builder.append("protected ");
					}
					builder.append("final ");
					builder.append(method.getReturnType().getName().replace('$', '.'));
					builder.append(' ');
					builder.append(method.getName());
					builder.append('(');
					try {
						Parameter[] ptypes = method.getParameters();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getType().getName().replace('$', '.'));
							builder.append(' ');
							builder.append(ptypes[i].getName());
						}
					}catch(java.lang.reflect.MalformedParametersException e) {
						Class<?>[] ptypes = method.getParameterTypes();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getName().replace('$', '.'));
							builder.append(' ');
							builder.append("arg__"+(i+1));
						}
					}
					builder.append(')');
					return new Throwing(new QNonVirtualOverridingException(String.format(
							"Malformed %1$s subtype: Following method has to be declared final in class %2$s: %3$s",
							pair.getKey().getSimpleName(), pair.getValue().getName(), builder), true));
				} else if (nonFinalMethods.size() > 1) {
					StringBuilder builder = new StringBuilder();
					for (Method method : nonFinalMethods) {
						if (builder.length() != 0) {
							builder.append(',');
							builder.append(' ');
						}
						if (Modifier.isPublic(method.getModifiers())) {
							builder.append("public ");
						} else if (Modifier.isProtected(method.getModifiers())) {
							builder.append("protected ");
						}
						builder.append("final ");
						builder.append(method.getReturnType().getName().replace('$', '.'));
						builder.append(' ');
						builder.append(method.getName());
						builder.append('(');
						try {
							Parameter[] ptypes = method.getParameters();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getType().getName().replace('$', '.'));
								builder.append(' ');
								builder.append(ptypes[i].getName());
							}
						}catch(java.lang.reflect.MalformedParametersException e) {
							Class<?>[] ptypes = method.getParameterTypes();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getName().replace('$', '.'));
								builder.append(' ');
								builder.append("arg__"+(i+1));
							}
						}
						builder.append(')');
					}
					return new Throwing(new QNonVirtualOverridingException(String.format(
							"Malformed %1$s subtype: Following methods have to be declared final in class %2$s: %3$s",
							pair.getKey().getSimpleName(), pair.getValue().getName(), builder), true));
				}
	
				if (nonOverridableMethods.size() == 1) {
					Method method = nonOverridableMethods.get(0);
					StringBuilder builder = new StringBuilder();
					if (Modifier.isPublic(method.getModifiers())) {
						builder.append("public ");
					} else if (Modifier.isProtected(method.getModifiers())) {
						builder.append("protected ");
					}
					builder.append("final ");
					builder.append(method.getReturnType().getName().replace('$', '.'));
					builder.append(' ');
					builder.append(method.getName());
					builder.append('(');
					try {
						Parameter[] ptypes = method.getParameters();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getType().getName().replace('$', '.'));
							builder.append(' ');
							builder.append(ptypes[i].getName());
						}
					}catch(java.lang.reflect.MalformedParametersException e) {
						Class<?>[] ptypes = method.getParameterTypes();
						for (int i = 0; i < ptypes.length; i++) {
							if (i > 0)
								builder.append(',');
							builder.append(ptypes[i].getName().replace('$', '.'));
							builder.append(' ');
							builder.append("arg__"+(i+1));
						}
					}
					builder.append(')');
					return new Throwing(new QNonVirtualOverridingException(
							String.format("Malformed %1$s subtype: Class %2$s overrides following final method: %3$s",
									pair.getKey().getSimpleName(), pair.getValue().getName(), builder),
							true));
				} else if (nonOverridableMethods.size() > 1) {
					StringBuilder builder = new StringBuilder();
					for (Method method : nonOverridableMethods) {
						if (builder.length() != 0) {
							builder.append(',');
							builder.append(' ');
						}
						if (Modifier.isPublic(method.getModifiers())) {
							builder.append("public ");
						} else if (Modifier.isProtected(method.getModifiers())) {
							builder.append("protected ");
						}
						builder.append("final ");
						builder.append(method.getReturnType().getName().replace('$', '.'));
						builder.append(' ');
						builder.append(method.getName());
						builder.append('(');
						try {
							Parameter[] ptypes = method.getParameters();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getType().getName().replace('$', '.'));
								builder.append(' ');
								builder.append(ptypes[i].getName());
							}
						}catch(java.lang.reflect.MalformedParametersException e) {
							Class<?>[] ptypes = method.getParameterTypes();
							for (int i = 0; i < ptypes.length; i++) {
								if (i > 0)
									builder.append(',');
								builder.append(ptypes[i].getName().replace('$', '.'));
								builder.append(' ');
								builder.append("arg__"+(i+1));
							}
						}
						builder.append(')');
					}
					return new Throwing(new QNonVirtualOverridingException(
							String.format("Malformed %1$s subtype: Class %2$s overrides following final methods: %3$s",
									pair.getKey().getSimpleName(), pair.getValue().getName(), builder),
							true));
				}
			}
			return () -> {};
		}).check();
	}
	
	private static Function<QtObjectInterface,io.qt.MemberAccess<?>> findMemberAccessFactory(Class<? extends QtObjectInterface> _iface){
		return memberAccessFactories.computeIfAbsent(_iface, iface -> {
			for (Class<?> innerClass : iface.getClasses()) {
				if (io.qt.MemberAccess.class.isAssignableFrom(innerClass)) {
					try {
						@SuppressWarnings("unchecked")
						Class<io.qt.MemberAccess<?>> maClass = (Class<io.qt.MemberAccess<?>>)innerClass;
						return ReflectionUtility.methodInvocationHandler.getFactory1(maClass.getDeclaredConstructor(iface));
					} catch (Exception e) {
						e.printStackTrace();
					}
				}
			}
			return null;
		});
	}
	
	@SuppressWarnings("unchecked")
	@NativeAccess
	private static Map<Class<? extends QtObjectInterface>, Function<QtObjectInterface,io.qt.MemberAccess<?>>> getImplementedInterfaceInfo(Class<?> cls) {
		if (cls == null) {
			return null;
		} else {
			QtUtilities.initializePackage(cls);
			if (isGeneratedClass(cls) || cls.isInterface())
				return null;
			Map<Class<? extends QtObjectInterface>, Function<QtObjectInterface,io.qt.MemberAccess<?>>> result = new HashMap<>();
			Class<?> generatedSuperClass = findGeneratedSuperclass(cls);
			for (Class<?> _interface : cls.getInterfaces()) {
				QtUtilities.initializePackage(_interface);
				if (isGeneratedClass(_interface) && QtObjectInterface.class.isAssignableFrom(_interface)) {
					Class<? extends QtObjectInterface> __interface = (Class<? extends QtObjectInterface>) _interface;
					Class<?> defaultImplementationClass = findDefaultImplementation(__interface);
					if (defaultImplementationClass != null && defaultImplementationClass.isAssignableFrom(cls)) {
						continue;
					}
					if (generatedSuperClass != null && __interface.isAssignableFrom(generatedSuperClass)) {
						continue;
					}
					if (!result.containsKey(__interface)) {
						result.put(__interface, findMemberAccessFactory(__interface));
						QtUtilities.initializePackage(__interface);
					}
				}
			}
			Map<Class<? extends QtObjectInterface>, Function<QtObjectInterface,io.qt.MemberAccess<?>>> superInterfaces = getImplementedInterfaceInfo(cls.getSuperclass());
			if (superInterfaces != null) {
				for (Map.Entry<Class<? extends QtObjectInterface>, Function<QtObjectInterface,io.qt.MemberAccess<?>>> entry : superInterfaces.entrySet()) {
					if (!result.containsKey(entry.getKey())) {
						result.put(entry.getKey(), entry.getValue());
					}
				}
			}
			if (result.isEmpty() && !Proxy.isProxyClass(cls)) {
				result = null;
			} else {
				result = Collections.unmodifiableMap(result);
			}
			return result;
		}
	}

	@NativeAccess
	private static boolean isImplementedInJava(boolean isAbstract, Method method, Class<?> expectedClass) {
		Class<?> declaringClass = method.getDeclaringClass();
		if (expectedClass.isInterface() && !declaringClass.isInterface()
				&& !expectedClass.isAssignableFrom(declaringClass)) {
			return true;
		}
		if (!expectedClass.isInterface() && declaringClass.isInterface() && isAbstract && method.isDefault()
				&& !declaringClass.isAssignableFrom(expectedClass)) {
			return true;
		}
		return !isGeneratedClass(declaringClass);
	}
	
	@NativeAccess
	private static Constructor<?> findInternalPrivateConstructor(Class<?> cls){
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==1
					&& cnstr.getParameterTypes()[0]==MetaObjectUtility.Classes.QPrivateConstructor()) {
				return cnstr;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Constructor<?> findInternalConstructInPlaceConstructor(Class<?> cls){
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==1
					&& cnstr.getParameterTypes()[0]==MetaObjectUtility.Classes.QtConstructInPlace()) {
				return cnstr;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Constructor<?> findInternalDeclarativeConstructor(Class<?> cls){
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==1
					&& cnstr.getParameterTypes()[0]==MetaObjectUtility.Classes.QDeclarativeConstructor()) {
				return cnstr;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Constructor<?> findDeclaredConstructor(Class<?> cls, Class<?>... args){
		switch(args.length) {
		case 0:
			return findDeclaredConstructor(cls);
		case 1:
			return findDeclaredConstructor(cls, args[0]);
		default:
			for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
				if(cnstr.getParameterCount()==args.length
						&& Arrays.equals(cnstr.getParameterTypes(), args)) {
					return cnstr;
				}
			}
			return null;
		}
	}
	
	@NativeAccess
	private static Constructor<?> findDeclaredConstructor(Class<?> cls){
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==0) {
				return cnstr;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Constructor<?> findDeclaredConstructor(Class<?> cls, Class<?> arg){
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==1 && 
					Objects.equals(cnstr.getParameterTypes()[0], arg)) {
				return cnstr;
			}
		}
		return null;
	}
	
	@NativeAccess
	static Method findDeclaredMethod(Class<?> cls, boolean isStatic, String name, Class<?> type, Class<?>... args){
		switch(args.length) {
		case 0:
			return findDeclaredMethod(cls, isStatic, name, type);
		case 1:
			return findDeclaredMethod(cls, isStatic, name, type, args[0]);
		default:
			for(Method mtd : getDeclaredMethods(cls)) {
				if(mtd.getParameterCount()==args.length
						&& Modifier.isStatic(mtd.getModifiers())==isStatic 
						&& (type==null || Objects.equals(mtd.getReturnType(), type))
						&& Arrays.equals(mtd.getParameterTypes(), args)
						&& mtd.getName().equals(name)) {
					return mtd;
				}
			}
			return null;
		}
	}
	
	@NativeAccess
	private static Method findDeclaredMethod(Class<?> cls, boolean isStatic, String name, Class<?> type){
		for(Method mtd : getDeclaredMethods(cls)) {
			if(mtd.getParameterCount()==0
					&& Modifier.isStatic(mtd.getModifiers())==isStatic
					&& (type==null || Objects.equals(mtd.getReturnType(), type))
					&& mtd.getName().equals(name)) {
				return mtd;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Method findDeclaredMethod(Class<?> cls, boolean isStatic, String name, Class<?> type, Class<?> arg){
		for(Method mtd : getDeclaredMethods(cls)) {
			if(mtd.getParameterCount()==1
					&& Modifier.isStatic(mtd.getModifiers())==isStatic
					&& (type==null || Objects.equals(mtd.getReturnType(), type))
					&& Objects.equals(mtd.getParameterTypes()[0], arg)
					&& mtd.getName().equals(name)) {
				return mtd;
			}
		}
		return null;
	}
	
	@NativeAccess
	private static Field findDeclaredField(Class<?> cls, boolean isStatic, String name, Class<?> type){
		for(Field f : cls.getDeclaredFields()) {
			if(f.getName().equals(name) 
					&& Modifier.isStatic(f.getModifiers())==isStatic
					&& (type==null || Objects.equals(f.getType(), type))) {
				return f;
			}
		}
		return null;
	}
	
	@NativeAccess
	static Object[] analyzeValueType(Class<?> cls) {
		Object[] result = new Object[4];
		for(Constructor<?> cnstr : cls.getDeclaredConstructors()) {
			if(cnstr.getParameterCount()==0) {
				result[0] = cnstr;
			}
		}
		if(result[0]!=null) {
			for(Method mtd : getDeclaredMethods(cls)) {
				if(!Modifier.isStatic(mtd.getModifiers())) {
					boolean writeTo = false;
					switch(mtd.getName()) {
					case "clone":
						if(mtd.getParameterCount()==0) {
							if(Objects.equals(mtd.getReturnType(), cls)) {
								result[1] = mtd;
							}
						}
						break;
					case "writeTo":
						writeTo = true;
					case "readFrom":
						if(Objects.equals(mtd.getReturnType(), void.class)) {
							if(mtd.getParameterCount()==1 && mtd.getParameterTypes()[0]==QDataStream.class) {
								result[writeTo ? 2 : 3] = mtd;
							}
						}
						break;
					default:
						break;
					}
					if(result[1]!=null && result[2]!=null && result[3]!=null) {
						break;
					}
				}
			}
			if((result[2]==null || result[3]==null) && cls.getSuperclass()!=null) {
				for(Method mtd : getMethods(cls.getSuperclass())) {
					if(!Modifier.isStatic(mtd.getModifiers())) {
						boolean writeTo = false;
						switch(mtd.getName()) {
						case "writeTo":
							writeTo = true;
						case "readFrom":
							if(Objects.equals(mtd.getReturnType(), void.class)) {
								if(mtd.getParameterCount()==1 && mtd.getParameterTypes()[0]==QDataStream.class) {
									result[writeTo ? 2 : 3] = mtd;
								}
							}
							break;
						default:
							break;
						}
						if(result[2]!=null && result[3]!=null) {
							break;
						}
					}
				}
			}
		}
		return result;
	}

	/**
	 * Returns the closest superclass of <code>obj's</code> class which is a
	 * generated class, or null if no such class is found.
	 */
	@NativeAccess
	static Class<?> findGeneratedSuperclass(Class<?> clazz) {
		while (clazz != null && !isGeneratedClass(clazz)) {
			clazz = clazz.getSuperclass();
		}
		return clazz;
	}

	@NativeAccess
	static boolean isGeneratedClass(Class<?> clazz) {
		if(clazz.isSynthetic() || clazz.isArray() || clazz.isAnonymousClass() || clazz.isPrimitive())
			return false;
		synchronized (isClassGenerated) {
			Boolean b = isClassGenerated.get(clazz);
			if (b != null) {
				return b;
			}
		}
		QtUtilities.initializePackage(clazz);
		boolean value = false;
		if (QtObjectInterface.class.isAssignableFrom(clazz)) {
			Class<?> originalClass = clazz;
			if(clazz.getEnclosingClass() != null) {
				switch(clazz.getSimpleName()) {
				case "ConcreteWrapper":
					clazz = clazz.getEnclosingClass();
					if (clazz.getEnclosingClass() != null && clazz.getSimpleName().equals("Impl")) {
						clazz = clazz.getEnclosingClass();
					}
					break;
				case "Impl":
					clazz = clazz.getEnclosingClass();
					break;
				}
			}
			if (isGeneratedClass(clazz.getName())) {
				value = true;
			} else if (originalClass != clazz) {
				value = isGeneratedClass(originalClass.getName());
			}
		}
		synchronized (isClassGenerated) {
			isClassGenerated.put(clazz, value);
		}
		return value;
	}

	private static native boolean isGeneratedClass(String className);
	
	static Class<?> toClass(Type type){
		if (type instanceof Class) {
			return (Class<?>) type;
		} else if (type instanceof GenericArrayType) {
			GenericArrayType gtype = (GenericArrayType) type;
			Class<?> classType = toClass(gtype.getGenericComponentType());
			return Array.newInstance(classType, 0).getClass();
		} else if (type instanceof WildcardType) {
			WildcardType wt = (WildcardType) type;
			Type[] lbounds = wt.getLowerBounds();
			Type[] ubounds = wt.getUpperBounds();
			if(lbounds==null || lbounds.length==0)
				if(ubounds==null || ubounds.length==0)
					return Object.class;
				else
					return toClass(ubounds[0]);
			else
				return toClass(lbounds[0]);
		} else if (type instanceof ParameterizedType) {
			ParameterizedType ptype = (ParameterizedType) type;
			return toClass(ptype.getRawType());
		} else if (type instanceof TypeVariable<?>) {
			TypeVariable<?> tv = (TypeVariable<?>)type;
			Type[] bounds = tv.getBounds();
			if(bounds==null || bounds.length==0)
				return Object.class;
			else
				return toClass(bounds[0]);
		} else {
			throw new RuntimeException("Unable to find raw type for " + type.getTypeName()+"; type: "+AccessUtility.instance.getClass(type));
		}
	}
	
	static final class LambdaTools{
		
		static {
			QtJambi_LibraryUtilities.initialize();
		}
		
		static int getCapturedArgCount(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getCapturedArgCount();
		}
		
		static Object getCapturedArg(InternalAccess.LambdaDescriptor serializedLambda, int i) {
			return serializedLambda.getCapturedArg(i);
		}
		
		static String getCapturingClass(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getCapturingClass();
		}
		
		static String getFunctionalInterfaceClass(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getFunctionalInterfaceClass();
		}
		
		static String getFunctionalInterfaceMethodSignature(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getFunctionalInterfaceMethodSignature();
		}
		
		static String getFunctionalInterfaceMethodName(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getFunctionalInterfaceMethodName();
		}
		
		static String getImplClass(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getImplClass();
		}
		
		static String getImplMethodName(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getImplMethodName();
		}
		
		static int getImplMethodKind(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getImplMethodKind();
		}
		
		static String getImplMethodSignature(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getImplMethodSignature();
		}
		
		static String getInstantiatedMethodType(InternalAccess.LambdaDescriptor serializedLambda) {
			return serializedLambda.getInstantiatedMethodType();
		}

		static int hashcode(InternalAccess.LambdaDescriptor serializedLambda) {
			if(serializedLambda==null)
				return 0;
			final int prime = 31;
			int result = 1;
			result = prime * result + ((serializedLambda.getCapturingClass() == null) ? 0 : serializedLambda.getCapturingClass().hashCode());
			result = prime * result + ((serializedLambda.getFunctionalInterfaceClass() == null) ? 0 : serializedLambda.getFunctionalInterfaceClass().hashCode());
			result = prime * result + ((serializedLambda.getFunctionalInterfaceMethodName() == null) ? 0 : serializedLambda.getFunctionalInterfaceMethodName().hashCode());
			result = prime * result + ((serializedLambda.getFunctionalInterfaceMethodSignature() == null) ? 0 : serializedLambda.getFunctionalInterfaceMethodSignature().hashCode());
			result = prime * result + ((serializedLambda.getImplClass() == null) ? 0 : serializedLambda.getImplClass().hashCode());
			result = prime * result + serializedLambda.getImplMethodKind();
			result = prime * result + ((serializedLambda.getImplMethodName() == null) ? 0 : serializedLambda.getImplMethodName().hashCode());
			result = prime * result + ((serializedLambda.getImplMethodSignature() == null) ? 0 : serializedLambda.getImplMethodSignature().hashCode());
			result = prime * result + ((serializedLambda.getInstantiatedMethodType() == null) ? 0 : serializedLambda.getInstantiatedMethodType().hashCode());
			result = prime * result + serializedLambda.getCapturedArgCount();
			for(int i=0, l=serializedLambda.getCapturedArgCount(); i<l; i++) {
				result = prime * result + ((serializedLambda.getCapturedArg(i) == null) ? 0 : serializedLambda.getCapturedArg(i).hashCode());
			}
			return result;
		}
	}
	
	static LambdaInfo lambdaInfo(Serializable slotObject) {
		return lambdaInfo(slotObject, (Object)null);
	}

	static LambdaInfo lambdaInfo(Serializable slotObject, Object owner) {
		if(owner instanceof QObject)
			return lambdaInfo(slotObject, (QObject)owner);
		//String className = slotObject.getClass().getName();
		Class<?> slotClass = AccessUtility.instance.getClass(slotObject);
		if (slotClass.isSynthetic()
				//&& className.contains("Lambda$") && className.contains("/")
				) {
			LambdaInfo.MethodInfo methodInfo = ClassAnalyzerUtility.lambdaSlotHandles(slotClass);
			InternalAccess.LambdaDescriptor serializedLambda = null;
			if(methodInfo==null) {
				serializedLambda = serializeLambdaExpression(slotObject);
				if(serializedLambda != null)
					methodInfo = ClassAnalyzerUtility.lambdaSlotHandles(slotClass, serializedLambda);
			}else if(methodInfo.hasCapturedArgs){
				serializedLambda = serializeLambdaExpression(slotObject);
			}
			QObject qobject = null;
			List<Object> lambdaArgsList = Collections.emptyList();
			if (methodInfo!=null && methodInfo.methodHandle != null) {
				int lambdaArgCount = methodInfo.hasCapturedArgs && serializedLambda!=null ? LambdaTools.getCapturedArgCount(serializedLambda) : 0;
				Object capturedArg0 = lambdaArgCount > 0 ? LambdaTools.getCapturedArg(serializedLambda, 0) : null;
				if(methodInfo.reflectiveConstructor!=null) {
					if(lambdaArgCount == 0
							|| (
									lambdaArgCount > 0
									&& (
											(methodInfo.implClass.getEnclosingClass()!=null && methodInfo.implClass.getEnclosingClass().isInstance(capturedArg0))
										 || (methodInfo.implClass.getDeclaringClass()!=null && methodInfo.implClass.getDeclaringClass().isInstance(capturedArg0))
									)
							)) {
						for (int i = 0; i < lambdaArgCount; i++) {
							if(lambdaArgsList.isEmpty())
								lambdaArgsList = new ArrayList<>();
							lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
						}
						return new LambdaInfo(methodInfo, owner, qobject, 
								lambdaArgsList.isEmpty() 
								? Collections.emptyList()
								: Collections.unmodifiableList(lambdaArgsList));
					}
				} else if (methodInfo.reflectiveMethod != null) {
					if(owner!=null) {
						for (int i = 0; i < lambdaArgCount; i++) {
							if(lambdaArgsList.isEmpty())
								lambdaArgsList = new ArrayList<>();
							lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
						}
						return new LambdaInfo(methodInfo, owner, qobject, 
														lambdaArgsList.isEmpty() 
														? Collections.emptyList()
														: Collections.unmodifiableList(lambdaArgsList));
					}else if (methodInfo.isStaticMethod) {
						for (int i = 0; i < lambdaArgCount; i++) {
							if (i==methodInfo.qobjectIndex) {
								qobject = (QObject) LambdaTools.getCapturedArg(serializedLambda, i);
							} else {
								if(lambdaArgsList.isEmpty())
									lambdaArgsList = new ArrayList<>();
								lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
							}
						}
						return new LambdaInfo(methodInfo, owner, qobject, 
														lambdaArgsList.isEmpty() 
														? Collections.emptyList()
														: Collections.unmodifiableList(lambdaArgsList));
					} else {
						if (methodInfo.qobjectIndex>=0 && methodInfo.qobjectIndex<lambdaArgCount)
							qobject = (QObject) LambdaTools.getCapturedArg(serializedLambda, methodInfo.qobjectIndex);
						if (methodInfo.ownerIndex>=0 && methodInfo.ownerIndex<lambdaArgCount)
							owner = LambdaTools.getCapturedArg(serializedLambda, methodInfo.ownerIndex);
						for (int i = 0; i < lambdaArgCount; i++) {
							if(i==methodInfo.ownerIndex) {
								owner = LambdaTools.getCapturedArg(serializedLambda, i);
								if(i==methodInfo.qobjectIndex)
									qobject = (QObject)owner;
							}else if(i==methodInfo.qobjectIndex) {
								qobject = (QObject)LambdaTools.getCapturedArg(serializedLambda, i);
							}else {
								if(lambdaArgsList.isEmpty())
									lambdaArgsList = new ArrayList<>();
								lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
							}
						}
						return new LambdaInfo(methodInfo, owner, qobject, 
								lambdaArgsList.isEmpty() 
								? Collections.emptyList()
								: Collections.unmodifiableList(lambdaArgsList));
					}
				}
			}
		}
		return null;
	}
	
	static LambdaInfo lambdaInfo(Serializable slotObject, @StrictNonNull QObject qobject) {
		//String className = slotObject.getClass().getName();
		Class<?> slotClass = AccessUtility.instance.getClass(slotObject);
		if (slotClass.isSynthetic()
				//&& className.contains("Lambda$") && className.contains("/")
				) {
			LambdaInfo.MethodInfo methodInfo = ClassAnalyzerUtility.lambdaSlotHandles(slotClass);
			InternalAccess.LambdaDescriptor serializedLambda = null;
			if(methodInfo==null) {
				serializedLambda = serializeLambdaExpression(slotObject);
				if(serializedLambda != null)
					methodInfo = ClassAnalyzerUtility.lambdaSlotHandles(slotClass, serializedLambda);
			}else if(methodInfo.hasCapturedArgs){
				serializedLambda = serializeLambdaExpression(slotObject);
			}
			List<Object> lambdaArgsList = Collections.emptyList();
			if (methodInfo!=null && methodInfo.methodHandle != null) {
				int lambdaArgCount = methodInfo.hasCapturedArgs && serializedLambda!=null ? LambdaTools.getCapturedArgCount(serializedLambda) : 0;
				Object capturedArg0 = lambdaArgCount > 0 ? LambdaTools.getCapturedArg(serializedLambda, 0) : null;
				if(methodInfo.reflectiveConstructor!=null) {
					if(lambdaArgCount == 0
							|| (
									lambdaArgCount > 0
									&& (
											(methodInfo.implClass.getEnclosingClass()!=null && methodInfo.implClass.getEnclosingClass().isInstance(capturedArg0))
										 || (methodInfo.implClass.getDeclaringClass()!=null && methodInfo.implClass.getDeclaringClass().isInstance(capturedArg0))
									)
							)) {
						for (int i = 0; i < lambdaArgCount; i++) {
							if(lambdaArgsList.isEmpty())
								lambdaArgsList = new ArrayList<>();
							lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
						}
						return new LambdaInfo(methodInfo, null, null, 
								lambdaArgsList.isEmpty() 
								? Collections.emptyList()
								: Collections.unmodifiableList(lambdaArgsList));
					}
				} else if (methodInfo.reflectiveMethod != null) {
					for (int i = 0; i < lambdaArgCount; i++) {
						if(lambdaArgsList.isEmpty())
							lambdaArgsList = new ArrayList<>();
						lambdaArgsList.add(LambdaTools.getCapturedArg(serializedLambda, i));
					}
					return new LambdaInfo(methodInfo, qobject, qobject, 
													lambdaArgsList.isEmpty() 
													? Collections.emptyList()
													: Collections.unmodifiableList(lambdaArgsList));
				}
			}
		}
		return null;
	}

	static InternalAccess.LambdaDescriptor serializeLambdaExpression(Serializable slotObject) {
		Class<?> slotClass = AccessUtility.instance.getClass(slotObject);
		if (slotClass.isSynthetic()) {
			Function<Object,Object> writeReplaceHandle = lambdaWriteReplaceHandles.computeIfAbsent(slotClass, cls -> {
				Method writeReplace = null;
				try {
					writeReplace = findDeclaredMethod(cls, false, "writeReplace", null);
				} catch (Throwable e) {}
				if(writeReplace == null) try {
					writeReplace = cls.getMethod("writeReplace");
				} catch (Throwable e) {}
				return ReflectionUtility.functionFromMethod(writeReplace);
			});
			if (writeReplaceHandle != null) {
				try {
					Object serializedResult = writeReplaceHandle.apply(slotObject);
					InternalAccess.LambdaDescriptor descriptor = SerializedLambdaDescriptor.of(serializedResult);
					if (descriptor != null) {
						return descriptor;
					}
				} catch (Throwable e) {
					java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.WARNING,
							"Exception caught while analyzing lambda expression", e);
				}
			}else if(DexLambdaAnalyzer.isAvailable()) {
				// Android: d8 desugars lambdas into classes without writeReplace
				try {
					return DexLambdaAnalyzer.describe(slotClass, slotObject);
				} catch (Throwable e) {
					java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.WARNING,
							"Exception caught while analyzing lambda expression", e);
				}
			}
		}
		return null;
	}

	/**
	 * The only class referring to java.lang.invoke.SerializedLambda, which Android does not have:
	 * it is loaded only when a lambda class provides writeReplace.
	 */
	private static final class SerializedLambdaDescriptor implements InternalAccess.LambdaDescriptor {
		private final java.lang.invoke.SerializedLambda lambda;

		private SerializedLambdaDescriptor(java.lang.invoke.SerializedLambda lambda) {
			this.lambda = lambda;
		}

		static InternalAccess.LambdaDescriptor of(Object serializedResult) {
			if (serializedResult instanceof java.lang.invoke.SerializedLambda)
				return new SerializedLambdaDescriptor((java.lang.invoke.SerializedLambda) serializedResult);
			return null;
		}

		@Override public String getCapturingClass() { return lambda.getCapturingClass(); }
		@Override public String getFunctionalInterfaceClass() { return lambda.getFunctionalInterfaceClass(); }
		@Override public String getFunctionalInterfaceMethodName() { return lambda.getFunctionalInterfaceMethodName(); }
		@Override public String getFunctionalInterfaceMethodSignature() { return lambda.getFunctionalInterfaceMethodSignature(); }
		@Override public String getImplClass() { return lambda.getImplClass(); }
		@Override public String getImplMethodName() { return lambda.getImplMethodName(); }
		@Override public String getImplMethodSignature() { return lambda.getImplMethodSignature(); }
		@Override public int getImplMethodKind() { return lambda.getImplMethodKind(); }
		@Override public String getInstantiatedMethodType() { return lambda.getInstantiatedMethodType(); }
		@Override public int getCapturedArgCount() { return lambda.getCapturedArgCount(); }
		@Override public Object getCapturedArg(int i) { return lambda.getCapturedArg(i); }
		@Override public String toString() { return lambda.toString(); }
	}

	static <S extends java.io.Serializable> io.qt.core.QObject lambdaContext(S lambdaExpression){
		if(lambdaExpression instanceof AbstractSignal) {
			QtSignalEmitterInterface containingObject = ((AbstractSignal) lambdaExpression).containingObject();
			if(containingObject instanceof QObject)
				return (QObject)containingObject;
		}
		LambdaInfo lambdaInfo = lambdaInfo(lambdaExpression);
		if (lambdaInfo != null) {
			if(lambdaInfo.owner instanceof AbstractSignal) {
				QtSignalEmitterInterface containingObject = ((AbstractSignal) lambdaInfo.owner).containingObject();
				if(containingObject instanceof QObject)
					return (QObject)containingObject;
			}
			return lambdaInfo.qobject;
		} else {
			return null;
		}
	}
	
	static <S extends java.io.Serializable> Class<?> lambdaReturnType(Class<S> type, S lambdaExpression){
		LambdaInfo lamdaInfo = lambdaInfo(lambdaExpression);
		if (lamdaInfo!=null && lamdaInfo.methodInfo.methodHandle != null) {
			return lamdaInfo.methodInfo.methodHandle.type().returnType();
		} else {
			Class<?> objectType = AccessUtility.instance.getClass(lambdaExpression);
			if(type.isInterface() && !objectType.isSynthetic()) {
				Method functionalMethod = null;
				for(Method method : type.getMethods()) {
					if(!method.isDefault() && method.getDeclaringClass()!=Object.class) {
						functionalMethod = method;
						break;
					}
				}
				if(functionalMethod!=null) {
					try {
						Method mtd = objectType.getMethod(functionalMethod.getName(), functionalMethod.getParameterTypes());
						if(mtd==null || mtd.isBridge() || mtd.isDefault() || Modifier.isAbstract(mtd.getModifiers())) {
							for(Method _mtd : objectType.getMethods()) {
								if(!_mtd.isBridge()
										&& !_mtd.isDefault()
										&& _mtd.getName().equals(functionalMethod.getName())
										&& _mtd.getParameterCount()==functionalMethod.getParameterCount()) {
									mtd = _mtd;
									break;
								}
							}
						}
						if(mtd!=null && !mtd.isBridge() && !mtd.isDefault() && !Modifier.isAbstract(mtd.getModifiers()))
							return mtd.getReturnType();
					} catch (Exception e) {
					}
				}
			}
			return null;
		}
	}
	
	static <S extends java.io.Serializable> int[] lambdaMetaTypes(Class<S> type, S lambdaExpression) {
		LambdaInfo lamdaInfo = lambdaInfo(lambdaExpression);
		if (lamdaInfo!=null && lamdaInfo.methodInfo.reflectiveMethod != null) {
			int parameterCount = lamdaInfo.methodInfo.reflectiveMethod.getParameterCount();
			// Skip the leading parameters receiving the captured values of a capturing lambda.
			int offset = 0;
			Method functionalMethod = functionalMethod(type);
			if(functionalMethod!=null && lamdaInfo.methodInfo.reflectiveMethod.isSynthetic() && parameterCount > functionalMethod.getParameterCount())
				offset = parameterCount - functionalMethod.getParameterCount();
			int[] metaTypes = new int[1+parameterCount-offset];
			AnnotatedElement rt = null;
			if(useAnnotatedType)
				rt = lamdaInfo.methodInfo.reflectiveMethod.getAnnotatedReturnType();
			Class<?> returnType = lamdaInfo.methodInfo.reflectiveMethod.getReturnType();
			Type genericReturnType = lamdaInfo.methodInfo.reflectiveMethod.getGenericReturnType();
			metaTypes[0] = MetaTypeUtility.registerMetaType(returnType, genericReturnType, rt, false, false);
			try {
				Parameter[] parameters = lamdaInfo.methodInfo.reflectiveMethod.getParameters();
				for (int i = offset; i < parameters.length; i++) {
					metaTypes[i-offset+1] = MetaTypeUtility.registerMetaType(parameters[i]);
				}
			}catch(java.lang.reflect.MalformedParametersException e) {
				for (int i = offset; i < parameterCount; i++) {
					AnnotatedElement annotatedParameterType = null;
			    	if(useAnnotatedType)
			    		annotatedParameterType = lamdaInfo.methodInfo.reflectiveMethod.getAnnotatedParameterTypes()[i];
					metaTypes[i-offset+1] = MetaTypeUtility.registerMetaType(lamdaInfo.methodInfo.reflectiveMethod.getParameterTypes()[i], lamdaInfo.methodInfo.reflectiveMethod.getGenericParameterTypes()[i], annotatedParameterType, false, false);
				}
			}
			return metaTypes;
		}else {
			Class<?> objectType = AccessUtility.instance.getClass(lambdaExpression);
			if(type.isInterface() && !objectType.isSynthetic()) {
				Method functionalMethod = null;
				for(Method method : type.getMethods()) {
					if(!method.isDefault() && method.getDeclaringClass()!=Object.class) {
						functionalMethod = method;
						break;
					}
				}
				if(functionalMethod!=null) {
					try {
						Method mtd = objectType.getMethod(functionalMethod.getName(), functionalMethod.getParameterTypes());
						if(mtd==null || mtd.isBridge() || mtd.isDefault() || Modifier.isAbstract(mtd.getModifiers())) {
							for(Method _mtd : objectType.getMethods()) {
								if(!_mtd.isBridge()
										&& !_mtd.isDefault()
										&& _mtd.getName().equals(functionalMethod.getName())
										&& _mtd.getParameterCount()==functionalMethod.getParameterCount()) {
									mtd = _mtd;
									break;
								}
							}
						}
						if(mtd!=null && !mtd.isBridge() && !mtd.isDefault() && !Modifier.isAbstract(mtd.getModifiers())) {
							int[] metaTypes = new int[mtd.getParameterCount()+1];
							if(mtd.getReturnType()==void.class) {
								metaTypes[0] = QMetaType.Type.Void.value();
							}else {
								AnnotatedElement ae = null;
								if(useAnnotatedType) {
									ae = mtd.getAnnotatedReturnType();
								}
								Class<?> returnType = mtd.getReturnType();
								Type genericReturnType = mtd.getGenericReturnType();
								metaTypes[0] = MetaTypeUtility.registerMetaType(returnType, genericReturnType, ae, false, false);
							}
							try {
								Parameter[] parameters = mtd.getParameters();
								for (int i = 0; i < parameters.length; i++) {
									metaTypes[i+1] = MetaTypeUtility.registerMetaType(parameters[i]);
								}
							}catch(java.lang.reflect.MalformedParametersException e) {
								for (int i = 0; i < mtd.getParameterCount(); i++) {
									AnnotatedElement annotatedParameterType = null;
							    	if(useAnnotatedType)
							    		annotatedParameterType = mtd.getAnnotatedParameterTypes()[i];
									metaTypes[i+1] = MetaTypeUtility.registerMetaType(mtd.getParameterTypes()[i], mtd.getGenericParameterTypes()[i], annotatedParameterType, false, false);
								}
							}
							return metaTypes;
						}
					} catch (Exception e) {
					}
				}
			}
			return null;
		}
	}
	
	static <S extends java.io.Serializable> Class<?>[] lambdaClassTypes(Class<S> type, S lambdaExpression) {
		LambdaInfo lamdaInfo = lambdaInfo(lambdaExpression);
		if (lamdaInfo!=null && lamdaInfo.methodInfo.reflectiveMethod != null) {
			Class<?>[] parameters;
			try {
				parameters = lamdaInfo.methodInfo.reflectiveMethod.getParameterTypes();
			}catch(java.lang.reflect.MalformedParametersException e) {
				parameters = new Class[lamdaInfo.methodInfo.reflectiveMethod.getParameterCount()];
			}
			// The synthetic method of a capturing lambda receives the captured values
			// as leading parameters. Skip them so that the result only describes
			// the parameters of the functional interface.
			int offset = 0;
			Method functionalMethod = functionalMethod(type);
			if(functionalMethod!=null && lamdaInfo.methodInfo.reflectiveMethod.isSynthetic() && parameters.length > functionalMethod.getParameterCount())
				offset = parameters.length - functionalMethod.getParameterCount();
			Class<?>[] classTypes = new Class[1+parameters.length-offset];
			classTypes[0] = lamdaInfo.methodInfo.reflectiveMethod.getReturnType();
			for (int i = offset; i < parameters.length; i++) {
				classTypes[i-offset+1] = parameters[i];
			}
			return classTypes;
		}else {
			Class<?> objectType = AccessUtility.instance.getClass(lambdaExpression);
			if(type.isInterface() && !objectType.isSynthetic()) {
				Method functionalMethod = null;
				for(Method method : type.getMethods()) {
					if(!method.isDefault() && method.getDeclaringClass()!=Object.class) {
						functionalMethod = method;
						break;
					}
				}
				if(functionalMethod!=null) {
					try {
						Method mtd = objectType.getMethod(functionalMethod.getName(), functionalMethod.getParameterTypes());
						if(mtd==null || mtd.isBridge() || mtd.isDefault() || Modifier.isAbstract(mtd.getModifiers())) {
							for(Method _mtd : objectType.getMethods()) {
								if(!_mtd.isBridge()
										&& !_mtd.isDefault()
										&& _mtd.getName().equals(functionalMethod.getName())
										&& _mtd.getParameterCount()==functionalMethod.getParameterCount()) {
									mtd = _mtd;
									break;
								}
							}
						}
						if(mtd!=null && !mtd.isBridge() && !mtd.isDefault() && !Modifier.isAbstract(mtd.getModifiers())) {
							Class<?>[] classTypes = new Class[mtd.getParameterCount()+1];
							if(mtd.getReturnType()==void.class) {
								classTypes[0] = void.class;
							}else {
								classTypes[0] = mtd.getReturnType();
							}
							Class<?>[] params = mtd.getParameterTypes();
							for (int i = 0; i < params.length; i++) {
								classTypes[i+1] = params[i];
							}
							return classTypes;
						}
					} catch (Exception e) {
					}
				}
			}
			return null;
		}
	}
	
	private static Method functionalMethod(Class<?> type) {
		if(type!=null && type.isInterface()) {
			for(Method method : type.getMethods()) {
				if(!method.isDefault()
						&& !Modifier.isStatic(method.getModifiers())
						&& method.getDeclaringClass()!=Object.class) {
					return method;
				}
			}
		}
		return null;
	}

	static <S extends java.io.Serializable> java.lang.reflect.Executable lambdaExecutable(S lambdaExpression){
		LambdaInfo lamdaInfo = lambdaInfo(lambdaExpression);
		if (lamdaInfo!=null) {
			if(lamdaInfo.methodInfo.reflectiveMethod != null)
				return lamdaInfo.methodInfo.reflectiveMethod;
			else
				return lamdaInfo.methodInfo.reflectiveConstructor;
		}else 
			return null;
	}
	
	@NativeAccess
	private static String objectToString(Object object) {
		if (object != null) {
			try {
				Method toStringMethod = AccessUtility.instance.getClass(object).getMethod("toString");
				if (toStringMethod.getDeclaringClass() != Object.class) {
					return object.toString();
				}
			} catch (Exception e) {
			}
		}
		return null;
	}

	static LambdaInfo.MethodInfo lambdaSlotHandles(Class<?> slotClass) {
		return lambdaSlotHandles.get(slotClass);
	}

	static LambdaInfo.MethodInfo lambdaSlotHandles(Class<?> slotClass, InternalAccess.LambdaDescriptor serializedLambda) {
		return lambdaSlotHandles.computeIfAbsent(slotClass, cls -> {
			Class<?> implClass = null;
			MethodHandle methodHandle = null;
			Method reflectiveMethod = null;
			boolean isStaticMethod = false;
			Constructor<?> reflectiveConstructor = null;	
			try {
				implClass = slotClass.getClassLoader()
						.loadClass(LambdaTools.getImplClass(serializedLambda).replace('/', '.'));
				Lookup lookup = ReflectionUtility.privateLookup(implClass);
				if (LambdaTools.getImplMethodKind(serializedLambda) == MethodHandleInfo.REF_invokeVirtual
						|| LambdaTools.getImplMethodKind(serializedLambda) == MethodHandleInfo.REF_invokeInterface) {
					methodHandle = lookup.findVirtual(implClass, LambdaTools.getImplMethodName(serializedLambda),
							MethodType.fromMethodDescriptorString(LambdaTools.getImplMethodSignature(serializedLambda),
									implClass.getClassLoader()));
					if(methodHandle!=null)
						reflectiveMethod = MethodHandles.reflectAs(Method.class, methodHandle);
				} else if (LambdaTools.getImplMethodKind(serializedLambda) == MethodHandleInfo.REF_invokeSpecial) {
					methodHandle = lookup.findSpecial(implClass, LambdaTools.getImplMethodName(serializedLambda),
							MethodType.fromMethodDescriptorString(LambdaTools.getImplMethodSignature(serializedLambda),
									implClass.getClassLoader()),
							implClass);
					if(methodHandle!=null)
						reflectiveMethod = MethodHandles.reflectAs(Method.class, methodHandle);
				} else if (LambdaTools.getImplMethodKind(serializedLambda) == MethodHandleInfo.REF_invokeStatic) {
					methodHandle = lookup.findStatic(implClass, LambdaTools.getImplMethodName(serializedLambda),
							MethodType.fromMethodDescriptorString(LambdaTools.getImplMethodSignature(serializedLambda),
									implClass.getClassLoader()));
					isStaticMethod = true;
					if(methodHandle!=null)
						reflectiveMethod = MethodHandles.reflectAs(Method.class, methodHandle);
				} else if (LambdaTools.getImplMethodKind(serializedLambda) == MethodHandleInfo.REF_newInvokeSpecial) {
					methodHandle = lookup.findConstructor(implClass,
							MethodType.fromMethodDescriptorString(LambdaTools.getImplMethodSignature(serializedLambda),
									implClass.getClassLoader()));
					if(methodHandle!=null)
						reflectiveConstructor = MethodHandles.reflectAs(Constructor.class, methodHandle);
				}
			} catch (ClassNotFoundException | NoSuchMethodException | IllegalAccessException | IllegalArgumentException
					| TypeNotPresentException e) {
				java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.WARNING,
						"Exception caught while analyzing slot", e);
			}
			QMetaMethod metaMethod = null;
			int ownerIndex = -1;
			int qobjectIndex = -1;
			if(reflectiveMethod != null) {
				if(isStaticMethod) {
					for (int i = 0; i < LambdaTools.getCapturedArgCount(serializedLambda); i++) {
						if (LambdaTools.getCapturedArg(serializedLambda, i) instanceof QObject) {
							qobjectIndex = i;
							break;
						}
					}
					if(reflectiveMethod.isAnnotationPresent(QtInvokable.class))
						metaMethod = QMetaMethod.fromReflectedMethod(reflectiveMethod);
				}else {
					if(LambdaTools.getCapturedArgCount(serializedLambda)>0){
						Object capturedArg0 = LambdaTools.getCapturedArg(serializedLambda, 0);
						if(implClass.isInstance(capturedArg0)) {
							ownerIndex = 0;
							if (QObject.class.isAssignableFrom(implClass) && capturedArg0 instanceof QObject) {
								qobjectIndex = 0;
							}else if(capturedArg0 instanceof QMetaObject.Signal
					                && reflectiveMethod.getName().equals("emit")){
								metaMethod = QMetaMethod.fromSignal((QMetaObject.Signal)capturedArg0);
							}
						}
					}
					if(metaMethod==null) {
						metaMethod = QMetaMethod.fromReflectedMethod(reflectiveMethod);
						if(metaMethod.isValid() && reflectiveMethod.isAnnotationPresent(QtUninvokable.class))
							reflectiveMethod = metaMethod.toReflectedMethod();
					}
				}
			}else if(reflectiveConstructor!=null && reflectiveConstructor.isAnnotationPresent(QtInvokable.class)) {
				metaMethod = QMetaMethod.fromReflectedConstructor(reflectiveConstructor);
			}
			if (methodHandle!=null && methodHandle.isVarargsCollector())
				methodHandle = methodHandle.asFixedArity();
			return new LambdaInfo.MethodInfo(implClass, 
					LambdaTools.getCapturedArgCount(serializedLambda)>0, 
					ownerIndex, 
					qobjectIndex,
					LambdaTools.getCapturingClass(serializedLambda),
					methodHandle, 
					reflectiveMethod, 
					isStaticMethod, 
					reflectiveConstructor, 
					metaMethod);
		});
	}
}
