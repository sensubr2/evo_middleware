/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  CADiagnosticsImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.ProximityDiagnostics;
import com.nds.epg.diagnostics.VersionInfo;
import com.nds.epg.diagnostics.VideoGuardDiagnostics;
import com.nds.epg.videoguard.HouseholdInfo;

/**
 * The implemenation of <code>VideoGuardDiagnostics</code> interface provides
 * methods to get all the diagnostics information related to conditional access.
 */

public final class VideoGuardDiagnosticsImpl implements VideoGuardDiagnostics {

	/**
	 * Version information of the smart card
	 */
	private VersionInfo cardVersion;

	/**
	 * Version String that represents the card version
	 */
	private byte[] cardVersionString;

	/**
	 * Version information of the Video guard
	 */
	private VersionInfo VideoGuardVersion;

	/**
	 * Smart card version string.
	 */
	private byte[] VideoGuardVersionByteArray;

	/**
	 * Video guard diagnostics information
	 */
	private byte[] VideoGuardDiagnosticsData;

//[FEATURE_VG_SESSION_SUPPORT_START]//
	/**
	 * VGV version
	 */
	private byte[] VGVVersionString;
//[FEATURE_VG_SESSION_SUPPORT_END]//

	/**
	 * Smart card ID
	 */
	private long cardID;

	/*
	 * Master Smart card ID.This will return the valid master card id if the STB
	 * proximity enforcement is supported from the verifier.
	 */
	private long masterCardID;

	/**
	 * Smart card ID check Digit
	 */
	private int cardIDCheckDigit;

	/*
	 * Master card ID check Digit
	 */
	private int masterCardIDCheckDigit;
	/**
	 * Bouquet ID
	 */
	private int bouquetID;
	
	/**
	 * Smart Card Authorisation Status
	 */
	private int cardAuthorised;

	/*
	 * Native method that gets the <code>VideoGuardDiagnostics</code>related
	 * information
	 * 
	 * @param data
	 * @return
	 */
	 private static native int natGetCADiagnostics(
			VideoGuardDiagnosticsImpl data);

	/**
	 * Native method that gets the BouquetName
	 * 
	 * @param bouquetID
	 * @return BouquetName
	 */
	 private static native String natGetBouquetName(int bouquetID);


	/**
	 * Native method that gets the CASystemId
	 * 
	 * 
	 * @return CASystemId
	 */
	 private static native int natGetCASystemId();

	/**
	 * Native method that gets the CA_STB_ID.
	 * 
	 * @param  
	 * @return CA_STB_ID
	 */
 	 private static native byte[] natGetCaStbId();

	/**
	 * Native method that gets the CA_CHIP_ID.
	 * 
	 * @param
	 * @return CA_CHIP_ID
	 */
	 private static native byte[] natGetCaChipId();

//[FEATURE_DRM_SUPPORT_START]//
	/**
	 * Native method that gets DRM DeviceID of this box
	 * 
	 * @return DRM DeviceID
	 */
	private static native String natGetDRMDeviceID();
//[FEATURE_DRM_SUPPORT_END]//

	private static native int natGetHouseholdInfo(HouseholdInfo hhInfo);

	/**
	 * Constucts a <code>VideoGuardDiagnostics</code>
	 */
	public VideoGuardDiagnosticsImpl() {
		cardVersion = new VersionInfo();
		VideoGuardVersion = new VersionInfo();
		natGetCADiagnostics(this);
	}

	/**
	 * Get the smart card ID
	 * 
	 * @return a long value denoting the card ID of the smart card.
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getCardID()
	 */
	public long getCardID() {
		return cardID;
	}
	/**
	 * Get the smart card ID check digit
	 * 
	 * @return a int value denoting the card ID  check digit of the 
	 *	smart card.
	 */
	public int getCardIDCheckDigit() {
		return cardIDCheckDigit;
	}

	public long getMasterCardID() {
		return masterCardID;
	}

	public int getMasterCardIDCheckDigit() {
		return masterCardIDCheckDigit;
	}

	/**
	 * Get the Smart Card Authorisation Status
	 *
	 * @return a int value denoting the Smart Card Authorisation Status.
	 */
	public int getCardAuthorisationStatus() {
		return cardAuthorised;
	}

	/**
	 * Get the smart card ID
	 * 
	 * @return a long value denoting the card ID of the smart card.
	 */
	public int getBouquetID() {
		return bouquetID;
	}

