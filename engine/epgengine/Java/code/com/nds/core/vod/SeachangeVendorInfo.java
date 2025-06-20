//[FEATURE_CABLE_VOD_START]// || //[FEATURE_IP_VOD_START]//
/****************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable/IP
 *  Task/Module Name    :  com.nds.core.vod.SeachangeVendorInfo
 *  File Name           :  SeachangeVendorInfo.java
 *  Author              :  RuchiD
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.vod;

import java.net.MalformedURLException;
import java.net.URL;

/**
 * Class <code>SeachangeVendorInfo</code> is used to hold VOD vendor specific
 * information where SEACHANGE will act as VOD server and SRM server. These
 * vendor specific information is being used during VOD session
 */

public class SeachangeVendorInfo extends HybridVendorInfo {

	/* VOD Server URL for SEACHANGE server */
	private String vodServerUrl;

	/* Gateway MAC address from XML */
	private String gatewayMACAddress;

	/* STB serial ID */
	private long uniqueTokenID;

	/* VOD Content Duration */
	private long contentDuration;

	/**
	 * public constructor
	 */
	public SeachangeVendorInfo() {
		this.vodServerUrl = null;
		this.gatewayMACAddress = null;
		this.uniqueTokenID = -1;
		this.contentDuration = 0;
	}

	/**
	 * Method to set the URL for the VOD server.The source of information can be
	 * playback request message given by the HTML VOD Application.
	 * 
	 * @param url
	 *            Valid VOD server URL object.
	 * @see URL {@link java.net.URL} object.
	 * 
	 * @throws IllegalArgumentException
	 *             If Null object is passed
	 */
	public void setVODServerURL(URL url) throws IllegalArgumentException {
		if (url == null) {
			throw new IllegalArgumentException();
		}
		this.vodServerUrl = url.toString();
	}

	/**
	 * Method to get the VOD server URL.
	 * 
	 * @return VOD server URL object.
	 * @see URL object {@link java.net.URL}.
	 */
	public URL getVODServerURL() {
		URL url = null;
		try {
			url = new URL(this.vodServerUrl);
		} catch (MalformedURLException e) {
			e.printStackTrace();
		}
		return url;
	}

	/**
	 * Method to set the gateway MAC address.
	 * 
	 * @param gatewayMACAddress
	 *            gateway MAC address retrieved from XML.
	 * 
	 * @throws IllegalArgumentException
	 *             If Null object is passed
	 */
	public void setGatewayMACAddress(String gatewayMACAddress)
			throws IllegalArgumentException {
		if (gatewayMACAddress == null) {
			throw new IllegalArgumentException();
		}
		this.gatewayMACAddress = gatewayMACAddress;
	}

	/**
	 * Method to get the gateway MAC address.
	 * 
	 * @return Strings gateway MAC address.
	 */
	public String getGatewayMACAddress() {
		return this.gatewayMACAddress;
	}

	/**
	 * Method to set the unique token ID.The source of information can be
	 * playback request message given by the HTML VOD Application.
	 * 
	 * @param ID
	 *            long value that indicates token ID.
	 * @throws IllegalArgumentException
	 *             if passed ID is less than 0.
	 */

	public void setUniqueTokenID(long uniqueTokenID)
			throws IllegalArgumentException {
		if (uniqueTokenID < 0) {
			throw new IllegalArgumentException();
		}
		this.uniqueTokenID = uniqueTokenID;
	}

	/**
	 * Gets the unique token ID set by EPG.
	 * 
	 * @return uniqueTokenID which indicates unique token ID.
	 */
	public long getUniqueTokenID() {
		return this.uniqueTokenID;
	}

	/**
	 * Method to set the Content Duration of the Asset in seconds.The source of
	 * information can be Playback request message given by the HTML VOD
	 * Application.
	 * 
	 * @param contentDuration
	 *            long value that indicates content Duration in seconds
	 * @throws IllegalArgumentException
	 *             If the input is negative value
	 */
	public void setContentDuration(long contentDuration)
			throws IllegalArgumentException {
		if (contentDuration < 0) {
			throw new IllegalArgumentException();
		}
		this.contentDuration = contentDuration;
	}

	/**
	 * Gets the content Duration set by EPG.
	 * 
	 * @return contentDuration long value that indicates content Duration in
	 *         seconds..
	 */
	public long getContentDuration() {
		return this.contentDuration;
	}

	/**
	 * This method will return type of vendor info object.
	 * 
	 * @return @see VendorType {@link SessionParameters#VENDOR_TYPE_SEACHANGE}
	 */
	public int getType() {
		return SessionParameters.VENDOR_TYPE_SEACHANGE;
	}
}
//[FEATURE_IP_VOD_END]// || //[FEATURE_CABLE_VOD_END]//
