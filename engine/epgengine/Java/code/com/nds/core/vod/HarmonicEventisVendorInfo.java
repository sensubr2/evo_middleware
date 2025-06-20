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
 *  Task/Module Name    :  com.nds.core.vod.HarmonicEventisVendorInfo
 *  File Name           :  HarmonicEventisVendorInfo.java
 *  Author              :  SHIV KEDIA 
 *  Originated          :  
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * Class <code>HarmonicEventisVendorInfo</code> is used to hold VOD vendor
 * specific information where HARMONICS is VOD server type and EVENTIS is SRM
 * server. These vendor specific information is being used during VOD session
 */

public class HarmonicEventisVendorInfo extends CableVendorInfo {
	/* Purchase token Byte array */
	byte[] purchaseToken;

	/* Smar cad ID */
	long smartCardID;

	/* STB serial ID */
	long STBSerialID;

	/**
	 * public constructor
	 */
	public HarmonicEventisVendorInfo() {
		this.purchaseToken = null;
		this.smartCardID = -1;
		this.STBSerialID = -1;
	}

	/**
	 * This purchase token string is an asset id byte array.
	 * 
	 * @param purchaseToken
	 *            : Byte array that contains purchase tokens.
	 * @throws IllegalArgumentException
	 *             If passed input byte array in NULL.
	 */
	public void setPurchaseToken(byte[] purchaseToken)
			throws IllegalArgumentException {
		if (purchaseToken == null) {
			throw new IllegalArgumentException();
		}
		this.purchaseToken = purchaseToken;
	}

	/**
	 * Method to set the smart card ID.
	 * 
	 * @param ID
	 *            : long value that indicates smart card ID.
	 * @throws IllegalArgumentException
	 *             if passed ID is less than 0.
	 */

	public void setSmartCardID(long ID) throws IllegalArgumentException {
		if (ID < 0) {
			throw new IllegalArgumentException();
		}
		this.smartCardID = ID;
	}

	/**
	 * Method to set the STB ID.
	 * 
	 * @param ID
	 *            long value that indicates STB ID.
	 * @throws IllegalArgumentException
	 *             if passed ID is less than 0.
	 */

	public void setSTBID(long ID) throws IllegalArgumentException {
		if (ID < 0) {
			throw new IllegalArgumentException();
		}
		this.STBSerialID = ID;
	}

	/**
	 * Below method will return type of vendor info object.
	 * 
	 * @return {@link SessionParameters#VENDOR_TYPE_CABLE_HARMONIC_EVENTIS}
	 */
	public int getType() {
		return SessionParameters.VENDOR_TYPE_CABLE_HARMONIC_EVENTIS;
	}
}
//[FEATURE_CABLE_VOD_END]//
