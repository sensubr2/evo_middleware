//[FEATURE_IP_VOD_START]//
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
 *  Task/Module Name    :  com.nds.core.vod.TanbergCiscoIPVendorInfo
 *  File Name           :  TanbergCiscoIPVendorInfo.java
 *  Author              :  SHIV KEDIA 
 *  Originated          :  
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * Class <code>TanbergCiscoIPVendorInfo</code> is used to hold VOD vendor
 * specific information where Tanberg is VOD server type and cisco is SRM
 * server. These vendor specific information is being used during IP VOD session
 * creation.
 */

public class TanbergCiscoIPVendorInfo extends IPVendorInfo {
	/* offering ID */
	private String offeringID;

	/* service name */
	private String serviceName;

	/**
	 * public constructor
	 */
	public TanbergCiscoIPVendorInfo() {
		this.offeringID = null;
		this.serviceName = null;
	}

	/**
	 * Sets the offering id for current asset.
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
	 * Sets the service name for current asset.
	 * 
	 * @param serviceName
	 *            , a valid string object.
	 */
	public void setServiceName(String serviceName) {
		if (serviceName == null) {
			throw new IllegalArgumentException();
		}
		this.serviceName = serviceName;
	}

	/**
	 * Below method will return type of vendor info object.
	 * 
	 * @return {@link SessionParameters#VENDOR_TYPE_IP_TANDBERG_CISCO}
	 */
	public int getType() {
		return SessionParameters.VENDOR_TYPE_IP_TANDBERG_CISCO;
	}
}
//[FEATURE_IP_VOD_END]//
