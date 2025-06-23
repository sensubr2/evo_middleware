/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDPortEventListener.Java
 *  Author              :  Dipankar Dey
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
 * <code>HDPortEventListener</code> interface provides to the application the
 * different events related to the HDMI connection status. The application
 * needs to register a callback for receiving these notifications
 * 
 */
public interface HDPortEventListener {

	/**
	 * Value for no display is connected
	 */
	public static final int HDMI_DVI_DISCONNECTED = 1;

	/**
	 * Display is connected
	 */
	public static final int HDMI_DVI_CONNECTED = 2;

	/**
	 * The event is generated when the available AV port video modes
	 * (EDID blocks) are ready to be read.
	 */
	public static final int HDMI_DVI_VIDEO_MODES_READY = 3;
	
	/**
	 * The event is generated when the HDR video stream is
	 * not supported by the TV connected .
	 */
	public static final int HDMI_HDR_VIDEO_NOT_SUPPORTED = 4;
	
	/**
	 * Application's derived implementation of this method will be called when a
	 * new HDMI event occurs
	 * 
	 * @param status Indicates the status of the HDMI connection.
	 */
	public void statusChanged(int status);
}
