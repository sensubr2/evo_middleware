/*
 (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

 The contents of this software are proprietary and confidential to
 the Hewlett-Packard Company. Use of this information is to be in
 accordance with the terms of the license agreement you entered
 into with Hewlett-Packard. Individuals having access to this
 software are responsible for maintaining the confidentiality of
 the content and for keeping the software secure when not in use.
 Transfer to any party is strictly forbidden other than as expressly
 permitted in writing by Hewlett-Packard Company.  Unauthorized
 transfer to or possession by any unauthorized party may be a
 criminal offense.

 HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
 INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
 SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
 OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

 HEWLETT-PACKARD COMPANY
 3000 Hanover St.
 Palo Alto, CA  94304
 */

package java.lang;

import java.io.ByteArrayInputStream;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
//[FEATURE_JAVA_REFLECTION_START]//
import java.lang.reflect.MethodAccess;
import java.lang.reflect.FieldAccess;
//[FEATURE_JAVA_REFLECTION_END]//
import com.nds.core.FeatureNotSupportedException;


/**
 *
 * Instances of the class Class represent classes and interfaces in a running
 * Java application.
 *
 */

/*
 * Note: Dynamic class loading forName (), getName () and
 *       getResourceAsStream are only supported only if CLDC
 *       is enabled.
 */

public final class Class extends Object {
	/* Same mapping as native */
	private static final int OBJECT_TYPE_VOID = 0;

	private static final int OBJECT_TYPE_BYTE = 1;

	private static final int OBJECT_TYPE_CHARACTER = 2;

	private static final int OBJECT_TYPE_BOOLEAN = 3;

	private static final int OBJECT_TYPE_SHORT = 4;

	private static final int OBJECT_TYPE_INTEGER = 5;

	private static final int OBJECT_TYPE_LONG = 6;

	private static final int OBJECT_TYPE_FLOAT = 7;

	private static final int OBJECT_TYPE_DOUBLE = 8;

	private static final int OBJECT_TYPE_OBJECT = 9;

	private int clsid;

	private int type; // This is used to indicate which type of class, e.g.

	// Object or primitive (int, boolean etc).
	/* Below two integer will be used only incase of arrays */
	private int baseTypeClsId;

	private int dim;

	/* Useful routine when names are not enabled - return the ClassID */
	/* of the supplied object */
	static native int getClsId(Object obj);

	private static final int PROBE_INTERFACE = 0;

	private static final int PROBE_ARRAY = 1;

	private static native boolean canAssign(int from, int to);

	private static native boolean probeClass(int clsid, int probe_type);

	private static native Class findClass(byte[] name);

	private native byte[] get_resource(byte[] name);

	private static native String getClsName(int clsid);

	/**
	 * Native method to allocate instance and call the default initializer
	 */
	private static native void newInstance(int clsid, Object[] oarr);

	/**
	 * Native method to initialize the class first, if necessary
	 */
	private static native void checkInit(int clsid);

//[FEATURE_JAVA_REFLECTION_START]//
	/**
	 * @see Class#getComponentType for more information
	 */
	private native Class natGetComponentType();
//[FEATURE_JAVA_REFLECTION_END]//

	private Class() {
	}

	private Class(Object obj) {
		clsid = getClsId(obj);
	}

	/**
	 * Returns the <code>Class</code> representing the component type of an
	 * array. If this class does not represent an array class this method
	 * returns null.
	 *
	 * @return the <code>Class</code> representing the component type of this
	 *         class if this class is an array
	 */
	public Class getComponentType() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return natGetComponentType ();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	public static Class forName(String className) throws ClassNotFoundException {
		Class c;

		className = className.replace('.', '/');

		c = findClass(className.getBytes());

		if (c == null) {
			throw new ClassNotFoundException();
		}

		checkInit(c.clsid);

		c.type = Class.OBJECT_TYPE_OBJECT;

		return c;
	}

	public boolean equals(Object obj) {
		boolean ret = false;

		if (obj instanceof Class) {
			if (-1 == ((Class) obj).clsid) { // Considering primitive data
												// types
				ret = (((Class) obj).type == type);
			} else {
				ret = (((Class) obj).clsid == clsid);
			}
		}

		return ret;
	}

