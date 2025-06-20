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
 *  File Name           :  DeviceBrowserSettings.java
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
 * <code>DeviceBrowserSettings</code> is an interface represents the
 * Parameters Browse Session for a DLNA device.
 * </p>
 * 
 * <p>
 * <code>DeviceBrowserSettings</code> interface is used by EPG to set the
 * properties for creating a DLNADeviceBrowser object, which would handle browse
 * requests on a DLNA device. Methods provided are to set
 * <code>DLNADevice</code>, Accept Language and <code>SortCriteria</code>.
 * </p>
 * 
 */

public class DeviceBrowserSettings {

	/**
	 * DLNA device to be browsed for media content.
	 */
	private DLNADevice dlnaDevice;

	/**
	 * Sort criteria used while publishing the browse results.
	 */
	private SortCriteria sortCriteria;

	/**
	 * Language set by user, for browsing the device. Default names given by
	 * Media Server would be generated in the requested language.
	 */
	private String acceptLanguage;

	public DeviceBrowserSettings() {
		this.dlnaDevice = null;
		this.sortCriteria = null;
		this.acceptLanguage = null;
	}

	/**
	 * Method that is used to set the DLNADevice.
	 * 
	 * @param dlnaDevice
	 *            that indicates the DLNA device which user wants to browse for
	 *            media content.
	 */
	public void setDLNADevice(DLNADevice dlnaDevice)
			throws IllegalArgumentException {
		if (dlnaDevice == null) {
			throw new IllegalArgumentException();
		}
		this.dlnaDevice = dlnaDevice;
	}

	/**
	 * Method that returns the DLNA device .
	 * 'null' object would be returned, if the DLNADevice is not set in this 
	 * DeviceBrowserSettings.
	 * 
	 * @return DLNADevice that indicates the device being browsed.
	 */
	public DLNADevice getDLNADevice() {
		return dlnaDevice;
	}

	/**
	 * Method that sets the sort criteria of the browse request.
	 * 
	 * @param sortCriteria
	 *            indicates the sort options for the browse results.
	 * 
	 */
	public void setSortCriteria(SortCriteria sortCriteria)
			throws IllegalArgumentException {
		if (sortCriteria == null) {
			throw new IllegalArgumentException();
		}
		this.sortCriteria = sortCriteria;
	}

	/**
	 * Method that returns the Sort Criteria used for current browsing.
	 * 'null' object would be returned, if the SortCriteria is not set in this 
	 * DeviceBrowserSettings.
	 *
	 * @return SortCriteria Sort Criteria.
	 */
	public SortCriteria getSortCriteria() {
		return sortCriteria;
	}

	/**
	 * Method that sets the Accept Language to specify the language for the
	 * browse results from the servers.
	 * 
	 * @param lang
	 *            that indicates the Accept Language.
	 */
	public void setAcceptLanguage(String lang) throws IllegalArgumentException {
		if (lang == null) {
			throw new IllegalArgumentException();
		}
		this.acceptLanguage = lang;
	}

	/**
	 * Method that returns the Language set for current browsing.
	 * 'null' object would be returned, if the acceptLanguage is not set in this 
	 * DeviceBrowserSettings.
	 * 
	 * @return String Language in which browse results are given by server.
	 */
	public String getAcceptLanguage() {
		return acceptLanguage;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//