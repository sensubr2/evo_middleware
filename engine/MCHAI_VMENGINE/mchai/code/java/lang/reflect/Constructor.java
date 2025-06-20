/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  java.lang.reflect									*
 *  File Name           :  Constructor.java                                     *
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with constructor meta information	    *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package java.lang.reflect;

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>Constructor</code> provides information about, and access to, a single
 * constructor for a class.
 */
public final class Constructor implements Member {
//[FEATURE_JAVA_REFLECTION_START]//
	private Class[] parameterTypes;

	private Class[] exceptionTypes;

	private Class clazz;

	private Constructor root;

	private int slot;

	private int modifiers;

	private int parameterHash;
//[FEATURE_JAVA_REFLECTION_END]//
	
	/**
	 * Package-private constructor used by MethodAccess to enable instantiation
	 * of these objects in Java code from the java.lang package via
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	Constructor(Class declaringClass, Class[] paramTypes,
			Class[] checkedException, int parameterHash, int modifiers, int slot) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			this.clazz = declaringClass;
			this.parameterTypes = paramTypes;
			this.exceptionTypes = checkedException;
			this.parameterHash = parameterHash;
			this.modifiers = modifiers;
			this.slot = slot;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Package-private routine (exposed to java.lang.Class via ReflectAccess)
	 * which returns a copy of this Constructor. The copy's "root" field points
	 * to this Constructor.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	Constructor copy() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			// This routine enables sharing of ConstructorAccessor objects
			// among Constructor objects which refer to the same underlying
			// method in the VM. (All of this contortion is only necessary
			// because of the "accessibility" bit in AccessibleObject,
			// which implicitly requires that new java.lang.reflect
			// objects be fabricated for each reflective call on Class
			// objects.)
			Constructor res = new Constructor(clazz, parameterTypes,
					exceptionTypes, parameterHash, modifiers, slot);
			res.root = this;
	
			return res;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the <code>Class</code> object representing the class that
	 * declares the constructor represented by this <code>Constructor</code>
	 * object.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class getDeclaringClass() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return clazz;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the name of this constructor, as a string. This is always the
	 * same as the simple name of the constructor's declaring class.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public String getName() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return getDeclaringClass().getName();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the Java language modifiers for the constructor represented by
	 * this <code>Constructor</code> object, as an integer. The
	 * <code>Modifier</code> class should be used to decode the modifiers.
	 * 
	 * @see Modifier
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int getModifiers() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return modifiers;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array of <code>Class</code> objects that represent the
	 * formal parameter types, in declaration order, of the constructor
	 * represented by this <code>Constructor</code> object. Returns an array
	 * of length 0 if the underlying constructor takes no parameters.
	 * 
	 * @return the parameter types for the constructor this object represents
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class[] getParameterTypes() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return Method.copy(parameterTypes);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array of <code>Class</code> objects that represent the types
	 * of of exceptions declared to be thrown by the underlying constructor
	 * represented by this <code>Constructor</code> object. Returns an array
	 * of length 0 if the constructor declares no exceptions in its
	 * <code>throws</code> clause.
	 * 
	 * @return the exception types declared as being thrown by the constructor
	 *         this object represents
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class[] getExceptionTypes() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return Method.copy(exceptionTypes);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Compares this <code>Constructor</code> against the specified object.
	 * Returns true if the objects are the same. Two <code>Constructor</code>
	 * objects are the same if they were declared by the same class and have the
	 * same formal parameter types.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public boolean equals(Object obj) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (obj != null && obj instanceof Constructor) {
			Constructor other = (Constructor) obj;
			if (getDeclaringClass() == other.getDeclaringClass()) {
				/* Avoid unnecessary cloning */
				Class[] params1 = parameterTypes;
				Class[] params2 = other.parameterTypes;
				if (params1.length == params2.length) {
					for (int i = 0; i < params1.length; i++) {
						if (params1[i] != params2[i])
							return false;
					}
					return true;
				}
			}
		}
