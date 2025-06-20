/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  
 *  File Name           :  Person.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>Person</code> is concrete class which represents the Person. Person
 * item class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>Person</code> class is used by EPG to get the Person class
 * properties. Methods that are provided are language of the Person class.
 * 
 */

public class Person extends Container {

	private String language = null;

	protected Person() {
		// For restricting creation of object outside this package.
	}

	protected Person(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetPerson(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns language of Person.
	 * 
	 * @return String that indicates language.
	 */
	public String getLanguage() {
		return this.language;
	}

	private static native int natGetPerson(HNDObjectLocator loc,
			Person personObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//