/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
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
 *  File Name           :  ApplicationPropertyChangeListener.java
 *  Author              :  Chandrasekar Ayyamperumal
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Chandrasekara  $$Date:Jan 12 2012 15:32:58  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>ApplicationPropertyChangeListener</code> interface provides the
 * application with a listener for recieving notifications related to the Property
 * change of the application
 *
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationPropertyChangeListener(
 *      ApplicationPropertyChangeListener)
 */
public interface ApplicationPropertyUpdateListener {

	/**
	 * Notification that an Property of the application is changed.
	 *
	 * @param appPropertyEvent
	 *            Application Property change event object which contains
	 *            information about the applciation on which the property change
	 *            happened.
	 *
	 * @see ApplicationManager
	 */
	public void applicationPropertyUpdated(
			ApplicationPropertyUpdateEvent appPropertyEvent);
}