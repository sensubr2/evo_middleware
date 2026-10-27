 /*****************************************************************************
 *  Copyright (c) 2024  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y	  &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		: Synamedia Core EPG Engine
 *  Task/Module Name	: com.nds.epg.diagnostics
 *  File Name			: ChannelSegmentationDiagnosticsInfo.java
 *  Author 				: Veeravenkata ram prasad y
 *  Originated 			:
 *  Description			: Interface for channel segmentation service diagnostics
.*
 ********************************************************************************/
//[FEATURE_CHANNEL_SEGMENTATION_START]//
package com.nds.epg.diagnostics;

  /**
   * The <code>ChannelSegmentationDiagnosticsInfo</code> interface provides methods to get
   * all the diagnostics information related to channel segmentation service
   */

public interface ChannelSegmentationDiagnosticsInfo {
	 /**
	 * Get the profile version
	 *
	 * @return a short value denoting the profile file version
	 */
	public int getProfileVersion();

	 /**
	 * Get the profile file name
	 *
	 * @return a String value denoting the profile file name
	 */
	public String getProfileFileName();

	 /**
	 * Get the campaign version
	 *
	 * @return a short value denoting the campaign file version
	 */
	public int getCampaignVersion();

	/**
	 * Get the campaign schema version
	 *
	 * @return an int value denoting the campaign schema version
	 */
	public int getSchemaVersion();

	 /**
	 * Get the campaign version
	 *
	 * @return a String value denoting the campaign file name
	 */
	public String getCampaignFilename();

	/**
	 * Get the applicable profiles for user
	 *
	 * @return short array denoting the applicable profiles of the user
	 */
	public short[] getApplicableProfiles();

}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

