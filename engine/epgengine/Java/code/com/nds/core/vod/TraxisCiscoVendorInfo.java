//[FEATURE_CABLE_VOD_START]//
/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.TraxisCiscoVendorInfo
 *  File Name           :  TraxisCiscoVendorInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.vod;

/**
 * Class <code>TraxisCiscoVendorInfo</code> is used to hold VOD vendor specific
 * information where Traxis is VOD server type and Cisco is SRM server. These
 * vendor specific information is being used during VOD session creation.
 */

public class TraxisCiscoVendorInfo extends CableVendorInfo {

	/* offering ID */
	private String offeringID;

	/* URL for SRM server */
	private String urlString;

	/* URL type */
	private int urlType;

	/**
	 * public constructor
	 */
	public TraxisCiscoVendorInfo() {
		this.offeringID = null;
		this.urlString = null;
		this.urlType = Asset.URL_TYPE_UNKNOWN;
	}

	/**
	 * Sets the offering id for current asset as vendor specific parameter.
	 * 
	 * @param offeringID
	 *            valid 'offeringId' as string.
	 */
	public void setOfferingID(String offeringID) {
		if (offeringID == null) {
			throw new IllegalArgumentException();
		}
		this.offeringID = offeringID;
	}

	/**
	 * Sets the URL String and type of URL.
	 * 
	 * @param urlString
	 *            Valid URL as string
	 * @param urlType
	 *            URL type should be {@link Asset#URL_TYPE_RTSP}
	 */
	public void setURLString(String urlString, int urlType) {
		if (!isValidURLString(urlString)) {
			throw new IllegalArgumentException();
		} else if (urlType != Asset.URL_TYPE_RTSP) {
			throw new IllegalArgumentException();
		}
		this.urlString = urlString.trim();
		this.urlType = urlType;
	}

	/**
	 * Returns URL string.
	 */
	public String getURLString() {
		return this.urlString;
	}

	/**
	 * Returns URL type as integer.
	 */
	public int getURLType() {
		return this.urlType;
	}

	/**
	 * function to validates the URL String.
	 */
	private boolean isValidURLString(String urlString) {
		boolean isValid = true;

		if (urlString != null) {
			final String tempStr = urlString.trim().toLowerCase();
			if (tempStr.compareTo("") == 0
					|| tempStr.startsWith("rtsp://") == false) {
				isValid = false;
			}
		} else {
			isValid = false;
		}
		return isValid;
	}

	/**
	 * Below method will return type of vendor info object.
	 * 
	 * @return {@link SessionParameters#VENDOR_TYPE_CISCO_TRAXIS}
	 */
	public int getType() {
		return SessionParameters.VENDOR_TYPE_CISCO_TRAXIS;
	}
}
//[FEATURE_CABLE_VOD_END]//
