/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  DeviceSoftwareUpdateInfo.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This class's responsibility is to update the application if the device's
 * software can be updated. This class also provides the information about
 * available software update
 */
public interface UpdateIdentifier {
	/**
	 * This constant represents there is not issues with respect to the device
	 * software update
	 */
	public static final int REASON_NONE = -1;

	/**
	 * This constant represents that the software can not be updated as the
	 * device is not in the range
	 */
	public static final int REASON_DEVICE_NOT_FOUND = 0;

	/**
	 * This constant represents that software update request came from invalid
	 * source
	 */
	public static final int REASON_INVALID_SOURCE = 1;

	/**
	 * This constant represents update is vailable for the given device
	 */
	public static final int UPDATE_REQUIRED = 0;

	/**
	 * This constant represents the device software is up to date
	 */
	public static final int UPDATE_NOT_REQUIRED = 1;

	/**
	 * This constant represents that the device software update information
	 * could not be determined
	 */
	public static final int UPDATE_ERROR = 2;

	/**
	 * The application needs to invoke this method to understand if software
	 * update is available for the given <code>Device</code>. If this method
	 * returns {@link UpdateIdentifier#UPDATE_ERROR}, the other API
	 * {@link UpdateIdentifier#getReasonCode()}, provides the reason code which
	 * contains more details.
	 * 
	 * If this method returns {@link UpdateIdentifier#UPDATE_NOT_REQUIRED}, the
	 * device is already using latest software
	 * 
	 * @return Status Anyone of the following values would be returned
	 *         <ol>
	 *         <li>{@link UpdateIdentifier#UPDATE_REQUIRED} when update is
	 *         available</li>
	 *         <li>{@link UpdateIdentifier#UPDATE_NOT_REQUIRED} when the device
	 *         software is up to date</li>
	 *         <li>{@link UpdateIdentifier#UPDATE_ERROR} when update information
	 *         could not be determined.</li>
	 *         </ol>
	 */
	public int getUpdateStatus();

	/**
	 * This method provides the device software available with the STB image
	 * 
	 * @return softwareVersion The available update version is returned when
	 *         {@link UpdateIdentifier#getUpdateStatus()} returns
	 *         {@link UpdateIdentifier#UPDATE_REQUIRED}. In other cases, this
	 *         method won't return empty string
	 * 
	 */
	public String getAvailableSWVersion();

	/**
	 * This method provides the proper reason code if software is not available
	 * for update.
	 * 
	 * @return ReasonCode Anyone of the following values would be returned
	 *         <ol>
	 *         <li>{@link UpdateIdentifier#REASON_DEVICE_NOT_FOUND} when the
	 *         device could not be found</li>
	 *         <li>{@link UpdateIdentifier#REASON_INVALID_SOURCE} when invalid
	 *         source is mentioned</li>
	 *         <li>{@link UpdateIdentifier#REASON_NONE} when Software update is
	 *         available this reason code would be returned</li>
	 *         </ol>
	 */
	public int getReasonCode();
}
