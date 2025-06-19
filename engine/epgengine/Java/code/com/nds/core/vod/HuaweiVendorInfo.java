//[FEATURE_CABLE_VOD_START]// || //[FEATURE_IP_VOD_START]//

/******************************************************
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
 *  Task/Module Name    :  com.nds.core.vod.HuaweiVendorInfo
 *  File Name           :  HuaweiVendorInfo
 *  Author              :  RuchiD
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.vod;

import java.net.MalformedURLException;
import java.net.URL;
import java.util.NoSuchElementException;
import java.util.StringTokenizer;

/**
 * Class<code>HuaweiVendorInfo</code> is used to hold VOD vendor specific
 * information where both VOD server type is Huawei and ACS function as SRM
 * server. These vendor specific information is being used during Cable VOD
 * session creation.
 */

public class HuaweiVendorInfo extends HybridVendorInfo{

	/* Heart Beat URL for ACS server */
	private String heartBeatUrl;

	/* VOD Server URL for ACS server */
	private String vodServerUrl;

	/* Tuning Parameter */
	private String sessionID;

	private String qamIPAddr;

	private String qamIPPortRange;

	/* Heart Beat interval */
	private int heartBeatInterval;

	/* Network ID in the assetIDRef */
	private int networkID;

	/* transport Stream ID in the assetIDRef */
	private int transportstreamID;

	/* Service ID in the assetIDRef */
	private int serviceID;

	/* Event ID in the assetIDRef */
	private int eventID;

	/**
	 * public constructor
	 */
	public HuaweiVendorInfo() {
		this.heartBeatUrl = null;
		this.vodServerUrl = null;
		this.sessionID = null;
		this.heartBeatInterval = 0;
		this.networkID = SessionParameters.DEFUALT_NETWORK_ID;
		this.transportstreamID = SessionParameters.DEFUALT_TRANSPORTSTREAM_ID;
		this.serviceID = SessionParameters.DEFUALT_SERVICE_ID;
		this.eventID = SessionParameters.DEFUALT_EVENT_ID;
	}

	private static String makeDVBHex(int value) {
		String rc = Integer.toString(value, 16);
		while (rc.length() < 4) {
			rc = "0" + rc;
		}
		return rc;
	}

	/**
	 * Sets the URL String for the Heart Beat Server. Heart beat notification is
	 * to inform server that client session is active.
	 * 
	 * @param url
	 *            Valid URL object. {@link java.net.URL}
	 * @throws IllegalArgumentException
	 *             If Null object is passed
	 */

	public void setHeartBeatURL(URL url) throws IllegalArgumentException {
		if (url == null) {
			throw new IllegalArgumentException();
		}
		this.heartBeatUrl = url.toString();
	}

	/**
	 * Method gets the URL string of the heartBeat server,
	 * 
	 * @return URL string for the Heart Beat server.
	 */
	public URL getHeartBeatURL() {
		URL url = null;
		try {
			url = new URL(this.heartBeatUrl);
		} catch (MalformedURLException e) {
			e.printStackTrace();
		}
		return url;
	}

	/**
	 * Sets the heart beat interval. Heart beat notification is required to
	 * inform that client session is active.
	 * 
	 * @param heartBeatInterval
	 *            for the client active notification
	 * @throws IllegalArgumentException
	 *             If negative value is passed
	 */
	public void setHeartBeatInterval(int heartBeatInterval)
			throws IllegalArgumentException {
		if (heartBeatInterval < 0) {
			throw new IllegalArgumentException();
		}
		this.heartBeatInterval = heartBeatInterval;
	}

	/**
	 * Gets the heart beat interval. Heart beat notification is required to
	 * inform that client session is active.
	 * 
	 * @return heartBeatInterval as integer.
	 */
	public int getHeartBeatinterval() {
		return this.heartBeatInterval;
	}

	/**
	 * Set the URL for the VOD server.
	 * 
	 * @param url
	 *            Valid vod server {@link java.net.URL} object.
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
	 * @return {@link java.net.URL} object.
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
	 * Method to set VOD QAM IP address
	 * 
	 * @param ipAddr
	 *            the QAM IP Address to set
	 * @throws IllegalArgumentException
	 *             If input is null string
	 */
	public void setQAMIPAddress(String ipAddr) throws IllegalArgumentException {
		if (ipAddr == null) {
			throw new IllegalArgumentException();
		}
		this.qamIPAddr = ipAddr;
	}

