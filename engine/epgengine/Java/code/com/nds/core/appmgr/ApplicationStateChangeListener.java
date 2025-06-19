/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  ApplicationStateChangeListener.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Satisha  $$Date:   Jun 02 2009 15:32:58  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>ApplicationStateChangeListener</code> interface provides the
 * application with a listener for recieving notifications related to the state
 * change of the application
 *
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationStateChangeListener(
 *      ApplicationStateChangeListener)
 */
public interface ApplicationStateChangeListener {

	/**
	 * Notification that an state of the application is changed.
	 *
	 * @param appStateEvent
	 *            Application state change event object which contains
	 *            information about the applciation on which the state change
	 *            happened, previous state.
	 *
	 * @see ApplicationManager
	 */
	public void applicationStateChanged(
			ApplicationStateChangeEvent appStateEvent);
}