	static Class getPrimitiveClass(String name) {
		Class c = new Class();
		c.clsid = -1;
		if (name.trim().equals("byte")) {
			c.type = OBJECT_TYPE_BYTE;
		} else if (name.trim().equals("boolean")) {
			c.type = OBJECT_TYPE_BOOLEAN;
		} else if (name.trim().equals("char")) {
			c.type = OBJECT_TYPE_CHARACTER;
		} else if (name.trim().equals("int")) {
			c.type = OBJECT_TYPE_INTEGER;
		} else if (name.trim().equals("short")) {
			c.type = OBJECT_TYPE_SHORT;
		} else if (name.trim().equals("long")) {
			c.type = OBJECT_TYPE_LONG;
		}

		return c;
	}

	/**
	 * Returns the simple name of the underlying class as given in the source code.
	 * The simple name of an java.lang.Integer object will be just Integer.
	 *
	 * @return the simple name of the underlying class
	 * [Note] The valid name will only be returned is NAME_TREES is enabled
	 */
	public String getSimpleName() {
		String nm = getName();
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			if (nm != null) {
				nm = nm.substring(nm.lastIndexOf('.')+1, nm.length());
			}
		}

		return nm;
	}

	/**
	 * Returns the name of the entity (class, interface, array class,
	 * primitive type, or void) represented by this Class object, as a String.
	 * If this class object represents a primitive type or void, then the
	 * name returned is a String equal to the Java language keyword
	 * corresponding to the primitive type or void.
	 * If this class object represents a class of arrays, then the internal
	 * form of the name consists of the name of the element type preceded
	 * by one or more '[' characters representing the depth of the array nesting.
	 * The encoding of element type names is as follows:
	 * <P>
	 * <pre> <b>Element Type </b>	   <b> Encoding</b>
	 * boolean       		Z
	 * byte          		B
	 * char          		C
	 * short         		S
	 * int           		I
	 * long          		J
	 * class/interface  	L<i>classname;</i>
	 * </pre>
	 * </p>
	 * <p>
	 * <pre>
	 * Examples:
	 *  new String().getClass().getName()
	 *   returns "java.lang.String"
	 *  Byte.TYPE.getName()
	 *   returns "byte"
	 *  (new Object[3]).getClass().getName()
	 *   returns "[Ljava.lang.Object;"
	 * </pre>
	 *
	 * @return the name of the class or interface represented by this object.
	 * [Note] The valid name will only be returned is NAME_TREES is enabled
	 */
	public String getName() {
		String nm = null;
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			nm = getClsName(clsid);
			if (nm == null) {
				nm = Integer.toString(clsid);
			} else {
				nm = nm.replace('/', '.');
			}
		} else {
			switch (type) {
			case Class.OBJECT_TYPE_BYTE:
				nm = "byte";
				break;
			case Class.OBJECT_TYPE_BOOLEAN:
				nm = "boolean";
				break;
			case Class.OBJECT_TYPE_CHARACTER:
				nm = "char";
				break;
			case Class.OBJECT_TYPE_INTEGER:
				nm = "int";
				break;
			case Class.OBJECT_TYPE_SHORT:
				nm = "short";
				break;
			case Class.OBJECT_TYPE_LONG:
				nm = "long";
				break;
			}
		}

		return nm;
	}

	public boolean isArray() {
		boolean isArr = false;
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			isArr = probeClass(clsid, PROBE_ARRAY);
		}
		return isArr;
	}
	
	/**
	 * Determines if the class or interface represented by this Class object is
	 * either the same as, or is a superclass or superinterface of, the class or
	 * interface represented by the specified Class parameter. It returns
	 * <code>true</code> if so; otherwise it returns <code>false</code>. If
	 * this Class object represents a primitive type, this method returns
	 * <code>true</code> if the specified Class parameter is exactly this
	 * Class object; otherwise it returns <code>false</code>.
	 * <p>
	 * Specifically, this method tests whether the type represented by the
	 * specified Class parameter can be converted to the type represented by
	 * this Class object via an identity conversion or via a widening reference
	 * conversion.
	 * </p>
	 * 
	 * @param cls
	 *            the Class object to be checked
	 * @return the boolean value indicating whether objects of the type cls can
	 *         be assigned to objects of this class throws NullPointerException
	 *         if the specified Class parameter is null.
	 */

	public boolean isAssignableFrom(Class cls) {
		boolean isAssignable = false;
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			isAssignable = canAssign(cls.clsid, clsid);
		} else {
			isAssignable = (this.type == cls.type);
		}
		return isAssignable;
	}
	
	/**
	 * Determines if the specified Object is assignment-compatible with the
	 * object represented by this Class. This method is the dynamic equivalent
	 * of the Java language instanceof operator. The method returns
	 * <code>true</code> if the specified <code>Object</code> argument is
	 * non-null and can be cast to the reference type represented by this Class
	 * <code>object</code> without raising a ClassCastException. It returns
	 * <code>false</code> otherwise.
	 * 
	 * @param <code>obj</code> the object to check
	 * @return <code>true</code> if <code>obj</code> is an instance of this
	 *         class
	 */
	public boolean isInstance(Object obj) {
		boolean isAssignable = false;
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			isAssignable = canAssign(getClsId(obj), clsid);
		}
		return isAssignable;
	}
	
	/**
	 * Determines if the specified Class object represents an interface type.
	 * 
	 * @return <code>true</code> if this object represents an interface;
	 *         <code>false</code> otherwise.
	 */
	public boolean isInterface() {
		boolean isItrF = false;
		if (this.type == Class.OBJECT_TYPE_OBJECT) {
			isItrF = probeClass(clsid, PROBE_INTERFACE);
		}
		return isItrF;
	}
	
	/**
	 * Creates a new instance of the class represented by this
	 * <code>Class</code> object. The class is instantiated as if by a
	 * <code>new</code> expression with an empty argument list. The class is
	 * initialized if it has not already been initialized.
	 * 
	 * @return a newly allocated instance of the class represented by this
	 *         object.
	 * @throws InstantiationException
	 *             if this <code>Class</code> represents an abstract class, an
	 *             interface, an array class, a primitive type, or void; or if
	 *             the class has no nullary constructor; or if the instantiation
	 *             fails for some other reason.
	 * @throws IllegalAccessException
	 *             if the class or its nullary constructor is not accessible.
	 */
	public Object newInstance() throws InstantiationException,
			IllegalAccessException {
		Object[] oarr = { null };

		try {
			newInstance(clsid, oarr);
			if (oarr[0] == null) {
				throw new InstantiationException();
			}
		} catch (IllegalArgumentException e) {
			System.out.println("Caught IllegalArgumentException in "
					+ "initializer! Throwing IllegalAccessException.");
			throw new IllegalAccessException();
		}

		return oarr[0];
	}

	/**
	 * Converts the object to a string. The string representation is the string
	 * "class" or "interface", followed by a space, and then by the fully
	 * qualified name of the class in the format returned by getName. If this
	 * Class object represents a primitive type, this method returns the name
	 * of the primitive type. If this Class object represents void this
	 * method returns "void".
	 *
	 * @return a string representation of this class object.
	 */
	public String toString() {
		String str = "";
		switch (type) {
		case OBJECT_TYPE_VOID:
			str = "void";
			break;
		case OBJECT_TYPE_BYTE:
			str = "byte";
			break;
		case OBJECT_TYPE_BOOLEAN:
			str = "boolean";
			break;
		case OBJECT_TYPE_CHARACTER:
			str = "char";
			break;
		case OBJECT_TYPE_INTEGER:
			str = "int";
			break;
		case Class.OBJECT_TYPE_SHORT:
			str = "short";
			break;
		case Class.OBJECT_TYPE_LONG:
			str = "long";
			break;
		case OBJECT_TYPE_OBJECT:
			str = (isInterface() ? "interface " : "class ") + getName();
			break;
		}
		return str;
	}
	
	/**
	 * <p>
	 * Finds a resource with a given name. This method returns null if no
	 * resource with this name is found. The rules for searching resources
	 * associated with a given class are implemented by the defining class
	 * loader of the class.
	 * </p>
	 * <p>
	 * This method delegates the call to its class loader, after making these
	 * changes to the resource name: if the resource name starts with "/", it is
	 * unchanged; otherwise, the package name is prepended to the resource name
	 * after converting "." to "/". If this object was loaded by the bootstrap
	 * loader, the call is delegated to
	 * <code>ClassLoader.getSystemResourceAsStream</code>.
	 * </p>
	 * 
	 * @param name
	 *            name of the desired resource
	 * @return a <code>java.io.InputStream</code> object.
	 * @throws NullPointerException
	 *             if name is null.
	 */
	public java.io.InputStream getResourceAsStream(String name) {

		byte data[];

		if (name == null) {
			throw new NullPointerException();
		}
		if (name.length() == 0) {
			return null;
		}
		if (name.charAt(0) == '/') {
			name = name.substring(1);
		} else {
			String class_name = getName();
			if (class_name != null) {
				int index_slash = class_name.lastIndexOf('/');
				if (index_slash > 0) {
					name = class_name.substring(0, index_slash + 1) + name;
				}
			}
		}

		data = get_resource(name.getBytes());
		if (data != null) {
			return new ByteArrayInputStream(data);
		}
		return null;
	}

	/**
     * Returns an array of <code>Method</code> objects reflecting all the
     * methods declared by the class or interface represented by this
     * <code>Class</code> object. This includes public, protected, default
     * (package) access, and private methods, but excludes inherited methods.
     * The elements in the array returned are not sorted and are not in any
     * particular order.  This method returns an array of length 0 if the class
     * or interface declares no methods, or if this <code>Class</code> object
     * represents a primitive type, an array class, or void.  The class
     * initialization method <code>&lt;clinit&gt;</code> is not included in the
     * returned array. If the class declares multiple public member methods
     * with the same parameter types, they are all included in the returned
     * array.
     *
     * @return    the array of <code>Method</code> objects representing all the
     * declared methods of this class
     * @see       java.lang.reflect.Method
     * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
     */
	public Method[] getDeclaredMethods() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getMethods(this, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
     * Returns an array containing <code>Method</code> objects reflecting all
     * the public <em>member</em> methods of the class or interface represented
     * by this <code>Class</code> object, including those declared by the class
     * or interface and and those inherited from superclasses and
     * superinterfaces.  The elements in the array returned are not sorted and
     * are not in any particular order.  This method returns an array of length
     * 0 if this <code>Class</code> object represents a class or interface that
     * has no public member methods, or if this <code>Class</code> object
     * represents an array class, primitive type, or void.
     *
     * <p> The class initialization method <code>&lt;clinit&gt;</code> is not
     * included in the returned array. If the class declares multiple public
     * member methods with the same parameter types, they are all included in
     * the returned array.
     *
     * @return the array of <code>Method</code> objects representing the
     * public methods of this class
     * @see       java.lang.reflect.Method
     * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
     */
	public Method[] getMethods() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getMethods(this, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
     * Returns a <code>Method</code> object that reflects the specified
     * declared method of the class or interface represented by this
     * <code>Class</code> object. The <code>name</code> parameter is a
     * <code>String</code> that specifies the simple name of the desired
     * method, and the <code>parameterTypes</code> parameter is an array of
     * <code>Class</code> objects that identify the method's formal parameter
     * types, in declared order.  If more than one method with the same
     * parameter types is declared in a class, and one of these methods has a
     * return type that is more specific than any of the others, that method is
     * returned; otherwise one of the methods is chosen arbitrarily.  If the
     * name is "&lt;init&gt;"or "&lt;clinit&gt;" a <code>NoSuchMethodException</code>
     * is raised.
     *
     * @param name the name of the method
     * @param parameterTypes the parameter array
     * @return    the <code>Method</code> object for the method of this class
     * matching the specified name and parameters
     * @exception NoSuchMethodException if a matching method is not found.
     * @see       java.lang.reflect.Method
     * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
     */
	public Method getDeclaredMethod(String name, Class[] parameterTypes)
			throws NoSuchMethodException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getMethod(this, name, parameterTypes, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
     * Returns a <code>Method</code> object that reflects the specified public
     * member method of the class or interface represented by this
     * <code>Class</code> object. The <code>name</code> parameter is a
     * <code>String</code> specifying the simple name the desired method. The
     * <code>parameterTypes</code> parameter is an array of <code>Class</code>
     * objects that identify the method's formal parameter types, in declared
     * order. If <code>parameterTypes</code> is <code>null</code>, it is
     * treated as if it were an empty array.
     *
     * <p> If the <code>name</code> is "&lt;init&gt;"or "&lt;clinit&gt;" a
     * <code>NoSuchMethodException</code> is raised. Otherwise, the method to
     * be reflected is determined by the algorithm that follows.  Let C be the
     * class represented by this object:
     * <OL>
     * <LI> C is searched for any <I>matching methods</I>. If no matching
     * 	    method is found, the algorithm of step 1 is invoked recursively on
     * 	    the superclass of C.</LI>
     * <LI> If no method was found in step 1 above, the superinterfaces of C
     *      are searched for a matching method. If any such method is found, it
     *      is reflected.</LI>
     * </OL>
     *
     * To find a matching method in a class C:&nbsp; If C declares exactly one
     * public method with the specified name and exactly the same formal
     * parameter types, that is the method reflected. If more than one such
     * method is found in C, and one of these methods has a return type that is
     * more specific than any of the others, that method is reflected;
     * otherwise one of the methods is chosen arbitrarily.
     *
     * @param name the name of the method
     * @param parameterTypes the list of parameters
     * @return the <code>Method</code> object that matches the specified
     * <code>name</code> and <code>parameterTypes</code>
     * @exception NoSuchMethodException if a matching method is not found
     *            or if the name is "&lt;init&gt;"or "&lt;clinit&gt;".
     * @see       java.lang.reflect.Method
     * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
     */
	public Method getMethod(String name, Class[] parameterTypes)
			throws NoSuchMethodException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getMethod(this, name, parameterTypes, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	public Class copy() {
		Class c = new Class();

		c.clsid = clsid;
		c.type = type;
		c.baseTypeClsId = baseTypeClsId;
		c.dim = dim;

		return c;
	}

	/**
	 * Returns a <code>Constructor</code> object that reflects the specified
	 * constructor of the class or interface represented by this
	 * <code>Class</code> object. The <code>parameterTypes</code> parameter
	 * is an array of <code>Class</code> objects that identify the
	 * constructor's formal parameter types, in declared order.
	 *
	 * @param parameterTypes
	 *            the parameter array
	 * @return The <code>Method</code> object for the constructor with the
	 *         specified parameter list
	 * @exception NoSuchMethodException
	 *                if a matching method is not found.
	 * @see java.lang.reflect.Constructor
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Constructor getDeclaredConstructor(Class[] parameterTypes)
			throws NoSuchMethodException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getConstructor(this, parameterTypes, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a <code>Constructor</code> object that reflects the specified
	 * public constructor of the class represented by this <code>Class</code>
	 * object. The <code>parameterTypes</code> parameter is an array of
	 * <code>Class</code> objects that identify the constructor's formal
	 * parameter types, in declared order.
	 *
	 * <p>
	 * The constructor to reflect is the public constructor of the class
	 * represented by this <code>Class</code> object whose formal parameter
	 * types match those specified by <code>parameterTypes</code>.
	 *
	 * @param parameterTypes
	 *            the parameter array
	 * @return the <code>Method</code> object of the public constructor that
	 *         matches the specified <code>parameterTypes</code>
	 * @exception NoSuchMethodException
	 *                if a matching method is not found.
	 * @see java.lang.reflect.Constructor
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Constructor getConstructor(Class[] parameterTypes)
			throws NoSuchMethodException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getConstructor(this, parameterTypes, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array containing <code>Constructor</code> objects reflecting
	 * all the public constructors of the class represented by this
	 * <code>Class</code> object. An array of length 0 is returned if the
	 * class has no public constructors, or if the class is an array class, or
	 * if the class reflects a primitive type or void.
	 *
	 * @return the array containing <code>Method</code> objects for all the
	 *         declared public constructors of this class matches the specified
	 *         <code>parameterTypes</code>
	 * @see java.lang.reflect.Constructor
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Constructor[] getConstructors() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getConstructors(this, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array of <code>Constructor</code> objects reflecting all the
	 * constructors declared by the class represented by this <code>Class</code>
	 * object. These are public, protected, default (package) access, and
	 * private constructors. The elements in the array returned are not sorted
	 * and are not in any particular order. If the class has a default
	 * constructor, it is included in the returned array. This method returns an
	 * array of length 0 if this <code>Class</code> object represents an
	 * interface, a primitive type, an array class, or void.
	 *
	 * @return the array of <code>Method</code> objects representing all the
	 *         declared constructors of this class
	 * @see java.lang.reflect.Constructor
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Constructor[] getDeclaredConstructors() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return MethodAccess.getConstructors(this, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array containing <code>Field</code> objects reflecting all
	 * the accessible public fields of the class or interface represented by
	 * this <code>Class</code> object. The elements in the array returned are
	 * not sorted and are not in any particular order. This method returns an
	 * array of length 0 if the class or interface has no accessible public
	 * fields, or if it represents an array class, a primitive type, or void.
	 *
	 * <p>
	 * Specifically, if this <code>Class</code> object represents a class,
	 * this method returns the public fields of this class and of all its
	 * superclasses. If this <code>Class</code> object represents an
	 * interface, this method returns the fields of this interface and of all
	 * its superinterfaces.
	 *
	 * @return the array of <code>Field</code> objects representing the public
	 *         fields
	 * @see java.lang.reflect.Field
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Field[] getFields() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return FieldAccess.getFields(this, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array of <code>Field</code> objects reflecting all the
	 * fields declared by the class or interface represented by this
	 * <code>Class</code> object. This includes public, protected, default
	 * (package) access, and private fields, but excludes inherited fields. The
	 * elements in the array returned are not sorted and are not in any
	 * particular order. This method returns an array of length 0 if the class
	 * or interface declares no fields, or if this <code>Class</code> object
	 * represents a primitive type, an array class, or void.
	 *
	 * @return the array of <code>Field</code> objects representing all the
	 *         declared fields of this class
	 * @see java.lang.reflect.Field
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Field[] getDeclaredFields() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return FieldAccess.getFields(this, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a <code>Field</code> object that reflects the specified public
	 * member field of the class or interface represented by this
	 * <code>Class</code> object. The <code>name</code> parameter is a
	 * <code>String</code> specifying the simple name of the desired field.
	 *
	 * <p>
	 * The field to be reflected is determined by the algorithm that follows.
	 * Let Cls be the class represented by this object:
	 * <OL>
	 * <LI> If Cls declares a public field with the name specified, that is the
	 * field to be reflected.</LI>
	 * <LI> If no field was found in step 1 above, this algorithm is applied
	 * recursively to each direct superinterface of Cls. The direct
	 * superinterfaces are searched in the order they were declared.</LI>
	 * <LI> If no field was found in steps 1 and 2 above, and Cls has a superclass
	 * SuperCls, then this algorithm is invoked recursively upon SuperClas. If Cls has no
	 * superclass, then a <code>NoSuchFieldException</code> is thrown.</LI>
	 * </OL>
	 *
	 * @param name
	 *            the field name
	 * @return the <code>Field</code> object of this class specified by
	 *         <code>name</code>
	 * @exception NoSuchFieldException
	 *                if a field with the specified name is not found.
	 * @see java.lang.reflect.Field
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Field getField(String name) throws NoSuchFieldException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return FieldAccess.getField(this, name, true);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a <code>Field</code> object that reflects the specified
	 * declared field of the class or interface represented by this
	 * <code>Class</code> object. The <code>name</code> parameter is a
	 * <code>String</code> that specifies the simple name of the desired
	 * field. Note that this method will not reflect the <code>length</code>
	 * field of an array class.
	 *
	 * @param name
	 *            the name of the field
	 * @return the <code>Field</code> object for the specified field in this
	 *         class
	 * @exception NoSuchFieldException
	 *                if a field with the specified name is not found.
	 * @see java.lang.reflect.Field
	 * @exception FeatureNotSupportedException will be raised if java reflection
     * feature is not enabled.
	 */
	public Field getDeclaredField(String name) throws NoSuchFieldException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return FieldAccess.getField(this, name, false);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}
}
