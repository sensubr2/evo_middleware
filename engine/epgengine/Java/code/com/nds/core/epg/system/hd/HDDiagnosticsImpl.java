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
//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.hd.HDDiagnostics;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.VideoOutputGroup;

/**
 * The implemenation of <code>HDDiagnostics</code> interface provides methods
 * to get all the diagnostics information related to HD.
 */
public final class HDDiagnosticsImpl implements HDDiagnostics {

	/**
	 * This field indicates whether HD device is connected or not.
	 */
	private int connectionStatus;

	/**
	 * This field indicates HDCP enable status
	 */
	private int hdcpEnabled;

	/**
	 * This field indicates whether device supports copy protection or not
	 */
	private int hdcpSinkStatus;

	/**
	 * This field indicates number of horizantal lines
	 */
	private int videoHorzLines;

	/**
	 * This field indicates number of vertical lines
	 */
	private int videoVertLines;

	/**
	 * This field indicates the number of frames/fields per second in the video
	 * output.
	 */
	private int scanRate;

	/**
	 * This field indicates the aspect ratio in the video output.
	 */
	private int aspectRatio;

	/**
	 * This field indicates whether the video is progressive or not
	 */
	private int isProgressive;

	/**
	 * Default constructor
	 */
	public HDDiagnosticsImpl() {
		connectionStatus 	= HD_NO_CONNECTION;
		hdcpEnabled 		= JNI.FALSE;
		hdcpSinkStatus 		= HD_NON_HDCP_DEVICE;
		videoHorzLines 		= -1;
		videoVertLines 		= -1;
		scanRate 			= 0;
		aspectRatio 		= VideoOutputGroup.ASPECT_RATIO_4_3;
		isProgressive 		= JNI.FALSE;
	}

	public HDDiagnosticsImpl(final byte hdPort) throws HDException {
		if (natGetHDPortDiagnostics(hdPort, this) == JNI.ERROR) {
			throw new HDException(HDException.HD_DIAGNOSTIC_INFO_ERROR);
		}
	}

	/**
	 * Gives the connection status for an output port
	 * 
	 * @return the connection status that can be one of HD_NO_CONNECTION or
	 *         HD_DEVICE_CONNECTED_NO_REPEATER or HD_DEVICE_CONNECTED_REPEATER
	 */
	public byte getConnectionStatus() {
		return (byte) connectionStatus;
	}

	/**
	 * Determines if the video output is currently encrypted
	 * 
	 * @return TRUE if the video ouput is currently encrypted else FALSE
	 */
	public boolean isHdcpEnabled() {
		return (this.hdcpEnabled == JNI.TRUE);
	}

	/**
	 * Gets the sink status of the display device i.e whether it supports
	 * content protection or not
	 * 
	 * @return a byte indicating the HDCP sink status
	 */
	public byte getSinkStatus() {
		return (byte) hdcpSinkStatus;
	}

	/**
	 * Get the number of horizontal video lines in the output. Eg: 480, 720,
	 * 1080 etc
	 * 
	 * @return number of horizontal video lines
	 */
	public int getVideoHorizontalLines() {
		return videoHorzLines;
	}

	/**
	 * Get the pixels per horizontal scan line
	 * 
	 * @return number of pixels per horizontal line
	 */
	public int getVideoVerticalLines() {
		return videoVertLines;
	}

	/**
	 * Get the number of frames/fields per second in the video output. Fields
	 * per second for interlaced mode and frames per second for progressive mode
	 * 
	 * @return number of frames/fields per second in the video output
	 */
	public short getVideoScanRate() {
		return (short) scanRate;
	}

	/**
	 * Get the aspect ration for the video output
	 * 
	 * @return aspect ratio for the video output
	 * @see com.nds.epg.system.hd.HDConstant
	 */
	public byte getVideoAspectRatio() {
		return (byte) aspectRatio;
	}

	/**
	 * Determines if the output video is progressive or interlaced
	 * 
	 * @return TRUE if the video mode is progressive, FALSE if interlaced
	 */
	public boolean IsVideoProgressive() {
		return (this.isProgressive == JNI.TRUE);
	}

	/************************************** Native Declaration ***************************************/
	
	/**
	 * Native method to get the HDDiagnostics object.
	 * 
	 * @param port
	 * @param HDDiag_Status
	 * @return JNI.OK for successfull retrival, JNI.ERROR otherwise
	 */
	protected  static native int natGetHDPortDiagnostics(byte port,
			HDDiagnostics HDDiag_Status);

}
//[FEATURE_HDSUPPORT_END]//

