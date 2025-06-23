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
 *  File Name           :  HardwareDiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;

/**
 * The <code>HDDiagnostics</code> interface provides methods to get the
 * diagnostics information associated with a specific HD port
 */
public interface HDDiagnostics{
	
	/**
	 * Constants for Connection Status
	 */
	/**
	 * Constant used for no device is connected to this output port
	 */
	public static final byte HD_NO_CONNECTION = 0;
	
	/**
	 * A device is connected to this port and is functioning as a sink. i.e
	 * it is not routing the content to further downstream devices.
	 */
	public static final byte HD_DEVICE_CONNECTED_NOT_REPEATER = 1;
	
	/**
	 * A device is connected to the port and it is acting as a repeater i.e
	 * it is routing the content to further downstream devices.
	 */
	public static final byte HD_DEVICE_CONNECTED_REPEATER = 2;
	
	/**
	 * Constants for HDCP sink status
	 */
	/**
	 * The sink device does not support HDCP content protection.
	 */
	public static final byte HD_NON_HDCP_DEVICE = 0;
	/**
	 * The sink device will support HDCP content protection
	 */
	public static final byte HD_COMPLIANT_HDCP_DEVICE = 1;
	
	/**
	 * Gives the connection status for an output port
	 * 
	 * @return the connection status that can be one of HD_NO_CONNECTION or
	 *    HD_DEVICE_CONNECTED_NO_REPEATER or HD_DEVICE_CONNECTED_REPEATER
	 */
	public byte getConnectionStatus();

	/**
	 * Determines if the video output is currently encrypted
	 * 
	 * @return TRUE if the video ouput is currently encrypted else FALSE
	 */
	public boolean isHdcpEnabled();

	/**
	 * Gets the sink status of the display device i.e whether it
	 * supports content protection or not
	 * 
	 * @return a byte indicating the HDCP sink status
	 */
	public byte getSinkStatus();

	/**
	 * Get the number of horizontal video lines in the output.
	 * Eg: 480, 720, 1080 etc
	 * 
	 * @return number of horizontal video lines
	 */
	public int getVideoHorizontalLines();
	
	/**
	 * Get the pixels per horizontal scan line
	 * 
	 * @return number of pixels per horizontal line
	 */	
	public int getVideoVerticalLines();
	
	/**
	 * Get the number of frames/fields per second in the video output.
	 * Fields per second for interlaced mode and frames per second for
	 * progressive mode
	 * 
	 * @return number of frames/fields per second in the video output
	 */
	public short getVideoScanRate();
	/**
	 * Get the aspect ration for the video output
	 * 
	 * @return aspect ratio for the video output
	 * @see com.nds.epg.system.hd.HDConstant
	 */
	public byte getVideoAspectRatio();
	
	/**
	 * Determines if the output video is progressive or interlaced
	 * 
	 * @return TRUE if the video mode is progressive, FALSE if interlaced
	 */
	public boolean IsVideoProgressive();
	
	
}