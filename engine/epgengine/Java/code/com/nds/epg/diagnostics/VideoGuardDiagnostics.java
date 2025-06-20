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
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  CADiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.videoguard.HouseholdInfo;

/**
 * The <code>VideoGuardDiagnostics</code> interface provides methods to get
 * the diagnostics information related to conditional access.
 */

public interface VideoGuardDiagnostics {
	/**
	 * Get the smart card ID
	 * 
	 * @return a long value denoting the card ID of the smart card.
	 */
	public long getCardID();
	/**
	 * Get the smart card ID check digit
	 * 
	 * @return a int value denoting the card ID  check digit of the 
	 *	smart card.
	 */
	public int getCardIDCheckDigit();

	/**
	 * Get the Smart Card Authorisation Status
	 *
	 * @return a int value denoting the Smart Card Authorisation Status.
	 */
	public int getCardAuthorisationStatus();

	/**
	 * Get the Bouquet ID
	 * 
	 * @return a int value denoting the Bouquet ID.
	 */
	public int getBouquetID();

	/**
	 * Method will return the Bouquet Name 
	 *  
	 * @return a string value denoting the Bouquet Name.
	 * @throws DiagnosticsException
	 * 				when the BouquetName is Null.
	 */
	public String getBouquetName() throws DiagnosticsException;

	/**
	 * Get the smart card version
	 * 
	 * @return an <code>VersionInfo</code> representing card version of the smart
	 *         card
	 */
	public VersionInfo getCardVersion();

	/**
	 * Get the smart card version string. This method gives an unparsed string.
	 * 
	 * @return a byte[] representing card version of the smart card.
	 */
	public byte[] getCardVersionByteArray();

	/**
	 * Get the Video guard version as received from CA.
	 * 
	 * @return an object of <code>VersionInfo</code> denoting the version of 
	 * video guard.
	 */
	public VersionInfo getVideoGuardVersion();

	/**
	 * Get video guard version string. This method gives an unparsed string.
	 * 
	 * @return a byte[] denoting the version of video guard.
	 */
	public byte[] getVideoGuardVersionByteArray();

	/**
	 * Get the diagnostic data for the CA component. 
	 * 
	 * @return byte array that gives the VideoGuardDiagnostics data
	 */
	public byte[] getVideoGuardDiagnosticsData();

	/**
	 * Get the Proximity diagnostic data for the proximity checks.
	 * 
	 * @return proximityDiagnostics, {@link ProximityDiagnostics} object.
	 * @throws DiagnosticsException
	 *             when proximity diagnostics data is not available.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_PROXIMITY_SUPPORT is not enabled.
	 */
	public ProximityDiagnostics getProximityDiagnostics()
			throws DiagnosticsException;
	
	/**
	 * This method returns the DRM device id of this STB.
	 * 
	 * @return deviceId
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_DRM_SUPPORT is not enabled.
	 */
	public String getDeviceID();

	/**  
	* Get the CA STB identity.
	*
	* @return a byte[] containing CA_STB_ID value received from CASM.
	* @throws DiagnosticsException
	* 			when the CA_STB_ID is not available.
	*/	
	public byte[] getCaStbID() throws DiagnosticsException ;

	/** 
	*Get the Conditional Access Chip identifier 
	*
	* @return a byte[] containing CA_CHIP_ID value received from CASM.
	* @throws DiagnosticsException
	* 			Exception will be thrown if the CA_CHIP_ID is not available.
	**/
	public byte[] getCaChipId() throws DiagnosticsException ;
	
	/**
	 * Get the CA System ID of the inserted Smart Card
	 * 
	 * @return int that represent the CA System of the current Smart Card
	 */
	public int getCASystemId();

	/**
	 * Method is used to get the Master Card ID.This will return the valid
	 * master card id if the STB proximity enforcement is supported from the
	 * verifier.
	 * 
	 * @return a long value denoting the master card ID of the smart card.
	 */
	public long getMasterCardID();

	/**
	 * Method is used to get the Master smart card ID check digit. The Master
	 * card ID check digit value can be used for the project which is supporting
	 * STB proximity enforcement.
	 * 
	 * @return int value denoting the master card ID check digit of the smart
	 *         card.
	 */
	public int getMasterCardIDCheckDigit();

//[FEATURE_VG_SESSION_SUPPORT_START]//
	/**
	 * Returns the VGV Version.
	 */
	public byte[] getVGVVersion();
//[FEATURE_VG_SESSION_SUPPORT_END]//

	/**
	 * Method to get persisted house hold info
	 *
	 *@return HouseholdInfo object
	 *@throws DiagnosticsException
	 *		Exception will be thrown if operation fails.
	 */
	public HouseholdInfo getHouseholdInfo() throws DiagnosticsException;
}