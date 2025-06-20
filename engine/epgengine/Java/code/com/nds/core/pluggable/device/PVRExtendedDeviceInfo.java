/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device
 *  File Name           :  PVRExtendedDeviceInfo.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   guruprasadj  $$Date:   Nov 28 2012 14:42:54  $
 *
 ******************************************************************************/

package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>PVRExtendedDeviceInfo.java</code> provides an interface to retrieve
 * extended information of the PVR device.
 * </p>
 * 
 */
public interface PVRExtendedDeviceInfo extends ExtendedDeviceInfo {
	/**
	 * Method to get Full disk size
	 * 
	 * @return full disk size (KB)<br>
	 *         Note: Full disk size should not be cached as Hard disks can be
	 *         plugged-in dynamically incase of DVRLite.
	 */
	public int getFullSize();

	/**
	 * Method to get Used disk size
	 * 
	 * @return used disk size (KB)
	 * 
	 */
	public int getUsedSize();

	/**
	 * Method to get Free disk size
	 * 
	 * @return free disk size (KB)
	 */
	public int getFreeSize();

	/**
	 * Method to get Estimated disk size of Booked programs. This is applicable
	 * for USER partition type only.
	 * 
	 * @return estimated disk size (KB)
	 * 
	 */
	public int getEstimatedSize();

	/**
	 * Method to get Free disk size by adding the marked to delete(ghost) events
	 * size. This is applicable for USER partition type only.
	 * 
	 * @return actual free disk size (KB) <br>
	 *         Note: Actual Free disk size will not be part of DiskSpace object.
	 *         It is a native call to fetch Actual Free disk size.
	 * @throws DeviceException
	 *             if Operation Fails throw
	 *             {@link DeviceException#OPERATION_FAILED}
	 */
	public int getActualFreeSize() throws DeviceException;

	/**
	 * Method to get Full disk duration
	 * 
	 * @return full disk duration (sec)
	 */
	public int getFullDuration();

	/**
	 * Method to get Used disk duration
	 * 
	 * @return used disk duration (sec)
	 */
	public int getUsedDuration();

	/**
	 * Method to get Free disk duration
	 * 
	 * @return free disk duration (sec)
	 */
	public int getFreeDuration();

	/**
	 * Method to get Estimated disk duration of all Booked programs. This is
	 * applicable for USER partition type only.
	 * 
	 * @return estimated disk duration (sec)
	 */
	public int getEstimatedDuration();
}
