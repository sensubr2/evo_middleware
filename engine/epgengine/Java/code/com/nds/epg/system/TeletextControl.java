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
 *  File Name           :  TeletextControl.java                   				*
 *  Author              :  Pramod K                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Teletext Control settings	    *
 *  					  					                                	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jan 20 2008 16:14:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The TeletextControl provides an interface to perform the settings for the Teletext, such as the ON/OFF, 
 * the transperancy level and so on.
 */
public interface TeletextControl {
	/**
	 * Switches the Teletext Magazine Player  to ON or OFF. Subtitle display should be switched OFF before enabling Teletext display. 
	 * 
	 * @param teletextMode	 
	 * 			The teletext mode i.e. ON/OFF
	 *  			
	 * @throws ControlException
	 * 			if the current service doesn't have the teletext module
	 */
	public abstract void enableDisplayTeletext(boolean teletextMode)throws ControlException;
	
	/**
	 * Sends the necessary key to the Teletext module for page navigations
	 * 
	 * @param keyToSend
	 * 			The key event which is to be sent by EPG to the Teletext module while the Teletext Magazine player is active for navigation
	 * 
	 * @throws ControlException
	 * 			if the invalid key is sent
	 * 
	 */
	public abstract void sendTeletextKey(int keyToSend) throws ControlException;
	
	/**
	 * Sets the transparency level of the OSD display so that the display of teletext mixes with the video in the background. 
	 * 
	 * @param transparencyLevel
	 * 			The level of transparency in which the Video should blend with the OSD during Teletext display.Value: 0x00 – 0xFF (0x00 – Fully transparent with the video, 0xFF – Opaque)
	 * 
	 * @throws ControlException
	 * 			if the operation failed
	 * 
	 * @throws	InvalidParameterException
	 * 			if the transparency level is invalid
	 */
	public abstract void setTeletextTransparencyLevel(int transparencyLevel) throws ControlException, InvalidParameterException;
	
}
