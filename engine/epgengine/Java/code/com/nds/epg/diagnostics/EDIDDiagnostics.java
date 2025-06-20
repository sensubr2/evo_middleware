/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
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
 *  File Name           :  EDIDDiagnostics.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.system.hd.HDResInfo;

/**
 * The <code>EDIDDiagnostics</code> interface provides methods to get
 * the diagnostics information related Extended Device Identification Data(EDID)
 */

public interface EDIDDiagnostics {

	/* HDMI Device Not Connected */
	public static final int HDMI_DEVICE_NOT_CONNECTED = 0;

	/* HDMI Device Connected */
	public static final int HDMI_DEVICE_CONNECTED = 1;

	/* Maximum Number of Video Modes */
	public static final int MAX_VIDEO_MODES_SUPPORTED = 32;

	/* Audio type for Linear PCM based on CEA-861-B std */
	public static final int AUDIO_TYPE_EDID_LINEAR_PCM = 1;

	/* Audio type for AC3 */
	public static final int AUDIO_TYPE_EDID_AC3 = 2;

	/* Audio type for MPEG1 */
	public static final int AUDIO_TYPE_EDID_MPEG1 = 3;

	/* Audio type for MP3 */
	public static final int AUDIO_TYPE_EDID_MP3 = 4;

	/* Audio type for MPEG2 */
	public static final int AUDIO_TYPE_EDID_MPEG2 = 5;

	/* Audio type for AAC */
	public static final int AUDIO_TYPE_EDID_AAC = 6;

	/* Audio type for DTS */
	public static final int AUDIO_TYPE_EDID_DTS = 7;

	/* Audio type for ATRAC */
	public static final int AUDIO_TYPE_EDID_ATRAC = 8;

	/* Audio type for SACD */
	public static final int AUDIO_TYPE_EDID_SACD = 9;

	/* Audio type for AC3 PLUS */
	public static final int AUDIO_TYPE_EDID_AC3_PLUS = 10;

	/**
	 * Get the Device Model Number
	 * @return Model Number
	 */
	public String getModel();

	/**
	 * Get the Device Name
	 * @return Monitor Name
	 */
	public String getName();

	/**
	 * Get the Device Manufacturer Name
	 * @return Manufacturer Name
	 */
	public String getManufacturerName();

	/**
	 * Get the Device HDCP status
	 * @return HDCP status {@link com.nds.epg.system.hd.HDCPEventListener}
	 */
	public int getStatus();

	/**
	 * Get the Device Supported Video Modes
	 * @return Supported Video Modes{@link com.nds.epg.system.hd.HDConstant}
	 */
	public HDResInfo[] getSupportedVideoModes();

	/**
	 * Get the Number of supported Video Modes
	 * @return Number of supported Video Modes
	 */
	public int getNumberofSupportedVideoModes();

	/**
	 * Get the Device Connection Status
	 * @return Connection Status
	 */
	public int getConnectionStatus();

	/**
	 * Method to get the HDCP version of TV
	 *
	 * @return HDCP version
	 */
	public int getHDCPVersion();

	/**
	 * Method to get the HDCP version currently applied.
	 *
	 * @return HDCP version
	 */
	public int getAppliedHDCPVersion();

	/**
	 * Method to return the color depth.
	 *
	 * @return color depth.
	 */
	public int getColorDepth();

	/**
	 * Method to return the Pixel format.
	 *
	 * @return pixel format.
	 */
	public int getPixelFormat();

	/**
	 * Method to get the device supported audio formats
	 *
	 * @return supported audio formats{@link com.nds.epg.diagnostics.EDIDDiagnostics.java}
	 */
	public int[] getAudioFormats();

	}
