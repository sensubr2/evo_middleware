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
 *  Project Name        : Synamedia Core EPG Engine
 *  Task/Module Name    : com.nds.core.epg.diagnostics
 *  File Name           : ChannelSegmentationDiagnosticsInfoImpl.java
 *  Author              : veeravenkata ram prasad y
 *  Originated          :
 *  Description         : Interface for channel segmentation diagnostics info
 *
 ********************************************************************************/
//[FEATURE_CHANNEL_SEGMENTATION_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.ChannelSegmentationDiagnosticsInfo;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.appbase.JNI;

/**
 * The <code>ChannelSegmentationDiagnosticsInfo</code> interface provides methods to get
 * all the diagnostics information related to channel segmentation service
 */

public class ChannelSegmentationDiagnosticsInfoImpl implements ChannelSegmentationDiagnosticsInfo {
	/**
	 * Profile file name string
	 */
	private String profileFileName;

	/**
	 * Campaign file name string
	 */
	private String campaignFileName;

	/**
	 * Byte array that represents the applicable profiles array
	 */
	private short[] applicableProfilesArray;

	/**
	 * Version information of the profile file
	 */
	private int profileVersion;

	/**
	 * Version information of the Campaign file
	 */
	private int campaignVersion;

	/**
	 * Schema version information of the Campaign file
	 */
	private int schemaVersion;

	/**
	 * Constucts a <code>ChannelSegmentationDiagnosticsInfo</code>
	 */
	public ChannelSegmentationDiagnosticsInfoImpl() throws DiagnosticsException {
		this.profileVersion = 0;
		this.profileFileName = null;
		this.campaignVersion = 0;
		this.schemaVersion = 0;
		this.campaignFileName = null;
		this.applicableProfilesArray = null;
		if (JNI.OK != natGetChannelSegmentationDiagnosticsInfo(this)) {
				throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}
	}

	public int getProfileVersion() {
		return this.profileVersion;
	}

	public String getProfileFileName() {
		return this.profileFileName;
	}

	public int getCampaignVersion() {
		return this.campaignVersion;
	}

	public int getSchemaVersion() {
		return this.schemaVersion;
	}

	public String getCampaignFilename() {
		return this.campaignFileName;
	}

	public short[] getApplicableProfiles() {
		return this.applicableProfilesArray;
	}

	/* Native Functions */
	private static native int natGetChannelSegmentationDiagnosticsInfo(ChannelSegmentationDiagnosticsInfoImpl data);

}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