	/**
	 * Get the smart card version
	 * 
	 * @return an <code>Version</code> reprenenting card version of the smart
	 *         card
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getCardVersion()
	 */
	public VersionInfo getCardVersion() {
		return cardVersion;
	}

	/**
	 * Get the smart card version string
	 * 
	 * @return a string reprenenting card version of the smart card
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getCardVersionByteArray()
	 */
	public byte[] getCardVersionByteArray() {
		return cardVersionString;
	}

	/**
	 * Get VideoGuard version
	 * 
	 * @return an object of <code>Version</code> denoting the version of smart
	 *         card.
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getVideoGuardVersion()
	 */
	public VersionInfo getVideoGuardVersion() {
		return VideoGuardVersion;
	}

	/**
	 * Get smart card version string .
	 * 
	 * @return a string denoting the version of smart card.
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getVideoGuardVersionByteArray()
	 */
	public byte[] getVideoGuardVersionByteArray() {
		return VideoGuardVersionByteArray;
	}

	/**
	 * Get the VideoGuardDiagnostics data. Returns data related to conditional
	 * access as received from the CASM.
	 * 
	 * @see com.nds.epg.diagnostics.VideoGuardDiagnostics#getVideoGuardDiagnosticsData()
	 */
	public byte[] getVideoGuardDiagnosticsData() {
		return VideoGuardDiagnosticsData;
	}

	/**
	 * Get the Proximity diagnostic data for the proximity checks.
	 * 
	 * @return proximityDiagnostics, {@link ProximityDiagnostics} object.
	 * @throws DiagnosticsException
	 *             when proximity diagnostics data is not available.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_PROXIMITY_SUPPORT is not enabled.
	 */
	public ProximityDiagnostics getProximityDiagnostics() throws DiagnosticsException {
//[FEATURE_PROXIMITY_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new ProximityDiagnosticsImpl();
		} else
//[FEATURE_PROXIMITY_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PROXIMITY_SUPPORT);
		}
	}
	
	/**
	 * This method returns the DRM device id of this STB.
	 * 
	 * @return deviceId
	 */
	public String getDeviceID()
	{
//[FEATURE_DRM_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return natGetDRMDeviceID();
		} else
//[FEATURE_DRM_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DRM_SUPPORT);
		}
	}
	
	/**
	 * Method will return the Bouquet Name
	 * 
	 * @return a string value denoting the Bouquet Name.
	 * @throws DiagnosticsException
	 */
	public String getBouquetName() throws DiagnosticsException {
		String bouquetName;
		bouquetName = natGetBouquetName(this.bouquetID);

		if (bouquetName == null) {
			throw new DiagnosticsException(0);
		}
		return bouquetName;
	}

	/**  
	* Get the STB identity.
	*
	* @return a byte[] containing CA_STB_ID value received from CASM.
	* @throws DiagnosticsException 
	*/
	public byte[] getCaStbID() throws DiagnosticsException {

		byte[] caStbId = null;

		/* Get CA_STB_ID from CASM, through native layer */	
		caStbId = natGetCaStbId();

		/* Throw Exception if CA_STB_ID is not available */
		if(caStbId == null) {
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}
				
		return caStbId;
	}

	
	/** 
	*Get the Conditional Access Chip identifier 
	*
	* @return a byte[] containing CA_CHIP_ID value received from CASM.
	* @throws DiagnosticsException
	* 			Exception will be thrown if the CA_CHIP_ID is not available.
	**/
	public byte[] getCaChipId() throws DiagnosticsException{
	
		byte[] caChipId = null;

		/* gets the ca_chip_id from casm through native layer*/
		caChipId = natGetCaChipId();

		/* Throws Exception if the ca_chip_id value is not available.*/
		if(caChipId == null) {
			
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}
		return caChipId;
	}
	
	/**
	 * Get the CA System ID of the inserted Smart Card
	 * 
	 * @return int that represent the CA System of the current Smart Card
	 */
	public int getCASystemId() {

		int caSystemId = 0;

		caSystemId = natGetCASystemId();

		return caSystemId;
	}

//[FEATURE_VG_SESSION_SUPPORT_START]//
	/**
	 * Returns the VGV version.
	 */
	public byte[] getVGVVersion() {
		return VGVVersionString;
	}
//[FEATURE_VG_SESSION_SUPPORT_END]//

	public HouseholdInfo getHouseholdInfo() throws DiagnosticsException
	{
		HouseholdInfo hhInfo =  new HouseholdInfo();
		final int jRet = natGetHouseholdInfo(hhInfo);
		if (JNI.OK != jRet){
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}

		return hhInfo;
	}
}
