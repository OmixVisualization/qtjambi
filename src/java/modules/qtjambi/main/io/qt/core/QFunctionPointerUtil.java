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
package io.qt.core;

import java.lang.invoke.*;
import java.lang.reflect.*;
import java.nio.*;
import java.util.*;
import io.qt.*;

final class QFunctionPointerUtil {
    static {
    	QtJambi_LibraryUtilities.initialize();
    }
	private QFunctionPointerUtil() {}
	
	// The single abstract method of a functional interface.
	private static Method functionMethodOf(Class<?> functionalInterface) {
		if(!functionalInterface.isInterface())
			throw new IllegalArgumentException(functionalInterface.getName().replace('$', '.')+" is not an interface.");
		if(!functionalInterface.isAnnotationPresent(FunctionalInterface.class))
			throw new IllegalArgumentException(functionalInterface.getName().replace('$', '.')+" is not a functional interface. Annotation @FunctionalInterface expected.");
		Method functionMethod = null;
		for(Method method : functionalInterface.getMethods()) {
			if(!Modifier.isStatic(method.getModifiers()) && !method.isDefault() && Modifier.isAbstract(method.getModifiers())) {
				if(isObjectMethod(method))
					continue;
				if(functionMethod!=null)
					throw new IllegalArgumentException(functionalInterface.getName().replace('$', '.')+" is not a functional interface.");
				functionMethod = method;
			}
		}
		if(functionMethod==null)
			throw new IllegalArgumentException(functionalInterface.getName().replace('$', '.')+" is not a functional interface.");
		return functionMethod;
	}

	// abstract redeclarations of public Object methods do not count for functional interfaces
	private static boolean isObjectMethod(Method method) {
		try {
			return Modifier.isPublic(Object.class.getMethod(method.getName(), method.getParameterTypes()).getModifiers());
		} catch (NoSuchMethodException e) {
			return false;
		}
	}

	@NativeAccess
	private static <T extends io.qt.QtObjectInterface> T createProxy(Class<T> functionalInterface) {
		Method functionMethod = functionMethodOf(functionalInterface);
		return functionalInterface.cast(Proxy.newProxyInstance(
				functionalInterface.getClassLoader(),
				new Class[] {functionalInterface},
				invocationHandlers.computeIfAbsent(functionMethod, JavaToCppInvocationHandler::new)
			));
	}

	/**
	 * Proxy of a native closure of a Java function. For a QFunctionPointer created by
	 * {@link QFunctionPointer#of(Class, Object)} the proxy holds a copy of it ({@link QFunctionPointer#clone()}),
	 * i.e. it shares the closure as owner of its own and leaves the original free for garbage collection and
	 * {@link QFunctionPointer#dispose()}. For a Java function passed as callback it holds the function.
	 * Otherwise the garbage collector could retire the closure while the proxy is still in use. Not cached for the same reason.
	 */
	@NativeAccess
	private static <T extends io.qt.QtObjectInterface> T createOwnedProxy(Class<T> functionalInterface, Object owner) {
		Method functionMethod = functionMethodOf(functionalInterface);
		JavaToCppInvocationHandler handler;
		if(owner instanceof QFunctionPointer && ((QFunctionPointer)owner).__argumentTypes!=null) {
			QFunctionPointer fp = (QFunctionPointer)owner;
			handler = new JavaToCppInvocationHandler(functionMethod, null);
			checkSameSignature(fp.__rcInterface, fp.__returnType, fp.__argumentTypes, functionalInterface, handler.returnType, handler.argumentTypes);
			handler = new JavaToCppInvocationHandler(functionMethod, fp.clone());
		}else {
			handler = new JavaToCppInvocationHandler(functionMethod, owner);
		}
		return functionalInterface.cast(Proxy.newProxyInstance(
				functionalInterface.getClassLoader(),
				new Class[] {functionalInterface},
				handler
			));
	}

	private static final Map<Method, InvocationHandler> invocationHandlers = Collections.synchronizedMap(new HashMap<>());

