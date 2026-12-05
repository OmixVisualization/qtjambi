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

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.lang.invoke.MethodHandleInfo;
import java.lang.ref.SoftReference;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.net.URL;
import java.net.URLDecoder;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.WeakHashMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

import io.qt.InternalAccess;

/**
 * Describes lambda expressions and method references on Android.
 * <p>
 * The d8 compiler desugars every lambda into a synthetic class (e.g. {@code Outer$$ExternalSyntheticLambda0})
 * without {@code writeReplace}, and Android has no {@code java.lang.invoke.SerializedLambda}.
 * The content of a SerializedLambda is recovered from the class itself:
 * the captured arguments are its instance fields {@code f$0}, {@code f$1}, ... (in capture order),
 * the implementation method is the target of the call in its functional method, read from the dex code
 * of the application's APK. The dex analysis is done once per lambda class.
 * </p>
 * @hidden
 */
final class DexLambdaAnalyzer {
	private DexLambdaAnalyzer() {}

	private static final boolean available;
	static {
		boolean _available = false;
		try {
			_available = "Dalvik".equals(System.getProperty("java.vm.name"))
					|| Class.forName("dalvik.system.BaseDexClassLoader")!=null;
		}catch(Throwable t) {}
		available = _available;
	}

	static boolean isAvailable() {
		return available;
	}

	/**
	 * The description of a lambda class without the captured values.
	 */
	private static final class Shape {
		final String capturingClass;
		final String functionalInterfaceClass;
		final String functionalInterfaceMethodName;
		final String functionalInterfaceMethodSignature;
		final String implClass;
		final String implMethodName;
		final String implMethodSignature;
		final int implMethodKind;
		final Field[] capturedFields;

		Shape(String capturingClass, String functionalInterfaceClass, String functionalInterfaceMethodName,
				String functionalInterfaceMethodSignature, String implClass, String implMethodName,
				String implMethodSignature, int implMethodKind, Field[] capturedFields) {
			this.capturingClass = capturingClass;
			this.functionalInterfaceClass = functionalInterfaceClass;
			this.functionalInterfaceMethodName = functionalInterfaceMethodName;
			this.functionalInterfaceMethodSignature = functionalInterfaceMethodSignature;
			this.implClass = implClass;
			this.implMethodName = implMethodName;
			this.implMethodSignature = implMethodSignature;
			this.implMethodKind = implMethodKind;
			this.capturedFields = capturedFields;
		}
	}

	private static final Shape UNKNOWN = new Shape(null, null, null, null, null, null, null, 0, new Field[0]);
	private static final Map<Class<?>, Shape> shapes = Collections.synchronizedMap(new WeakHashMap<>());

	private static final class Descriptor implements InternalAccess.LambdaDescriptor {
		private final Shape shape;
		private final Object[] capturedArgs;

		Descriptor(Shape shape, Object[] capturedArgs) {
			this.shape = shape;
			this.capturedArgs = capturedArgs;
		}

		@Override public String getCapturingClass() { return shape.capturingClass; }
		@Override public String getFunctionalInterfaceClass() { return shape.functionalInterfaceClass; }
		@Override public String getFunctionalInterfaceMethodName() { return shape.functionalInterfaceMethodName; }
		@Override public String getFunctionalInterfaceMethodSignature() { return shape.functionalInterfaceMethodSignature; }
		@Override public String getImplClass() { return shape.implClass; }
		@Override public String getImplMethodName() { return shape.implMethodName; }
		@Override public String getImplMethodSignature() { return shape.implMethodSignature; }
		@Override public int getImplMethodKind() { return shape.implMethodKind; }
		// d8 keeps only the erased signature of the functional method
		@Override public String getInstantiatedMethodType() { return shape.functionalInterfaceMethodSignature; }
		@Override public int getCapturedArgCount() { return capturedArgs.length; }
		@Override public Object getCapturedArg(int i) { return capturedArgs[i]; }

		@Override
		public String toString() {
			return "DexLambda[" + shape.capturingClass + ": " + shape.functionalInterfaceClass + "." + shape.functionalInterfaceMethodName
					+ shape.functionalInterfaceMethodSignature + " -> " + shape.implClass + "." + shape.implMethodName
					+ shape.implMethodSignature + " (kind " + shape.implMethodKind + "), " + capturedArgs.length + " captured]";
		}
	}

