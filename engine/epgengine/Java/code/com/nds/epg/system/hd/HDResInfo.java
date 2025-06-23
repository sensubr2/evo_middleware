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
 *  File Name           :  HDResInfo.Java
 *  Author              :  Preethi CN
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
 * This interface provides the basic functionality of High Definition Resolution
 * information. The object of this class can be used to set / get resolutions
 * from HDPort
 */
public interface HDResInfo {

	
	/**
	 * Returns the resolution value associated with the HDResInfo 
	 * object
	 * @return integer value representing the resolution value
	 */
	public int getResolution();

	/**
	 * Sets the resolution value for the HDResInfo object
	 * @param resolution resolution value for the HDResInfo object
	 * @see com.nds.epg.system.hd.HDConstant
	 */
	public void SetResolution(int resolution);

	/**
	 * Returns the refresh rate associated with the HDResInfo 
	 * object
	 * @return integer value representing the refresh rate
	 */
	public int getRefreshRate();

	/**
	 * Sets the refresh rate value for the HDResInfo object
	 * 
	 * @param refreshrate refresh rate value for the HDResInfo object
	 * @see com.nds.epg.system.hd.HDConstant
	 *  
	 */
	public void setRefreshRate(int refreshrate);

	/**
	 * Returns a bool indicating if the resolution is the optimal resolution for
	 * the HDMI sink device. This interface to be used only while getting the
	 * supported resolutions from the sink device
	 * @return a boolean indicating if the resolution is the optimal one or not	 
	 */
	public boolean isDefaultResoulution();	
	
	/**
	 * Set the resolution as the preferred resolution by the user. This
	 * is used before calling the SetPreferredResolution for any port.
	 * @param isPreferred is set to TRUE if the resolution is to be set
	 *         as preferred, else FALSE
	 */
	public void setAsPreferred(boolean isPreferred);
	

}