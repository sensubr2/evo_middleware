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
 *  File Name           :  DeviceDiscoveryStatusListener.java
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
 * The <code>DeviceDiscoveryStatusListener</code> sends a device discovery
 * status update to EPG whenever Navigator notifies to Engine.
 * <code>DLNADeviceList </code> can be fetched when Application receives a
 * notification that Device discovery operation is complete.
 * </p>
 */

public interface DeviceDiscoveryStatusListener {

	/**
	 * Notification that will be received when a Device Discovery status is
	 * given by Navigator. This listener shall be added/removed through
	 * {@link DLNADeviceHandler#addDeviceDiscoveryStatusListener},
	 * {@link DLNADeviceHandler#removeDeviceDiscoveryStatusListener},
	 * 
	 * @param deviceDiscoveryStatus
	 *            Current status of the Device Discovery Operation.
	 */
	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus);

}
//[FEATURE_MEDIA_EXTENDER_END]//