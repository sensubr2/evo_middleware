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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  EDIDDiagnosticsImpl.java
 *  Author              :  Venkata G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.diagnostics;


import com.nds.core.epg.system.hd.HDResInfoImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.EDIDDiagnostics;
import com.nds.epg.system.hd.HDCPEventListener;
import com.nds.epg.system.hd.HDResInfo;

/**
 * The <code>EDIDDiagnostics</code> interface provides methods to get
 * the diagnostics information related Extended Device Identification Data(EDID)
 */

public final class EDIDDiagnosticsImpl implements EDIDDiagnostics {


	private HDResInfoImpl[] videoMode;

	private String model;

	private String name;

	private String manufacturer;

	private int[] audioFormats;

	private int  HDCPStatus;

	private int  hdcpVersion;

	private int appliedHdcpVersion;

	private int deviceConnectionStatus;

	private int numberofSupportedVideoModes;

	private int colorDepth;

	private int pixelFormat;


	/**
	 * Constucts a <code>EDIDDiagnosticsImpl</code>
	 */
	public EDIDDiagnosticsImpl() throws DiagnosticsException {
		this.model =null;
		this.name = null;
		this.manufacturer = null;
		this.audioFormats = null;
		this.colorDepth = 0;
		this.pixelFormat = 0;
		this.HDCPStatus = HDCPEventListener.HDCP_AUTHENTICATE_ERROR;
		this.hdcpVersion = 0;
		this.appliedHdcpVersion = 0;
		this.deviceConnectionStatus = HDMI_DEVICE_NOT_CONNECTED;
		this.videoMode = new HDResInfoImpl[MAX_VIDEO_MODES_SUPPORTED];
		for (int i = 0; i < this.videoMode.length; i++) {
			this.videoMode[i] = new HDResInfoImpl();
		}
		if(natGetEDIDDiagnostics(this) != JNI.OK) {
				throw new DiagnosticsException(0,"Getting EDID Diagnostics Failed");
		}
	}

	/**
	 * Get the Device Model Number
	 * @return Model Number
	 */
	public String getModel() {
		return this.model ;
	}

	/**
	 * Get the Device Name
	 * @return Monitor Name
	 */
	public String getName() {
		return this.name;
	}

	/**
	 * Get the Device Manufacturer Name
	 * @return Manufacturer Name
	 */
	public String getManufacturerName() {
		return this.manufacturer;
	}

	/**
	 * Get the Device HDCP status
	 * @return HDCP status {@link com.nds.epg.system.hd.HDCPEventListener}
	 */
	public int getStatus() {
		return this.HDCPStatus;
	}

	/**
	 * Get the Device Supported Video Modes
	 * @return Supported Video Modes{@link com.nds.epg.system.hd.HDConstant}
	 */
	public HDResInfo[] getSupportedVideoModes() {
		return this.videoMode;
	}

	/**
	 * Get the Number of upported Video Modes
	 * @return Number of upported Video Modes
	 */
	public int getNumberofSupportedVideoModes() {
		return this.numberofSupportedVideoModes;
	}

	/**
	 * Get the Device Connection Status
	 * @return Connection Status
	 */
	public int getConnectionStatus() {
		return this.deviceConnectionStatus;
	}

	public int getHDCPVersion() {
		return this.hdcpVersion;
	}

	public int getAppliedHDCPVersion() {
		return this.appliedHdcpVersion;
	}

	public int getColorDepth() {
		return this.colorDepth;
	}

	public int getPixelFormat() {
		return this.pixelFormat;
	}

	public int[] getAudioFormats() {
		return this.audioFormats;
	}

	 private static native int natGetEDIDDiagnostics(EDIDDiagnosticsImpl edid_diags);

}
//[FEATURE_HDSUPPORT_END]//

