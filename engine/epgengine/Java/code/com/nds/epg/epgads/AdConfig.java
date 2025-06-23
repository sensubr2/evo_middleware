/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DynamicLite                                          *
 *  Task/Module Name    :  com.nds.epg.epgads                                   *
 *  File Name           :  AdConfig.java                                     *
 *  Author              :  Sindhu Raj G                                         *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting Ad configuration           *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.epgads;

/**
 * AdConfig is the Interface for getting Ad configuration.
 */
public interface AdConfig {
   /**
     * Method to know if ad data need to be acquired during boot up or not.
     * The default value will be read from client macro(CLIENT_AD_ACQUISITION_REQUIRED_ON_BOOT_UP).
     *
     * @return True if there is image to acquire.<br>
     *		      False if no image to acquire.
     */
    public boolean isAdAcquisitionRequiredOnBootup();
    
	/**
	 * Method to set the Bootup/Welcome AD Duration.
	 * 
	 * @param int: Duration that the Bootup AD should be presented to the User.
	 *        It shall be in Seconds.
	 * 
	 * @throws IllegalArgumentException
	 *             If the Bootup AD duration is less than or equal to 0.
	 * 
	 */
	public void setBootupAdDuration(int duration)
			throws IllegalArgumentException;

	/**
	 * Method to get the Bootup/Welcome AD Duration as set by User earlier.
	 * 
	 * @return int:Returns the Duration that the Bootup Ad shall be presented to
	 *         the User.
	 * 
	 */
	public int getBootupAdDuration();
}

