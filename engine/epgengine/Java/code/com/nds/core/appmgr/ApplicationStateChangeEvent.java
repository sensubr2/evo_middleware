/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr.ApplicationStateChangeEvent implementation
 *  File Name           :  ApplicationStateChangeEvent.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
 *
 ******************************************************************************/
package com.nds.core.appmgr;

/**
 * <code>ApplicationStateChangeEvent</code> interface provides the application
 * state changed event information.
 *
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationStateChangeListener(
 *      ApplicationStateChangeListener)
 */
public class ApplicationStateChangeEvent {
	private int handleID;

	private int previousState;

	private int currentState;

	/* Application constructor */
	protected ApplicationStateChangeEvent() {
		/* Default Constructor */
	}

	/* Application constructor */
	protected ApplicationStateChangeEvent(int handleID, int previousState,
			int currentState) {
		this.handleID = handleID;
		this.previousState = previousState;
		this.currentState = currentState;

	}

	/**
	 * Gets the Application for which the state change happended.
	 * <li> This method return null object if the state change event is for
	 * {@link ApplicationState#FAILED}</li>
	 *
	 * @return the application object
	 */
	public Application getApplication() {
		Application applicationObj = null;
		/* If the application state is FAILED then application handle is Illegal */
		if (this.handleID != Application.ILLEGAL_APPLICATION_HANDLE) {
			applicationObj = new Application(this.handleID);
		}
		return applicationObj;
	}

	/**
	 * Gets the Application previous state.
	 * <li> Note: If the application state change notifcation is for
	 * {@link ApplicationState#CREATED} then the previous state will be
	 * {@link ApplicationState#UNDEFINED}</li>
	 *
	 * @return Valid return values are from {@link ApplicationState}
	 */
	public int getPreviousState() {
		return previousState;
	}

	/**
	 * Gets the Application state.
	 * <li> Note: This method is same as {@link Application#getState()} </li>
	 *
	 * @return Valid return values are from {@link ApplicationState}
	 */
	public int getState() {
		return currentState;
	}
}