	/**
	 * Implementation of {@link QFunctionPointer#of(Class, Object)}.
	 */
	static <T> QFunctionPointer create(QFunctionPointer fp, Class<T> functionalInterface, T function) {
		Objects.requireNonNull(functionalInterface, "Argument 'functionalInterface': null not expected.");
		Objects.requireNonNull(function, "Argument 'function': null not expected.");
		if(!functionalInterface.isInstance(function))
			throw new IllegalArgumentException(String.format("%1$s is not an implementation of %2$s.", function.getClass().getName(), functionalInterface.getName().replace('$', '.')));
		CppToJavaInvocationHandler handler;
		try {
			handler = createCallbackHandler(functionalInterface, function);
		} catch (IllegalAccessException e) {
			throw new IllegalArgumentException(e.getMessage(), e);
		}
		fp.__rcFunction = function;
		fp.__rcInterface = functionalInterface;
		fp.__returnType = handler.returnType;
		fp.__argumentTypes = handler.argumentTypes;
		initializeFunctionPointer(fp, functionalInterface, handler);
		return fp;
	}

	private static native void initializeFunctionPointer(QFunctionPointer fp, Class<?> functionalInterface, CppToJavaInvocationHandler handler);

	// cast(Iface) of a typed function pointer: the native signatures have to be equal
	private static void checkSameSignature(Class<?> sourceInterface, QGenericReturnType<?> sourceReturnType, QGenericReturnType<?>[] sourceArgumentTypes,
											Class<?> targetInterface, QGenericReturnType<?> targetReturnType, QGenericReturnType<?>[] targetArgumentTypes) {
		boolean same = sourceArgumentTypes.length==targetArgumentTypes.length && sameNativeType(sourceReturnType, targetReturnType);
		for (int i = 0; same && i < sourceArgumentTypes.length; i++) {
			same = sameNativeType(sourceArgumentTypes[i], targetArgumentTypes[i]);
		}
		if(!same)
			throw new IllegalArgumentException(String.format("Function pointer of type %1$s cannot be cast to %2$s: incompatible signature.",
					sourceInterface==null ? "?" : sourceInterface.getName().replace('$', '.'), targetInterface.getName().replace('$', '.')));
	}

	private static boolean sameNativeType(QGenericArgumentType<?> a, QGenericArgumentType<?> b) {
		if(a.pointerOrReference!=b.pointerOrReference)
			return false;
		if(a.pointerOrReference!=0)
			return true; // pointers and references
		if(a.metaType!=null && b.metaType!=null && a.metaType.isValid() && b.metaType.isValid())
			return a.metaType.id()==b.metaType.id();
		return primitiveOf(a.classType)==primitiveOf(b.classType);
	}

	private static Class<?> primitiveOf(Class<?> cls){
		if(cls==null) return void.class;
		if(cls==Integer.class) return int.class;
		if(cls==Long.class) return long.class;
		if(cls==Short.class) return short.class;
		if(cls==Byte.class) return byte.class;
		if(cls==Double.class) return double.class;
		if(cls==Float.class) return float.class;
		if(cls==Boolean.class) return boolean.class;
		if(cls==Character.class) return char.class;
		if(cls==Void.class) return void.class;
		return cls;
	}

	/**
	 * Arguments of {@link QFunctionPointer#invoke(QGenericReturnType, Object...)} on a typed function pointer
	 * (created by {@link QFunctionPointer#of(Class, Object)}): converted according to the declared signature.
	 */
	static Object[] typedArguments(QFunctionPointer fp, Object[] args) {
		QGenericReturnType<?>[] types = fp.__argumentTypes;
		int count = args==null ? 0 : args.length;
		if(count!=types.length)
			throw new IllegalArgumentException(String.format("Wrong number of arguments for function pointer of type %1$s: %2$s expected, %3$s given.",
					interfaceName(fp), types.length, count));
		Object[] result = new Object[count];
		for (int i = 0; i < count; i++) {
			QGenericArgumentType<?> type = types[i];
			Object value = args[i];
			if(value instanceof QGenericArgument) {
				// only accepted as wrapper; explicit declarations must not contradict the signature
				QGenericArgument arg = (QGenericArgument)value;
				if(arg.isVariadic())
					throw new IllegalArgumentException(String.format("Argument %1$s: variadic arguments not expected by function pointer of type %2$s.", i+1, interfaceName(fp)));
				if(arg.pointerOrReference!=0 && arg.pointerOrReference!=type.pointerOrReference)
					throw new IllegalArgumentException(String.format("Argument %1$s: passing mode does not match the signature of function pointer of type %2$s.", i+1, interfaceName(fp)));
				if(arg.metaType!=null && arg.metaType.isValid() && type.metaType!=null && type.metaType.isValid() && arg.metaType.id()!=type.metaType.id()
						&& !QMetaType.canConvert(arg.metaType, type.metaType))
					throw new IllegalArgumentException(String.format("Argument %1$s: type %2$s does not match %3$s of function pointer of type %4$s.", i+1, arg.metaType.name(), type.metaType.name(), interfaceName(fp)));
				value = arg.value();
			}
			value = convertArgument(fp, i, type, value);
			result[i] = new QGenericArgument(type.classType, type.metaType, type.pointerOrReference, value);
		}
		return result;
	}

