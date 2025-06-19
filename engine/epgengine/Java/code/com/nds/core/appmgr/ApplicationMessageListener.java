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
 *  File Name           :  ApplicationMessageListener.java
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
 * <code>ApplicationMessageListener</code> interface provides the
 * application with a listener for recieving other application sent messages.
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationMessageListener(
 *      ApplicationMessageListener)
 */
public interface ApplicationMessageListener {

	/**
	 * Notification for message received.
	 *
	 * @param appMessage
	 *            Application message object.
	 *
	 * @see Application
	 */
	public void messageReceived(ApplicationMessage appMessage);
}