/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ScreenSaverSettings.java                   			*
 *  Author              :  VijayP                                          		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to set & get Screen Saver settings.  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   		$ 								*
 *                                                                             	*
 ****************************************************************************** */
 
package com.nds.epg.system;


/**
 * <code> ScreenSaverSettings </code>Interface to control the Screensaver settings.
 * <p>
 * This interface provides APIs to retreive or change the screensaver settings.
 * </p>
 * 
 */

public interface ScreenSaverSettings {
	/**
	 * Method to know whether Screen Saver is enabled or not
	 *
	 * @return boolean: true - If Screensaver is enabled
	 *					false otherwise.
	 */
	public boolean isScreenSaverEnabled();

	/**
	 * Method to enable / disable Screen Saver.
	 * 
	 * @param boolean enable - true for enabling
	 *							false for disabling
	 */
	public void enableScreenSaver(boolean enable); 

	/**
	 * Gets the Screensaver Timeout duration from NVRAM. 
	 * 
	 * @return int: Timeout duration.
	 */
	public int getTimeOut();

	/**
	 * Sets the Screensaver Timeout duration to NVRAM. 
	 * 
	 * @param int: Timeout duration
	 *
	 * @throws IllegalArgumentException
	 *             If the parameter is invalid.  
	 */
	public void setTimeOut(int duration)
			throws IllegalArgumentException;

	/**
	 * Gets the Screensaver Type from NVRAM. 
	 * 
	 * @return int: Screensaver Type.
	 */
	public int getType();

	/**
	 * Sets the Screensaver Type to NVRAM. 
	 * 
	 * @param int: Screensaver Type
	 *
	 * @throws IllegalArgumentException
	 *             If the parameter is invalid.  
	 */
	public void setType(int type)
			throws IllegalArgumentException;
}

