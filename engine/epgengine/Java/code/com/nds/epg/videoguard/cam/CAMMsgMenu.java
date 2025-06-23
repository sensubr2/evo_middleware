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
 *  File Name           :  CAMMsgMenu.java   									*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  CAM Message of type MENU or LIST						*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * A CAM Message of type Menu or List. It can have a heading, sub-heading,
 * footer and a list of items to be displayed.
 */
public interface CAMMsgMenu extends CAMMsg {

	/**
	 * Set the user response for this CAM Message. The index selected is set as
	 * user response with the CAM module for this CAM Message.
	 * 
	 * @param action
	 *            MESSAGE_RESPONSE_NO_ACTION or MESSAGE_RESPONSE_ACTION,
	 *            determines whether the response is to be considered or
	 *            ignored.
	 * @param index
	 * 
	 * @throws InvalidParameterException
	 * @throws CAMException 
	 */
	public void setSelectedIndex(int action, int index)
			throws InvalidParameterException, CAMException;

}