	private static String interfaceName(QFunctionPointer fp) {
		return fp.__rcInterface==null ? "?" : fp.__rcInterface.getName().replace('$', '.');
	}

	// numbers are converted like a C cast; other values are converted natively according to the meta type
	private static Object convertArgument(QFunctionPointer fp, int index, QGenericArgumentType<?> type, Object value) {
		Class<?> target = primitiveOf(type.classType);
		if(type.pointerOrReference==0 && target.isPrimitive()) {
			if(value==null)
				throw new IllegalArgumentException(String.format("Argument %1$s: null not expected for %2$s parameter of function pointer of type %3$s.", index+1, target.getName(), interfaceName(fp)));
			Object converted = convertPrimitive(value, target);
			if(converted==null)
				throw new IllegalArgumentException(String.format("Argument %1$s: %2$s expected, %3$s given (function pointer of type %4$s).", index+1, target.getName(), value.getClass().getName(), interfaceName(fp)));
			return converted;
		}
		if(type.pointerOrReference==-1 && value==null)
			throw new IllegalArgumentException(String.format("Argument %1$s: null not expected for reference parameter of function pointer of type %2$s.", index+1, interfaceName(fp)));
		if(value!=null && type.pointerOrReference==0 && type.classType!=null && !type.classType.isInstance(value)
				&& (type.metaType==null || !type.metaType.isValid())) {
			throw new IllegalArgumentException(String.format("Argument %1$s: %2$s expected, %3$s given (function pointer of type %4$s).", index+1, type.classType.getName(), value.getClass().getName(), interfaceName(fp)));
		}
		return value;
	}

	private static Object convertPrimitive(Object value, Class<?> target) {
		Number number;
		if(value instanceof Number) {
			number = (Number)value;
		}else if(value instanceof Character) {
			number = (int)(Character)value;
		}else if(value instanceof Boolean) {
			number = ((Boolean)value) ? 1 : 0;
		}else if(value instanceof QtEnumerator) {
			number = ((QtEnumerator)value).value();
		}else if(value instanceof QtByteEnumerator) {
			number = ((QtByteEnumerator)value).value();
		}else if(value instanceof QtShortEnumerator) {
			number = ((QtShortEnumerator)value).value();
		}else if(value instanceof QtLongEnumerator) {
			number = ((QtLongEnumerator)value).value();
		}else if(value instanceof QFlags) {
			number = ((QFlags<?>)value).toInt();
		}else {
			return null;
		}
		if(target==int.class) return number.intValue();
		if(target==long.class) return number.longValue();
		if(target==short.class) return number.shortValue();
		if(target==byte.class) return number.byteValue();
		if(target==double.class) return number.doubleValue();
		if(target==float.class) return number.floatValue();
		if(target==boolean.class) return value instanceof Boolean ? value : number.longValue()!=0;
		if(target==char.class) return value instanceof Character ? value : (char)number.intValue();
		return null;
	}

	/**
	 * Return value of a typed invocation: converted to the requested type.
	 */
	@SuppressWarnings("unchecked")
	static <R> R typedReturn(Object result, Object requestedType) {
		Class<?> requested = null;
		if(requestedType instanceof Class)
			requested = primitiveOf((Class<?>)requestedType);
		else if(requestedType instanceof QGenericArgumentType)
			requested = primitiveOf(((QGenericArgumentType<?>)requestedType).classType);
		if(requested==void.class)
			return null;
		if(requested!=null && requested.isPrimitive() && result!=null) {
			Object converted = convertPrimitive(result, requested);
			if(converted!=null)
				return (R)converted;
		}
		return (R)result;
	}
	
	// Value types (Qt value classes, containers) may be passed by value, by reference or by pointer;
	// only type annotations tell which one.
	private static boolean isValueTypeOfUnknownPassing(Class<?> parameterType, int metaTypeId) {
		if(new QMetaType(metaTypeId).flags().testFlag(QMetaType.TypeFlag.IsPointer))
			return false;
		return (QtObjectInterface.class.isAssignableFrom(parameterType) && !QObject.class.isAssignableFrom(parameterType))
				|| Collection.class.isAssignableFrom(parameterType)
				|| Map.class.isAssignableFrom(parameterType);
	}