//[FEATURE_JAVA_REFLECTION_END]//
		return false;
	}

	/**
	 * Returns a hashcode for this <code>Constructor</code>. The hashcode is
	 * the same as the hashcode for the underlying constructor's declaring class
	 * name.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int hashCode() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return getDeclaringClass().getName().hashCode();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a string describing this <code>Constructor</code>. The string
	 * is formatted as the constructor access modifiers, if any, followed by the
	 * fully-qualified name of the declaring class, followed by a parenthesized,
	 * comma-separated list of the constructor's formal parameter types. For
	 * example:
	 * 
	 * <pre>
	 *      public java.util.Hashtable(int)
	 * </pre>
	 * 
	 * <p>
	 * The only possible modifiers for constructors are the access modifiers
	 * <tt>public</tt>, <tt>protected</tt> or <tt>private</tt>. Only one
	 * of these may appear, or none if the constructor has default (package)
	 * access.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public String toString() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			try {
			StringBuffer sb = new StringBuffer();
			int mod = getModifiers();
			if (mod != 0) {
				sb.append(Modifier.toString(mod) + " ");
			}
			// sb.append(Field.getTypeName(getDeclaringClass()));
			sb.append(getDeclaringClass());
			sb.append("(");
			Class[] params = parameterTypes; // avoid clone
			if (null != params) {
				for (int j = 0; j < params.length; j++) {
					// sb.append(Field.getTypeName(params[j]));
					sb.append(params[j]);
					if (j < (params.length - 1))
						sb.append(",");
				}
			} else {
				sb.append(params);
			}
			sb.append(")");
			Class[] exceptions = exceptionTypes; // avoid clone
			if (null != exceptions) {
				if (exceptions.length > 0) {
					sb.append(" throws ");
					for (int k = 0; k < exceptions.length; k++) {
						sb.append(exceptions[k].getName());
						if (k < (exceptions.length - 1))
							sb.append(",");
					}
				}
			}
			return sb.toString();
		} catch (Exception e) {
			return "<" + e + ">";
		}
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Uses the constructor represented by this <code>Constructor</code>
	 * object to create and initialize a new instance of the constructor's
	 * declaring class, with the specified initialization parameters. Individual
	 * parameters are automatically unwrapped to match primitive formal
	 * parameters, and both primitive and reference parameters are subject to
	 * method invocation conversions as necessary.
	 * 
	 * <p>
	 * If the number of formal parameters required by the underlying constructor
	 * is 0, the supplied <code>initargs</code> array may be of length 0 or
	 * null.
	 * 
	 * <p>
	 * If the required access and argument checks succeed and the instantiation
	 * will proceed, the constructor's declaring class is initialized if it has
	 * not already been initialized.
	 * 
	 * <p>
	 * If the constructor completes normally, returns the newly created and
	 * initialized instance.
	 * 
	 * @param initargs
	 *            array of objects to be passed as arguments to the constructor
	 *            call; values of primitive types are wrapped in a wrapper
	 *            object of the appropriate type (e.g. a <tt>float</tt> in a
	 *            {@link java.lang.Float Float})
	 * 
	 * @return a new object created by calling the constructor this object
	 *         represents
	 * 
	 * @exception IllegalAccessException
	 *                if this <code>Constructor</code> object enforces Java
	 *                language access control and the underlying constructor is
	 *                inaccessible.
	 * @exception InstantiationException
	 *                if the class that declares the underlying constructor
	 *                represents an abstract class.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Object newInstance(Object[] initargs) throws InstantiationException,
			IllegalAccessException {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			Object[] oarr = { null };
	
			try {
				checkInit(clazz);
				newInstance(clazz, initargs, oarr);
				if (oarr[0] == null) {
					throw new InstantiationException();
				}
			} catch (IllegalArgumentException e) {
				throw new IllegalAccessException();
			}
	
			return oarr[0];
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 * @return internal slot
	 */
	int getSlot() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return slot;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}
	
//[FEATURE_JAVA_REFLECTION_START]//
	/**
	 * Native method to initialize the class first, if necessary
	 */
	private native void checkInit(Class clsid);

	/**
	 * Native method to allocate instance and call the default initializer
	 */
	private native void newInstance(Class clsid, Object[] initargs,
			Object[] oarr);
//[FEATURE_JAVA_REFLECTION_END]//
}
