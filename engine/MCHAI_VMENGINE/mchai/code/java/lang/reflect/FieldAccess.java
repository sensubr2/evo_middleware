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
 *  File Name           :  FieldAccess.java                                     *
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Static Class to deal with Field meta information	    *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_JAVA_REFLECTION_START]//
package java.lang.reflect;

public class FieldAccess {

	public static Field[] getFields(Class c, boolean searchInSuperClass) {
		int ret = -1;
		Field[] fieldList = null;

		ret = natConstructFieldDetails(c, searchInSuperClass);
		if (ret > 0) {
			fieldList = new Field[ret];
			for (int i = 0; i < fieldList.length; i++) {
				fieldList[i] = new Field();
			}

			if (-1 == natFillFields(c, fieldList)) {
				for (int i = 0; i < fieldList.length; i++) {
					fieldList[i] = null;
				}
				fieldList = null;
			}
		} else {
			fieldList = new Field[0];
		}

		return fieldList;
	}

	public static Field getField(Class c, String name, boolean searchInSuperClass) throws NoSuchFieldException{
		int ret = -1;
		Field field = null;

		ret = natConstructFieldDetails(c, name.getBytes(), searchInSuperClass);
		if (ret > 0) {
			field = new Field();

			if (-1 == natFillField(c, field)) {
				field = null;
			}
		} else {
			throw new NoSuchFieldException("Field "+name+" Not found ");
		}

		return field;
	}

	private static native int natConstructFieldDetails(Class c,
			boolean searchInSuperClass);

	private static native int natConstructFieldDetails(Class c, byte[] name,
			boolean searchInSuperClass);

	private static native int natFillFields(Class c, Field[] fieldList);

	private static native int natFillField(Class c, Field field);
}
//[FEATURE_JAVA_REFLECTION_END]//