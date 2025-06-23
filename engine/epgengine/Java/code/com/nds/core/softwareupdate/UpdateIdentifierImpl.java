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
 *  File Name           :  UpdateIdentifierImpl.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This class is used by the application to understand if the device's software
 * can be updated. This class also provides the information about available
 * software update
 *
 */
public class UpdateIdentifierImpl implements UpdateIdentifier {

	private String availableSWVersion = null;
	private int updateStatus = 0;
	private int reasonCode = 0;

	protected UpdateIdentifierImpl() {
	}

	/**
	 * The application needs to invoke this method to understand if software
	 * update is available for the given <code>Device</code>. If this method
	 * returns {@link UpdateIdentifier#UPDATE_ERROR}, the other API
	 * {@link UpdateIdentifier#getReasonCode()}, provides the reason
	 * code which contains more details.
	 * 
	 * If this method returns
	 * {@link UpdateIdentifier#UPDATE_NOT_REQUIRED}, the device is
	 * already using latest software
	 * 
	 * @return Status Anyone of the following values would be returned
	 *         <ol>
	 *         <li>{@link UpdateIdentifier#UPDATE_REQUIRED} when update
	 *         is available</li>
	 *         <li>{@link UpdateIdentifier#UPDATE_NOT_REQUIRED} when the
	 *         device software is up to date</li>
	 *         <li>{@link UpdateIdentifier#UPDATE_ERROR} when update
	 *         information could not be determined.</li>
	 *         </ol>
	 */
	public int getUpdateStatus() {
		return this.updateStatus;
	}

	/**
	 * This method provides the device software available with the STB image
	 * 
	 * @return softwareVersion The available update version is returned when
	 *         {@link UpdateIdentifier#getUpdateStatus()} returns
	 *         {@link UpdateIdentifier#UPDATE_REQUIRED}. In other cases,
	 *         this method won't return empty string
	 * 
	 */
	public String getAvailableSWVersion() {
		return this.availableSWVersion;
	}

	/**
	 * This method provides the proper reason code if software is not available
	 * for update. It can any of Low battery, different device, lower version,
	 * file corrupted, version mismatch, etc.,
	 * 
	 * @return <code>ReasonCode</code>
	 */
	public int getReasonCode() {
		return this.reasonCode;
	}
}