	private static abstract class AbstractInvocationHandler implements InvocationHandler{
		@NativeAccess
		final QGenericReturnType<?> returnType;
		@NativeAccess
		final QGenericReturnType<?>[] argumentTypes;
		
		AbstractInvocationHandler(Method functionMethod) {
			super();
			QtMetaType metaTypeDecl = null;
			QtPointerType pointerType = null;
			QtReferenceType referenceType = null;
			if(QtJambi_LibraryUtilities.internal.useAnnotatedType()) {
				if(functionMethod.getAnnotatedReturnType()!=null) {
					metaTypeDecl = functionMethod.getAnnotatedReturnType().getAnnotation(QtMetaType.class);
					pointerType = functionMethod.getAnnotatedReturnType().getAnnotation(QtPointerType.class);
					referenceType = functionMethod.getAnnotatedReturnType().getAnnotation(QtReferenceType.class);
				}
			}
			if(metaTypeDecl==null)
				metaTypeDecl = functionMethod.getAnnotation(QtMetaType.class);
			QGenericReturnType<?> returnType;
			if(metaTypeDecl!=null) {
				QMetaType metaType;
				if(metaTypeDecl.id()!=0) {
					metaType = new QMetaType(metaTypeDecl.id());
				}else if(metaTypeDecl.type()!=QMetaType.Type.UnknownType){
					metaType = new QMetaType(metaTypeDecl.type());
				}else {
					int id = QtJambi_LibraryUtilities.internal.findMetaType(metaTypeDecl.name());
					if(id==0) {
						if(metaTypeDecl.name().isEmpty())
							throw new IllegalArgumentException("Incomplete @QtMetaType declaration. Either use type, id or name to specify meta type.");
						else
							throw new IllegalArgumentException("Unable to detect meta type "+metaTypeDecl.name());
					}
					metaType = new QMetaType(id);
				}
				returnType = new QGenericReturnType<>(functionMethod.getReturnType(), metaType, 0);
				if(pointerType!=null)
					returnType = returnType.asPointer();
				else if(referenceType!=null) {
					if(referenceType.isConst())
						returnType = returnType.asConstRef();
					else
						returnType = returnType.asRef();
				}
			}else if(functionMethod.getReturnType().isArray() 
					|| (functionMethod.getReturnType().isPrimitive() && pointerType==null && referenceType==null)
					|| Buffer.class.isAssignableFrom(functionMethod.getReturnType())) {
				returnType = new QGenericReturnType<>(functionMethod.getReturnType(), null, 0);
			}else {
				if(functionMethod.getReturnType().isInterface() 
						&& QtObjectInterface.class.isAssignableFrom(functionMethod.getReturnType())
						&& functionMethod.getReturnType().isAnnotationPresent(FunctionalInterface.class)
						&& QtJambi_LibraryUtilities.internal.findGeneratedSuperclass(functionMethod.getReturnType())==null) {
					returnType = new QGenericReturnType<>(functionMethod.getReturnType(), null, 2);
				}else {
					AnnotatedElement annotatedReturnType = null;
					if(QtJambi_LibraryUtilities.internal.useAnnotatedType())
						annotatedReturnType = functionMethod.getAnnotatedReturnType();
					int metaType = QtJambi_LibraryUtilities.internal.registerMetaType(functionMethod.getReturnType(), functionMethod.getGenericReturnType(), annotatedReturnType, false, false);
					if(metaType!=0) {
						returnType = new QGenericReturnType<>(functionMethod.getReturnType(), new QMetaType(metaType), 0);
						if(referenceType!=null && referenceType.isConst()) {
							returnType = returnType.asConstRef();
						}
					}else {
						returnType = new QGenericReturnType<>(functionMethod.getReturnType(), null, 0);
						if(pointerType!=null)
							returnType = returnType.asPointer();
						else if(referenceType!=null) {
							if(referenceType.isConst())
								returnType = returnType.asConstRef();
							else
								returnType = returnType.asRef();
						}
					}
				}
			}
			QGenericReturnType<?>[] argumentTypes = new QGenericReturnType<?>[functionMethod.getParameterCount()];
            Class<?>[] parameterTypes = functionMethod.getParameterTypes();
            Type[] genericParameterTypes = functionMethod.getGenericParameterTypes();
            AnnotatedElement[] annotatedParameterTypes = null;
            if(QtJambi_LibraryUtilities.internal.useAnnotatedType())
            	annotatedParameterTypes = functionMethod.getAnnotatedParameterTypes();
			for (int i = 0; i < argumentTypes.length; i++) {
				// annotations of the return type or the previous parameter must not apply to this parameter
				pointerType = null;
				referenceType = null;
				metaTypeDecl = null;
				if(annotatedParameterTypes!=null && annotatedParameterTypes[i]!=null) {
					pointerType = annotatedParameterTypes[i].getAnnotation(QtPointerType.class);
					referenceType = annotatedParameterTypes[i].getAnnotation(QtReferenceType.class);
					metaTypeDecl = annotatedParameterTypes[i].getAnnotation(QtMetaType.class);
				}
				QGenericReturnType<?> argumentType;
				Class<?> parameterType = parameterTypes[i];
				Type genericParameterType = genericParameterTypes[i];
				if(functionMethod.isVarArgs() && parameterType.isArray()) {
					parameterType = parameterType.getComponentType();
					if(genericParameterType instanceof GenericArrayType) {
						genericParameterType = ((GenericArrayType)genericParameterType).getGenericComponentType();
					}else {
						genericParameterType = parameterType;
					}
				}
				if(metaTypeDecl!=null) {
					QMetaType metaType;
					if(metaTypeDecl.id()!=0) {
						metaType = new QMetaType(metaTypeDecl.id());
					}else if(metaTypeDecl.type()!=QMetaType.Type.UnknownType){
						metaType = new QMetaType(metaTypeDecl.type());
					}else {
						int id = QtJambi_LibraryUtilities.internal.findMetaType(metaTypeDecl.name());
						if(id==0) {
							if(metaTypeDecl.name().isEmpty())
								throw new IllegalArgumentException("Incomplete @QtMetaType declaration. Either use type, id or name to specify meta type.");
							else
								throw new IllegalArgumentException("Unable to detect meta type "+metaTypeDecl.name());
						}
						metaType = new QMetaType(id);
					}
					argumentType = new QGenericReturnType<>(parameterType, metaType, 0);
					if(pointerType!=null)
						argumentType = argumentType.asPointer();
					else if(referenceType!=null) {
						if(referenceType.isConst())
							argumentType = argumentType.asConstRef();
						else
							argumentType = argumentType.asRef();
					}
				}else if(parameterType.isArray() 
						|| (parameterType.isPrimitive() && pointerType==null && referenceType==null)
						|| Buffer.class.isAssignableFrom(parameterType)) {
					argumentType = new QGenericReturnType<>(parameterType, null, 0);
				}else {
					if(parameterType.isInterface() 
							&& QtObjectInterface.class.isAssignableFrom(parameterType)
							&& parameterType.isAnnotationPresent(FunctionalInterface.class)
							&& QtJambi_LibraryUtilities.internal.findGeneratedSuperclass(parameterType)==null) {
						argumentType = new QGenericReturnType<>(parameterType, null, 2);
					}else {
						int metaType = QtJambi_LibraryUtilities.internal.registerMetaType(parameterType, genericParameterType, annotatedParameterTypes==null ? null : annotatedParameterTypes[i], false, false);
						if(metaType!=0 && annotatedParameterTypes==null && isValueTypeOfUnknownPassing(parameterType, metaType)) {
							// without type annotations (e.g. Android) @QtReferenceType/@QtPointerType are invisible:
							// passing such a value by value would crash a function expecting a reference
							throw new QUnsuccessfulInvocationException(String.format("Type %1$s not supported without pointer or reference arithmetic.", parameterType.getName()));
						}
						if(metaType!=0) {
							argumentType = new QGenericReturnType<>(parameterType, new QMetaType(metaType), 0);
							if(referenceType!=null && referenceType.isConst()) {
								argumentType = argumentType.asConstRef();
							}
						}else {
							argumentType = new QGenericReturnType<>(parameterType, null, 0);
							if(pointerType!=null)
								argumentType = argumentType.asPointer();
							else if(referenceType!=null) {
								if(referenceType.isConst())
									argumentType = argumentType.asConstRef();
								else
									argumentType = argumentType.asRef();
							}
						}
					}
				}
				argumentTypes[i] = argumentType;
			}
			this.returnType = returnType;
			this.argumentTypes = argumentTypes;
		}
	}
	
