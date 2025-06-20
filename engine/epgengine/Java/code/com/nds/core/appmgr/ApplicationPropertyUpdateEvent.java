/* ***************************************************************************
 *  Copyright (c) 2012-2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr.ApplicationPropertyUpdateEvent implementation
 *  File Name           :  ApplicationPropertyUpdateeEvent.java
 *  Author              :  Chandrasekara
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:chandrasekara  $$Date:  Jan 17 2012 15:16:36  $
 *
 ******************************************************************************/
package com.nds.core.appmgr;

/**
 * <code>ApplicationPropertyChangeEvent</code> interface provides the application
 * Property changed event information.
 *
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationPropertyChangeListener(
 *      ApplicationPropertyChangeListener)
 */
public class ApplicationPropertyUpdateEvent {

	private int handleID;

	private int propertyType;

	/* Application constructor */
	protected ApplicationPropertyUpdateEvent() {
		/* Default Constructor */
	}

	/* Application constructor */
	protected ApplicationPropertyUpdateEvent (int handleID, int propertyType){
		this.handleID = handleID;
		this.propertyType = propertyType;
	}

	/**
	 * Gets the Application for which the Property Update happended.
	 * This method return application object based on the handleId
	 *
	 * @return the application object
	 */
	public Application getApplication() {
		Application applicationObj = null;
		if (this.handleID != Application.ILLEGAL_APPLICATION_HANDLE) {
			applicationObj = new Application(this.handleID);
		}
		return applicationObj;
	}


	/**
	 * Gets the Application property type.
	 * <li> Note: This method return property type
	 * {@link ApplicationProperty#PROPERTY_BOUNDS}</li>
	 *
	 * @see com.nds.core.appmgr.Application to get property value
	 * @return Valid return values are from {@link ApplicationProperty}
	 */
    public int getUpdatedPropertyType() {
    	return propertyType;
    }
}

