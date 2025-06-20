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
 *  File Name           :  MethodAccess.java                                    *
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Static Class to deal with Method meta information	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_JAVA_REFLECTION_START]//
package java.lang.reflect;

import java.lang.NoSuchMethodException;

public final class MethodAccess {
	private static final byte CONSTRUCTOR = (byte) 0;

	private static final byte METHOD = (byte) 1;

	private MethodAccess() {
		// Empty constructor
	}

	public static Constructor[] getConstructors(Class c,
			boolean searchInSuperClass) {
		Constructor[] meths = null;

		meths = (Constructor[]) getMethodsInternal(CONSTRUCTOR, c,
				searchInSuperClass);
		if (meths == null) {
			meths = new Constructor[0];
		}
		
		return meths;
	}

	public static Constructor getConstructor(Class c, Class[] parameterTypes,
			boolean searchInSuperClass) throws NoSuchMethodException {
		Constructor meths = null;

		meths = (Constructor) getMethodInternal(CONSTRUCTOR, c, "",
				parameterTypes, searchInSuperClass);

		return meths;
	}

	public static Method[] getMethods(Class c, boolean searchInSuperClass) {
		Method[] meths = null;

		meths = (Method[]) getMethodsInternal(METHOD, c, searchInSuperClass);
		if (meths == null) {
			meths = new Method[0];
		}

		return meths;
	}

	public static Method getMethod(Class c, String name,
			Class[] parameterTypes, boolean searchInSuperClass)
			throws NoSuchMethodException {
		Method meths = null;

		meths = (Method) getMethodInternal(METHOD, c, name, parameterTypes,
				searchInSuperClass);

		return meths;
	}

	private static Member[] getMethodsInternal(byte methType, Class c,
			boolean searchInSuperClass) {
		InternalMethod[] temp = null;
		Member[] meths = null;
		int size = 0;
		int ele = 0;

		if (methType == METHOD) {
			size = natConstructMethodDetails(c, searchInSuperClass);
		} else if (methType == CONSTRUCTOR) {
			size = natConstructConstructorDetails(c, searchInSuperClass);
		}

		if (size > 0) {
			temp = new InternalMethod[size];
		}
		if (temp != null) {
			for (int i = 0; i < temp.length; i++) {
				temp[i] = new InternalMethod();
				ele = natGetNumberOfParameterOfMethod(i, c);
				if (ele > 0) {
					temp[i].parameterTypes = new Class[ele];
				}
				ele = natGetNumberOfexceptionOfMethod(i, c);
				if (ele > 0) {
					temp[i].exceptionTypes = new Class[ele];
				}
			}
		}

		if (-1 != natFillMethods(temp, c)) {
			if (methType == METHOD) {
				meths = new Method[temp.length];
			} else if (methType == CONSTRUCTOR) {
				meths = new Constructor[temp.length];
			}

			for (int i = 0; i < meths.length; i++) {
				if (methType == METHOD) {
					meths[i] = new Method(temp[i].root, temp[i].name,
							temp[i].parameterTypes, temp[i].returnType,
							temp[i].exceptionTypes, temp[i].parameterHash,
							temp[i].modifiers, temp[i].slot);
				} else if (methType == CONSTRUCTOR) {
					meths[i] = new Constructor(temp[i].root,
							temp[i].parameterTypes, temp[i].exceptionTypes,
							temp[i].parameterHash, temp[i].modifiers,
							temp[i].slot);
				}
			}
		}

		return meths;
	}

	private static Member getMethodInternal(byte methType, Class c,
			String name, Class[] parameterTypes, boolean searchInSuperClass)
			throws NoSuchMethodException {
		Member meths = null;
		InternalMethod myMethod = new InternalMethod();
		int ele = 0;
		int ret = 0;

		if (methType == METHOD) {
			ret = natConstructMethodDetails(c, name.getBytes(), parameterTypes,
					searchInSuperClass);
		} else if (methType == CONSTRUCTOR) {
			ret = natConstructConstructorDetails(c, parameterTypes,
					searchInSuperClass);
		}
		
		if (ret <= -1) {
			throw new NoSuchMethodException("".equals(name) ? "Constructor" : "Method "+name+" Not found ");
		}

		if (parameterTypes != null)
		{
			ele = parameterTypes.length;
		}
		if (ele > 0) {
			myMethod.parameterTypes = new Class[ele];
		}
		ele = natGetNumberOfexceptionOfMethod(0, c);
		if (ele > 0) {
			myMethod.exceptionTypes = new Class[ele];
		}
		if (-1 != natFillMethod(myMethod, c)) {
			if (methType == METHOD) {
				meths = new Method(myMethod.root, myMethod.name,
						myMethod.parameterTypes, myMethod.returnType,
						myMethod.exceptionTypes, myMethod.parameterHash,
						myMethod.modifiers, myMethod.slot);
			} else if (methType == CONSTRUCTOR) {
				meths = new Constructor(myMethod.root,
						myMethod.parameterTypes, myMethod.exceptionTypes,
						myMethod.parameterHash, myMethod.modifiers,
						myMethod.slot);
			}
		} else {
			throw new NoSuchMethodException("".equals(name) ? "Constructor" : "Method "+name+" Not found ");
		}

		return meths;
	}

	/* Native method call */
	private static native int natConstructMethodDetails(Class c,
			boolean searchInSuperClass);

	private static native int natConstructConstructorDetails(Class c,
			boolean searchInSuperClass);

	private static native int natGetNumberOfParameterOfMethod(int i, Class c);

	private static native int natGetNumberOfexceptionOfMethod(int i, Class c);

	private static native int natConstructMethodDetails(Class c, byte[] name,
			Object[] parameterTypes, boolean searchInSuperClass);

	private static native int natConstructConstructorDetails(Class c,
			Object[] parameterTypes, boolean searchInSuperClass);

	private static native int natFillMethod(InternalMethod meths, Class c);

	private static native int natFillMethods(InternalMethod[] meths, Class c);
}

class InternalMethod {
	Class[] parameterTypes;

	Class[] exceptionTypes;

	Class returnType;

	Class root;

	String name;

	int parameterHash;

	int slot;

	int modifiers;
}
//[FEATURE_JAVA_REFLECTION_END]//