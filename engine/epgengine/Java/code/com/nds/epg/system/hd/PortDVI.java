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
 *  File Name           :  PortDVI.Java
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
 * DVI Port
 */
public interface PortDVI extends HDPort {

	/**
	 * Test if a display device is connected to the DVI port specified NOTE:
	 * only supported DVI/HDMI
	 * 
	 * @return a boolean indicating device connected or not
	 *
	 * @throws HDException
	 *             when unable to retrieve the device connection status
	 */
	public boolean isDeviceConnected()throws HDException;
	
}
