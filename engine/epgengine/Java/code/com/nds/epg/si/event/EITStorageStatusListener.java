/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.si.event
 *  File Name           :  EITStorageStatusListener.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  
 *  
 *  
 *
 ******************************************************************************/
 
package com.nds.epg.si.event;

/**
 * <code>EITStorageStatusListener</code> provides an interface to the application to
 * recieve the notification from the Engine when the EIT storage completes. This listener
 * will be usefull only when the method initiateEITStorage of SIManager has been called.
 */
public interface EITStorageStatusListener{
	/**
	 * Can be used to check for success
	 */
	public static final int STATUS_SUCCESS = 0;

	/**
	 * Can be used to check for failure
	 */
	public static final int STATUS_FAILURE = -1;

	/**
	 * Callback method through which the Engine notifies the application once
	 * the EIT storage completes.
	 *
	 * @param status
	 *            --- will inform whether storage was a success or failure
	 */
	public void notifyEITStorageStatus(int status);
}