	private static final class JavaToCppInvocationHandler extends AbstractInvocationHandler{

		private final Class<?> declaringClass;
		// keeps the owner of a native closure alive (see createOwnedProxy)
		@SuppressWarnings("unused")
		private final Object owner;

		JavaToCppInvocationHandler(Method functionMethod) {
			this(functionMethod, null);
		}

		JavaToCppInvocationHandler(Method functionMethod, Object owner) {
			super(functionMethod);
			declaringClass = functionMethod.getDeclaringClass();
			this.owner = owner;
		}
		
		@Override
		public Object invoke(Object proxy, Method method, Object[] args) throws Throwable {
			if(proxy instanceof QtObjectInterface) {
				QtObjectInterface iface = (QtObjectInterface)proxy;
				if(Modifier.isAbstract(method.getModifiers())) {
					if(method.isVarArgs()) {
						List<QGenericArgument> arguments = new ArrayList<>();
						int j = argumentTypes.length-1;
						for (int i = 0; i < (args==null ? 0 : args.length); i++) {
							if(i<j) {
								arguments.add(new QGenericArgument(argumentTypes[i].classType, argumentTypes[i].metaType, argumentTypes[i].pointerOrReference, args[i]));
							}else {
								Object[] varArg = (Object[])args[i];
								for (int k = 0; k < varArg.length; k++) {
									// the elements of the Java varargs parameter are the variadic arguments of the native function
									arguments.add(new QGenericArgument(argumentTypes[j].classType, argumentTypes[j].metaType, argumentTypes[j].pointerOrReference, varArg[k], true));
								}
							}
						}
						return QFunctionPointer.invoke_native(iface, returnType, arguments.toArray(new Object[arguments.size()]));
					}else {
						Object[] arguments = new Object[argumentTypes.length];
						for (int i = 0; i < arguments.length; i++) {
							arguments[i] = new QGenericArgument(argumentTypes[i].classType, argumentTypes[i].metaType, argumentTypes[i].pointerOrReference, args[i]);
						}
						return QFunctionPointer.invoke_native(iface, returnType, arguments);
					}
				}else if(method.getDeclaringClass()==Object.class){
					switch(method.getName()) {
					case "hashCode":
						return Long.hashCode(QNativePointer.fromObject(iface).pointerAt(0).pointer());
					case "equals":
						if(args[0] instanceof QtObjectInterface) {
							if(Proxy.isProxyClass(args[0].getClass())) {
								InvocationHandler ih = Proxy.getInvocationHandler(args[0]);
								return ih==this && QNativePointer.fromObject(iface).pointerAt(0).pointer()
										== QNativePointer.fromObject((QtObjectInterface)args[0]).pointerAt(0).pointer();
							}
						}
						return false;
					case "toString":
						return String.format("%1$s@%2$s", declaringClass.getName(), Long.toHexString(QNativePointer.fromObject(iface).pointerAt(0).pointer()));
					}
				}else if(method.isDefault()) {
					return CoreUtility.invokeInterfaceDefaultMethod(method, proxy, args);
				}
			}
			return null;
		}
	}
	
