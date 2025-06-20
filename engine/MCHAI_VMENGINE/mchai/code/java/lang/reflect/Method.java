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
 *  File Name           :  Method.java                                      	*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with method meta information	        *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package java.lang.reflect;

import com.nds.core.FeatureNotSupportedException;

/**
 * A <code>Method</code> provides information about, and access to, a single method
 * on a class or interface.  The reflected method may be a class method
 * or an instance method (including an abstract method).
 */
public final class Method implements Member {
//[FEATURE_JAVA_REFLECTION_START]//
	private Class[] parameterTypes;

	private Class[] exceptionTypes;

	private Class clazz;

	private Class returnType;

	private Method root;

	private String name;

	private int parameterHash;

	private int slot;

	// This is guaranteed to be interned by the VM in the 1.4
	// reflection implementation
	private int modifiers;

//[FEATURE_JAVA_REFLECTION_END]//

	Method(Class declaringClass, String name, Class[] paramTypes,
			Class returnType, Class[] checkedExceptions, int parameterHash,
			int modifiers, int slot) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			this.clazz = declaringClass;
			this.name = name;
			this.parameterTypes = paramTypes;
			this.returnType = returnType;
			this.exceptionTypes = checkedExceptions;
			this.parameterHash = parameterHash;
			this.modifiers = modifiers;
			this.slot = slot;
			this.root = this;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the Class object representing the class or interface that declares the method 
	 * represented by this Method object.
	 * @return an object representing the declaring class of the underlying member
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
	 * Returns the name of the method represented by this Method object, as a String.
	 * @return the simple name of the underlying member
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public String getName() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return name;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns the Java language modifiers for the method represented by this Method object, 
	 * as an integer. The Modifier class should be used to decode the modifiers.
	 * @return the Java language modifiers for the underlying member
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
	 * Returns a Class object that represents the formal return type of the method represented by this Method object.
	 * 
	 * @return the return type for the method this object represents
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class getReturnType() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return returnType;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns an array of <code>Class</code> objects that represent the
	 * formal parameter types, in declaration order, of the method represented
	 * by this <code>Method</code> object. Returns an array of length 0 if the
	 * underlying method takes no parameters.
	 * 
	 * @return the parameter types for the method this object represents
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class[] getParameterTypes() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return copy(parameterTypes);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Method not supported for our mchai VM restriction
	 * 
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Class[] getExceptionTypes() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return copy(exceptionTypes);
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Compares this <code>Method</code> against the specified object. Returns
	 * true if the objects are the same. Two <code>Methods</code> are the same
	 * if they were declared by the same class and have the same name and formal
	 * parameter types and return type.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public boolean equals(Object obj) {
//[FEATURE_JAVA_REFLECTION_START]//
		if (obj != null && obj instanceof Method) {
			Method other = (Method) obj;
			if ((getDeclaringClass() == other.getDeclaringClass())
					&& (getName() == other.getName())) {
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
	 * Returns a hashcode for this <code>Method</code>. The hashcode is
	 * computed as the exclusive-or of the hashcodes for the underlying method's
	 * declaring class name and the method's name.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public int hashCode() {
//[FEATURE_JAVA_REFLECTION_START]//
		if (true) {
			return getDeclaringClass().getName().hashCode() ^ getName().hashCode();
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}

	/**
	 * Returns a string describing this <code>Method</code>. The string is
	 * formatted as the method access modifiers, if any, followed by the method
	 * return type, followed by a space, followed by the class declaring the
	 * method, followed by a period, followed by the method name, followed by a
	 * parenthesized, comma-separated list of the method's formal parameter
	 * types. If the method throws checked exceptions, the parameter list is
	 * followed by a space, followed by the word throws followed by a
	 * comma-separated list of the thrown exception types. For example:
	 * 
	 * <pre>
	 *             public boolean java.lang.Object.equals(java.lang.Object)
	 * </pre>
	 * 
	 * <p>
	 * The access modifiers are placed in canonical order as specified by "The
	 * Java Language Specification". This is <tt>public</tt>,
	 * <tt>protected</tt> or <tt>private</tt> first, and then other
	 * modifiers in the following order: <tt>abstract</tt>, <tt>static</tt>,
	 * <tt>final</tt>, <tt>synchronized</tt> <tt>native</tt>.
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
			if (getReturnType() != null)
				sb.append(Field.getTypeName(getReturnType()) + " ");
			else
				sb.append(null + " ");
			if (getDeclaringClass() != null)
				sb.append(Field.getTypeName(getDeclaringClass()) + ".");
			else
				sb.append(null + ".");
			sb.append(getName() + "(");
			Class[] params = parameterTypes; // avoid clone
			if (params != null)
				for (int j = 0; j < params.length; j++) {
					sb.append(Field.getTypeName(params[j]));
					if (j < (params.length - 1))
						sb.append(",");
				}
			else
				sb.append("null");
			sb.append(")");
			Class[] exceptions = exceptionTypes; // avoid clone
			if (exceptions != null)
				if (exceptions.length > 0) {
					sb.append(" throws ");
					for (int k = 0; k < exceptions.length; k++) {
						sb.append(exceptions[k].getName());
						if (k < (exceptions.length - 1))
							sb.append(",");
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
	 * Invokes the underlying method represented by this <code>Method</code>
	 * object, on the specified object with the specified parameters. Individual
	 * parameters are automatically unwrapped to match primitive formal
	 * parameters, and both primitive and reference parameters are subject to
	 * method invocation conversions as necessary.
	 * 
	 * <p>
	 * If the underlying method is static, then the specified <code>obj</code>
	 * argument is ignored. It may be null.
	 * 
	 * <p>
	 * If the number of formal parameters required by the underlying method is
	 * 0, the supplied <code>args</code> array may be of length 0 or null.
	 * 
	 * <p>
	 * If the underlying method is static, the class that declared the method is
	 * initialized if it has not already been initialized.
	 * 
	 * <p>
	 * If the method completes normally, the value it returns is returned to the
	 * caller of invoke; if the value has a primitive type, it is first
	 * appropriately wrapped in an object. If the underlying method return type
	 * is void, the invocation returns null.
	 * 
	 * @param obj
	 *            the object the underlying method is invoked from
	 * @param args
	 *            the arguments used for the method call
	 * @return the result of dispatching the method represented by this object
	 *         on <code>obj</code> with parameters <code>args</code>
	 * 
	 * @exception IllegalArgumentException
	 *                if the method is an instance method and the specified
	 *                object argument is not an instance of the class or
	 *                interface declaring the underlying method (or of a
	 *                subclass or implementor thereof); if the number of actual
	 *                and formal parameters differ; if an unwrapping conversion
	 *                for primitive arguments fails; or if, after possible
	 *                unwrapping, a parameter value cannot be converted to the
	 *                corresponding formal parameter type by a method invocation
	 *                conversion.
	 * @exception FeatureNotSupportedException will be raised if java reflection 
     * feature is not enabled.
	 */
	public Object invoke(Object obj, Object[] args) throws IllegalArgumentException {
//[FEATURE_JAVA_REFLECTION_START]//
		/** 
		 * Don't be surprised, the actual code is implemented in VM (at byte code 
		 * interpreter level), Please don't add or remove anything without 
		 * consulting feature experts.
		 */
		if (true) {
			return null;
		} else
//[FEATURE_JAVA_REFLECTION_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_JAVA_REFLECTION);
		}
	}
	
//[FEATURE_JAVA_REFLECTION_START]//
	/*
	 * Avoid clone()
	 */
	static Class[] copy(Class[] in) {

		Class[] out = null;
		
		if(in != null)
		{
			int l = in.length;
			out = new Class[l];
			
			if (0==l){
				return in;
			}
			
			for (int i = 0; i < l; i++){
				out[i] = in[i];
			}
		}
		else
		{
			out = new Class[0]; /* for a method with no params */
		}
			return out;
		
	}
//[FEATURE_JAVA_REFLECTION_END]//
}
