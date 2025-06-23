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
 *  File Name           :  PortHDMI.Java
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
 * This interface provides the basic functionality of High Definition 
 * HDMI Port
 */
public interface PortHDMI extends HDPort {
	
	/**
	 * Test if a display device is connected to the HDMI port specified NOTE:
	 * only supported HDMI/DVI
	 * 
	 * @return a boolean indicating device connected or not
	 * @throws HDException
	 *             when unable to retrieve the device connection status
	 */
	 
	public boolean isDeviceConnected() throws HDException;

	/**
	 * This API allows the application to query the current copy protection
	 * status on a video output port. The ‘normal’ states are that the link is
	 * encrypted or not encrypted. It is also possible that authentication may
	 * have failed (because the display device is included in a revocation list
	 * for example) or that the authentication process is still taking place.
	 * 
	 * @return the copy protection status
	 * @see com.nds.epg.system.hd.HDCPEventListener 
	 */
	public int getCopyProtectionStatus() throws HDException;
}