	/**
	 * Calls a Java function from a native callback (closure) created by QtJambi.
	 * The native side reads argumentTypes and returnType to describe the native signature,
	 * converts the native arguments and calls {@link #call(Object[])}.
	 */
	private static final class CppToJavaInvocationHandler extends AbstractInvocationHandler{

		@NativeAccess
		private final boolean isVarArgs;
		private final MethodHandle functionMethod;
		private final Object functionalInterface;
		@NativeAccess private long peer;

		public CppToJavaInvocationHandler(Method functionMethod, Object functionalInterface) throws IllegalAccessException {
			super(functionMethod);
			isVarArgs = functionMethod.isVarArgs();
			this.functionMethod = CoreUtility.getMethodHandle(functionMethod);
			this.functionalInterface = functionalInterface;
		}

		@NativeAccess
		private Object call(Object[] args) throws Throwable {
			Object[] newArgs = new Object[args.length + 1];
			newArgs[0] = functionalInterface;
			System.arraycopy(args, 0, newArgs, 1, args.length);
			return functionMethod.invokeWithArguments(newArgs);
		}

		@Override
		public Object invoke(Object proxy, Method method, Object[] args) throws Throwable {
			throw new UnsupportedOperationException();
		}
	}

	@NativeAccess
	private static CppToJavaInvocationHandler createCallbackHandler(Class<?> functionalInterfaceClass, Object functionalInterface) throws IllegalAccessException {
		return new CppToJavaInvocationHandler(functionMethodOf(functionalInterfaceClass), functionalInterface);
	}
}