	/**
	 * @return the description of the lambda object or null if its class is not a d8 lambda class
	 */
	static InternalAccess.LambdaDescriptor describe(Class<?> lambdaClass, Object lambda) throws IllegalAccessException {
		Shape shape = shapes.get(lambdaClass);
		if(shape==null) {
			try {
				shape = analyze(lambdaClass);
			}catch(Throwable t) {
				java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.FINE,
						"Unable to analyze lambda class "+lambdaClass.getName(), t);
				shape = null;
			}
			if(shape==null)
				shape = UNKNOWN;
			shapes.put(lambdaClass, shape);
		}
		if(shape==UNKNOWN)
			return null;
		Object[] capturedArgs = new Object[shape.capturedFields.length];
		for (int i = 0; i < capturedArgs.length; i++) {
			capturedArgs[i] = shape.capturedFields[i].get(lambda);
		}
		return new Descriptor(shape, capturedArgs);
	}

	private static final Pattern CAPTURED_FIELD = Pattern.compile("f\\$(\\d+)");

	private static Shape analyze(Class<?> lambdaClass) throws IOException {
		// captured arguments: instance fields f$0, f$1, ...
		Field[] fields = lambdaClass.getDeclaredFields();
		List<Field> instanceFields = new ArrayList<>();
		for (Field field : fields) {
			if(!Modifier.isStatic(field.getModifiers()))
				instanceFields.add(field);
		}
		Field[] capturedFields = new Field[instanceFields.size()];
		for (Field field : instanceFields) {
			Matcher matcher = CAPTURED_FIELD.matcher(field.getName());
			if(!matcher.matches())
				return null;
			int index = Integer.parseInt(matcher.group(1));
			if(index>=capturedFields.length || capturedFields[index]!=null)
				return null;
			field.setAccessible(true);
			capturedFields[index] = field;
		}

		String lambdaDescriptor = descriptorOf(lambdaClass.getName());
		DexClass dexClass = DexIndex.find(lambdaClass.getClassLoader(), lambdaDescriptor);
		if(dexClass==null)
			return null;

		// the functional method is the virtual method calling something outside of the lambda class
		// (bridge methods call the lambda class itself)
		MethodRef functionalMethod = null;
		Call target = null;
		for (MethodRef method : dexClass.virtualMethods()) {
			if(method.codeOffset==0)
				continue;
			Call call = dexClass.dex.singleCall(method.codeOffset, lambdaDescriptor);
			if(call==null)
				continue;
			if(target!=null && !target.equals(call))
				return null; // ambiguous
			target = call;
			functionalMethod = method;
		}
		if(target==null)
			return null;

		// d8 reaches private lambda bodies by static forwarders ($r8$lambda$..., -$$Nest$...): skip them
		if(target.kind==MethodHandleInfo.REF_invokeStatic
				&& (target.name.startsWith("$r8$lambda$") || target.name.startsWith("-$$Nest$"))) {
			DexClass forwarderClass = DexIndex.find(lambdaClass.getClassLoader(), target.classDescriptor);
			if(forwarderClass!=null) {
				for (MethodRef method : forwarderClass.directMethods()) {
					if(method.codeOffset!=0 && method.name.equals(target.name) && method.signature.equals(target.signature)) {
						Call forwarded = forwarderClass.dex.singleCall(method.codeOffset, null);
						if(forwarded!=null && forwarded.classDescriptor.equals(target.classDescriptor)) {
							target = forwarded;
						}
						break;
					}
				}
			}
		}

		String implClass = internalName(target.classDescriptor);
		String functionalInterfaceClass = functionalInterface(lambdaClass, functionalMethod);
		String capturingClass = capturingClass(lambdaClass, implClass, target.name);
		return new Shape(capturingClass, functionalInterfaceClass, functionalMethod.name, functionalMethod.signature,
				implClass, target.name, target.signature, target.kind, capturedFields);
	}

	private static String descriptorOf(String className) {
		return "L" + className.replace('.', '/') + ";";
	}

	private static String internalName(String descriptor) {
		if(descriptor.startsWith("L") && descriptor.endsWith(";"))
			return descriptor.substring(1, descriptor.length()-1);
		return descriptor;
	}

	private static String functionalInterface(Class<?> lambdaClass, MethodRef functionalMethod) {
		int parameterCount = parameterCount(functionalMethod.signature);
		Class<?> first = null;
		for(Class<?> iface : lambdaClass.getInterfaces()) {
			if(iface==java.io.Serializable.class)
				continue;
			if(first==null)
				first = iface;
			for(Method method : iface.getMethods()) {
				if(Modifier.isAbstract(method.getModifiers())
						&& method.getName().equals(functionalMethod.name)
						&& method.getParameterCount()==parameterCount) {
					return iface.getName().replace('.', '/');
				}
			}
		}
		return first==null ? null : first.getName().replace('.', '/');
	}

	private static int parameterCount(String signature) {
		int count = 0;
		int i = 1;
		while(i<signature.length() && signature.charAt(i)!=')') {
			char c = signature.charAt(i);
			while(c=='[')
				c = signature.charAt(++i);
			if(c=='L')
				i = signature.indexOf(';', i);
			++i;
			++count;
		}
		return count;
	}

	/**
	 * The class containing the lambda expression, taken from the name of the lambda class:
	 * {@code Outer$$ExternalSyntheticLambda0} (current d8) or {@code pkg.-$$Lambda$Outer$Hash} (older d8).
	 */
	private static String capturingClass(Class<?> lambdaClass, String implClass, String implMethodName) {
		String name = lambdaClass.getName();
		int idx = name.indexOf("$$ExternalSyntheticLambda");
		if(idx>0)
			return name.substring(0, idx).replace('.', '/');
		idx = name.indexOf("-$$Lambda$");
		if(idx>=0) {
			String pkg = name.substring(0, idx);
			String rest = name.substring(idx + "-$$Lambda$".length());
			ClassLoader loader = lambdaClass.getClassLoader();
			for(int end = rest.lastIndexOf('$'); end>0; end = rest.lastIndexOf('$', end-1)) {
				String candidate = pkg + rest.substring(0, end);
				try {
					Class.forName(candidate, false, loader);
					return candidate.replace('.', '/');
				} catch (Throwable e) {
				}
			}
		}
		return implClass;
	}

	/**
	 * A method of a class definition in a dex file.
	 */
	private static final class MethodRef {
		final String name;
		final String signature;
		final int codeOffset;

		MethodRef(String name, String signature, int codeOffset) {
			this.name = name;
			this.signature = signature;
			this.codeOffset = codeOffset;
		}
	}

	/**
	 * A method call found in dex code.
	 */
	private static final class Call {
		final String classDescriptor;
		final String name;
		final String signature;
		final int kind;

		Call(String classDescriptor, String name, String signature, int kind) {
			this.classDescriptor = classDescriptor;
			this.name = name;
			this.signature = signature;
			this.kind = kind;
		}

		@Override
		public boolean equals(Object obj) {
			if(!(obj instanceof Call))
				return false;
			Call other = (Call)obj;
			return kind==other.kind && classDescriptor.equals(other.classDescriptor)
					&& name.equals(other.name) && signature.equals(other.signature);
		}

		@Override
		public int hashCode() {
			return ((classDescriptor.hashCode()*31 + name.hashCode())*31 + signature.hashCode())*31 + kind;
		}
	}

	private static final class DexClass {
		final DexFile dex;
		final int classDataOffset;

		DexClass(DexFile dex, int classDataOffset) {
			this.dex = dex;
			this.classDataOffset = classDataOffset;
		}

		List<MethodRef> directMethods() {
			return dex.methods(classDataOffset, true);
		}

		List<MethodRef> virtualMethods() {
			return dex.methods(classDataOffset, false);
		}
	}

	/**
	 * The dex files of the APKs of a class loader with an index of their class definitions.
	 */
	private static final class DexIndex {
		private static final Map<ClassLoader, SoftReference<DexIndex>> indexes = new WeakHashMap<>();
		private final Map<String, DexClass> classes = new HashMap<>();

		static DexClass find(ClassLoader loader, String descriptor) throws IOException {
			DexIndex index;
			synchronized (indexes) {
				SoftReference<DexIndex> ref = indexes.get(loader);
				index = ref==null ? null : ref.get();
				if(index==null) {
					index = new DexIndex();
					for(String apk : apkFiles(loader)) {
						index.load(apk);
					}
					indexes.put(loader, new SoftReference<>(index));
				}
			}
			return index.classes.get(descriptor);
		}

		private void load(String apk) throws IOException {
			try(ZipFile zip = new ZipFile(apk)){
				Enumeration<? extends ZipEntry> entries = zip.entries();
				while(entries.hasMoreElements()) {
					ZipEntry entry = entries.nextElement();
					String name = entry.getName();
					if(name.startsWith("classes") && name.endsWith(".dex") && name.indexOf('/')<0) {
						byte[] data;
						try(InputStream stream = zip.getInputStream(entry)){
							data = readAll(stream, entry.getSize());
						}
						// a dex container (version 041) holds several dex files one after the other
						for(int header = 0; header+0x70 <= data.length; ) {
							DexFile dex = new DexFile(data, header);
							if(!dex.isValid())
								break;
							dex.indexClasses(classes);
							int fileSize = dex.u4(header + 0x20);
							if(fileSize<=0 || dex.version()<41)
								break;
							header += fileSize;
						}
					}
				}
			}
		}

		private static byte[] readAll(InputStream stream, long size) throws IOException {
			ByteArrayOutputStream out = new ByteArrayOutputStream(size>0 && size<Integer.MAX_VALUE ? (int)size : 1<<16);
			byte[] buffer = new byte[1<<16];
			int n;
			while((n = stream.read(buffer))>0)
				out.write(buffer, 0, n);
			return out.toByteArray();
		}

		private static final Pattern ZIP_FILE = Pattern.compile("zip file \"([^\"]+)\"");

		/**
		 * The APKs of the class loader: by the resource classes.dex, which a dex class loader finds in each of its
		 * APKs, otherwise from the path list printed by the class loader.
		 */
		private static Set<String> apkFiles(ClassLoader loader) {
			Set<String> result = new LinkedHashSet<>();
			if(loader!=null) {
				try {
					// getResources also lists the parent loaders' files (e.g. the framework jars): leave them out
					result.addAll(dexContainers(loader));
					if(loader.getParent()!=null)
						result.removeAll(dexContainers(loader.getParent()));
				} catch (Throwable e) {
				}
				if(result.isEmpty()) {
					Matcher matcher = ZIP_FILE.matcher(String.valueOf(loader));
					while(matcher.find()) {
						if(new File(matcher.group(1)).isFile())
							result.add(matcher.group(1));
					}
				}
			}
			return result;
		}

		private static Set<String> dexContainers(ClassLoader loader) throws IOException {
			Set<String> result = new LinkedHashSet<>();
			Enumeration<URL> urls = loader.getResources("classes.dex");
			while(urls.hasMoreElements()) {
				String path = urls.nextElement().getPath();
				int idx = path.indexOf("!/");
				if(idx>0)
					path = path.substring(0, idx);
				if(path.startsWith("file:"))
					path = path.substring(5);
				path = URLDecoder.decode(path, "UTF-8");
				if(new File(path).isFile())
					result.add(path);
			}
			return result;
		}
	}

	/**
	 * Read access to a dex file (https://source.android.com/docs/core/runtime/dex-format).
	 */
	private static final class DexFile {
		private final byte[] data;
		private final int header;

		DexFile(byte[] data, int header) {
			this.data = data;
			this.header = header;
		}

		boolean isValid() {
			return data.length >= header + 0x70
					&& data[header]=='d' && data[header+1]=='e' && data[header+2]=='x' && data[header+3]=='\n'
					&& u4(header + 0x28)==0x12345678; // endian tag: little endian
		}

		int version() {
			return (data[header+4]-'0')*100 + (data[header+5]-'0')*10 + (data[header+6]-'0');
		}

		int u1(int offset) {
			return data[offset] & 0xff;
		}

		int u2(int offset) {
			return (data[offset] & 0xff) | (data[offset+1] & 0xff) << 8;
		}

		int u4(int offset) {
			return (data[offset] & 0xff) | (data[offset+1] & 0xff) << 8 | (data[offset+2] & 0xff) << 16 | (data[offset+3] & 0xff) << 24;
		}

		/** reads an uleb128 at position[0] and advances position[0] */
		int uleb128(int[] position) {
			int result = 0;
			int shift = 0;
			int b;
			do {
				b = data[position[0]++] & 0xff;
				result |= (b & 0x7f) << shift;
				shift += 7;
			}while((b & 0x80)!=0 && shift<35);
			return result;
		}

		String string(int index) {
			int[] position = {u4(u4(header + 0x3C) + index*4)};
			int length = uleb128(position);
			char[] chars = new char[length];
			int p = position[0];
			// modified UTF-8
			for (int i = 0; i < length; i++) {
				int a = data[p++] & 0xff;
				if(a<0x80) {
					chars[i] = (char)a;
				}else if((a & 0xe0)==0xc0) {
					int b = data[p++] & 0x3f;
					chars[i] = (char)(((a & 0x1f) << 6) | b);
				}else {
					int b = data[p++] & 0x3f;
					int c = data[p++] & 0x3f;
					chars[i] = (char)(((a & 0x0f) << 12) | (b << 6) | c);
				}
			}
			return new String(chars);
		}

		String type(int index) {
			return string(u4(u4(header + 0x44) + index*4));
		}

		String proto(int index) {
			int proto = u4(header + 0x4C) + index*12;
			StringBuilder signature = new StringBuilder("(");
			int parameters = u4(proto + 8);
			if(parameters!=0) {
				int size = u4(parameters);
				for (int i = 0; i < size; i++) {
					signature.append(type(u2(parameters + 4 + i*2)));
				}
			}
			return signature.append(')').append(type(u4(proto + 4))).toString();
		}

		void indexClasses(Map<String, DexClass> classes) {
			int count = u4(header + 0x60);
			int offset = u4(header + 0x64);
			for (int i = 0; i < count; i++) {
				int classDef = offset + i*32;
				String descriptor = type(u4(classDef));
				if(!classes.containsKey(descriptor))
					classes.put(descriptor, new DexClass(this, u4(classDef + 24)));
			}
		}

		List<MethodRef> methods(int classDataOffset, boolean direct) {
			if(classDataOffset==0)
				return Collections.emptyList();
			int[] position = {classDataOffset};
			int staticFields = uleb128(position);
			int instanceFields = uleb128(position);
			int directMethods = uleb128(position);
			int virtualMethods = uleb128(position);
			for (int i = 0, l = 2*(staticFields + instanceFields); i < l; i++) {
				uleb128(position);
			}
			List<MethodRef> result = new ArrayList<>();
			for(int list = 0; list<2; ++list) {
				int methodIndex = 0;
				int size = list==0 ? directMethods : virtualMethods;
				boolean wanted = (list==0)==direct;
				for (int i = 0; i < size; i++) {
					methodIndex += uleb128(position);
					uleb128(position); // access flags
					int codeOffset = uleb128(position);
					if(wanted) {
						int methodId = u4(header + 0x5C) + methodIndex*8;
						result.add(new MethodRef(string(u4(methodId + 4)), proto(u2(methodId + 2)), codeOffset));
					}
				}
				if(wanted)
					break;
			}
			return result;
		}

		private static final Set<String> BOXING_CLASSES = new LinkedHashSet<>(Arrays.asList(
				"Ljava/lang/Boolean;", "Ljava/lang/Byte;", "Ljava/lang/Character;", "Ljava/lang/Short;",
				"Ljava/lang/Integer;", "Ljava/lang/Long;", "Ljava/lang/Float;", "Ljava/lang/Double;", "Ljava/lang/Number;"));
		private static final Set<String> BOXING_METHODS = new LinkedHashSet<>(Arrays.asList(
				"valueOf", "booleanValue", "byteValue", "charValue", "shortValue", "intValue", "longValue", "floatValue", "doubleValue"));

		/**
		 * The one call of a method body, ignoring boxing, unboxing and Objects.requireNonNull.
		 * @return null if the body has no or several such calls, calls the class {@code ownDescriptor} (a bridge)
		 *         or contains unsupported instructions
		 */
		Call singleCall(int codeOffset, String ownDescriptor) {
			int insnsSize = u4(codeOffset + 12);
			int insns = codeOffset + 16;
			Call result = null;
			Call helper = null;
			int helperCount = 0;
			for(int pc = 0; pc < insnsSize; ) {
				int unit = u2(insns + pc*2);
				int opcode = unit & 0xff;
				int kind = 0;
				switch(opcode) {
				case 0x6e: case 0x74: kind = MethodHandleInfo.REF_invokeVirtual; break;
				case 0x6f: case 0x75: kind = MethodHandleInfo.REF_invokeSpecial; break; // invoke-super
				case 0x70: case 0x76: kind = MethodHandleInfo.REF_invokeSpecial; break; // invoke-direct
				case 0x71: case 0x77: kind = MethodHandleInfo.REF_invokeStatic; break;
				case 0x72: case 0x78: kind = MethodHandleInfo.REF_invokeInterface; break;
				case 0xfa: case 0xfb: case 0xfc: case 0xfd: return null; // invoke-polymorphic, invoke-custom
				default: break;
				}
				if(kind!=0) {
					int methodId = u4(header + 0x5C) + u2(insns + pc*2 + 2)*8;
					String classDescriptor = type(u2(methodId));
					String name = string(u4(methodId + 4));
					if(classDescriptor.equals(ownDescriptor)) {
						return null; // bridge to the functional method
					}else {
						String signature = proto(u2(methodId + 2));
						if(name.equals("<init>")) {
							kind = MethodHandleInfo.REF_newInvokeSpecial;
						}
						Call call = new Call(classDescriptor, name, signature, kind);
						if((BOXING_CLASSES.contains(classDescriptor) && BOXING_METHODS.contains(name))
								|| (classDescriptor.equals("Ljava/util/Objects;") && name.equals("requireNonNull"))) {
							helper = call;
							++helperCount;
						}else if(result==null) {
							result = call;
						}else {
							return null;
						}
					}
				}
				int width = width(unit, insns + pc*2);
				if(width<=0)
					return null;
				pc += width;
			}
			if(result==null && helperCount==1)
				result = helper; // method reference to a boxing method itself, e.g. Integer::valueOf
			return result;
		}

		/**
		 * The size of the instruction in 16 bit code units.
		 */
		private int width(int unit, int address) {
			int opcode = unit & 0xff;
			switch(opcode) {
			case 0x00:
				switch(unit) {
				case 0x0100: return u2(address + 2)*2 + 4; // packed-switch-payload
				case 0x0200: return u2(address + 2)*4 + 2; // sparse-switch-payload
				case 0x0300: { // fill-array-data-payload
					int elementWidth = u2(address + 2);
					long size = u4(address + 4) & 0xffffffffL;
					return (int)((size*elementWidth + 1)/2 + 4);
				}
				default: return 1; // nop
				}
			case 0x02: case 0x05: case 0x08: return 2; // move*/from16
			case 0x03: case 0x06: case 0x09: return 3; // move*/16
			case 0x13: case 0x15: case 0x16: case 0x19: return 2;
			case 0x14: case 0x17: return 3;
			case 0x18: return 5; // const-wide
			case 0x1a: return 2; // const-string
			case 0x1b: return 3; // const-string/jumbo
			case 0x1c: case 0x1f: case 0x20: case 0x22: case 0x23: return 2;
			case 0x24: case 0x25: case 0x26: return 3; // filled-new-array*, fill-array-data
			case 0x29: return 2; // goto/16
			case 0x2a: case 0x2b: case 0x2c: return 3; // goto/32, packed-switch, sparse-switch
			case 0xfa: case 0xfb: return 4; // invoke-polymorphic*
			case 0xfc: case 0xfd: return 3; // invoke-custom*
			case 0xfe: case 0xff: return 2; // const-method-handle, const-method-type
			default:
				if(opcode>=0x2d && opcode<=0x3d) return 2; // cmp*, if-*
				if(opcode>=0x44 && opcode<=0x6d) return 2; // aget/aput, iget/iput, sget/sput
				if((opcode>=0x6e && opcode<=0x72) || (opcode>=0x74 && opcode<=0x78)) return 3; // invoke-*
				if(opcode>=0x90 && opcode<=0xaf) return 2; // binop
				if(opcode>=0xd0 && opcode<=0xe2) return 2; // binop/lit16, binop/lit8
				return 1;
			}
		}
	}
}
