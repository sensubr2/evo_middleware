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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.cam										*
 *  File Name           :  CAMMsgEnquiry.java   								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  CAM Message of type ENQUIRY							*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * A CAM Message of type Enquiry. It can have a caption and a mechanism for text
 * input from viewer etc.
 * 
 */
public interface CAMMsgEnquiry extends CAMMsg {

	/**
	 * Get the maximum allowable length of viewer response.
	 * 
	 * @return max response length.
	 */
	public int getResponseLength();

	/**
	 * Determine whether the user response is to be hidden, e.g. in case of
	 * password entry the actual user input is not to be shown.
	 * 
	 * @return true if the response is to be hidden, false otherwise.
	 */
	public boolean isHidden();

	/**
	 * Set the user response with CAM.
	 * 
	 * @param action
	 *            MESSAGE_RESPONSE_NO_ACTION or MESSAGE_RESPONSE_ACTION,
	 *            determines whether the response is to be considered or
	 *            ignored.
	 * @param message
	 *            the message string input by viewer.
	 * 
	 * @throws InvalidParameterException
	 * @throws CAMException 
	 */
	public void setMessage(int action, String message)
			throws InvalidParameterException, CAMException;
}