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
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  
 *  File Name           :  DLNADeviceUpdateListener.java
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
 * The <code>DLNADeviceUpdateListener</code> sends a device update receipt to
 * Application whenever Navigatore notifies to Engine.
 * <code>DLNADeviceList </code> needs to be updated when Application receives a
 * device update notification.
 * </p>
 * This listener Object shall be used in the following methods
 * {@link DLNADeviceHandler#addDeviceUpdateListener},
 * {@link DLNADeviceHandler#removeDeviceUpdateListener}
 */

public interface DLNADeviceUpdateListener {

	/**
	 * Notification that will be received once a device will be added / removed
	 * or existing device is updated.
	 * 
	 * @param deviceUpdateEvent
	 *            Gives the details about Device Update.
	 */
	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent);

}
//[FEATURE_MEDIA_EXTENDER_END]//