	/**
	 * Method to get the VOD QAM IP Address
	 * 
	 * @return the qamIPAddr
	 */
	public String getQAMIPAddress() {
		return qamIPAddr;
	}

	/**
	 * Method to set the QAM IP Port Range
	 * 
	 * @param portRange
	 *            the VOD QAM IP Port Range to set
	 * @throws IllegalArgumentException
	 *             If input is null string.
	 * 
	 */
	public void setQAMIPPortRange(String portRange)
			throws IllegalArgumentException {
		if (portRange == null) {
			throw new IllegalArgumentException();
		}
		this.qamIPPortRange = portRange;
	}

	/**
	 * Method to get the VOD QAM IP Port Range
	 * 
	 * @return the qamIPPortRange
	 */
	public String getQAMIPPortRange() {
		return qamIPPortRange;
	}

	/**
	 * Sets the Asset ID Reference.
	 * 
	 * @param assetIDRef
	 *            Asset ID reference string.Format of the string should be
	 *            dvb://NetworkId.TsID.ServiceID.EventID
	 * @throws IllegalArgumentException
	 *             If assetIDRef is null or the assetIDRef length is less than 6
	 */

	public void setAssetIDRef(String assetIDRef)
			throws IllegalArgumentException {
		this.DVBurlToDVBEventLocatorParser(assetIDRef);
	}

	/**
	 * Get the Asset ID Reference.
	 * 
	 * @return assetIDRef Asset ID reference string.Format of the string will be
	 *         dvb://NetworkId.TSID.ServiceID.EventID
	 */

	public String getAssetIDRef() {
		return "dvb://" + this.makeDVBHex(this.networkID) + "."
				+ this.makeDVBHex(this.transportstreamID) + "."
				+ this.makeDVBHex(this.serviceID) + "."
				+ this.makeDVBHex(this.eventID);
	}

	/**
	 * Sets the Session ID of ACS server.
	 * 
	 * @param sessionID
	 *            Session ID of the ACS server.
	 * @throws IllegalArgumentException
	 *             If input is null string.
	 */
	public void setSessionID(String sessionID) throws IllegalArgumentException {
		if (sessionID == null) {
			throw new IllegalArgumentException();
		}
		this.sessionID = sessionID;
	}

	/**
	 * Gets the Session ID of ACS server.
	 * 
	 * @return Session ID of the ACS server.
	 */

	public String getSessionID() {
		return sessionID;
	}

	/**
	 * Method will return type of vendor info object. The Delivey Descriptor
	 * wont be set by EPG for IPVod So deliveryDescriptor will be null in case
	 * of IPVod
	 * 
	 * @return {@link SessionParameters#VENDOR_TYPE_HUAWEI} or
	 * @return {@link SessionParameters#VENDOR_TYPE_IP_HUAWEI}
	 */
	public int getType() {
		if (deliveryDescriptor == null) {
			return SessionParameters.VENDOR_TYPE_IP_HUAWEI;
		} else {
			return SessionParameters.VENDOR_TYPE_HUAWEI;
		}
	}

	private void DVBurlToDVBEventLocatorParser(String assetRef)
			throws IllegalArgumentException {
		if (assetRef == null) {
			throw new IllegalArgumentException();
		}

		if (assetRef.length() < 6) {
			throw new IllegalArgumentException();
		}

		// Say the string is "dvb://1A1.2B2.3C3.4D4"

		// Split on the string "//"
		final StringTokenizer slash = new StringTokenizer(assetRef, "//");

		// get the protocol...
		String protocol = null;
		try {
			protocol = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}

		if (protocol.equals("dvb:") != true) {
			throw new IllegalArgumentException();
		}

		// get the triplet, in our example, it's -- "1A1.2B2.3C3"
		String triplet = null;
		try {
			triplet = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}

		// tokenize the string with the delimiter as "."
		final StringTokenizer brokenTriplet = new StringTokenizer(triplet, ".");

		// get the first token, "1A1"
		try {
			this.networkID = Integer.valueOf(
					new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}

		// get the second token, "2B2"
		try {
			this.transportstreamID = Integer.valueOf(
					new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}

		// get the third token, "3C3"
		try {
			this.serviceID = Integer.valueOf(
					new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}
		// Get the fourth token, "4D4"
		try {
			this.eventID = Integer.valueOf(
					new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new IllegalArgumentException();
		}
	}
}

//[FEATURE_IP_VOD_END]// || //[FEATURE_CABLE_VOD_END]//
