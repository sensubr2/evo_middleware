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
 *  File Name           :  CAMMsg.java    										*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for CAM Messages							*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

/**
 * This interface denotes a CAM Message received from CAM Module. It can be
 * Message of type Menu, List or Enquiry or Remove.
 */
public interface CAMMsg {

	/**
	 * CAM message of type enquiry.
	 */
	public static final int MESSAGE_TYPE_ENQUIRY = 1;

	/**
	 * CAM message of type List.
	 */
	public static final int MESSAGE_TYPE_LIST = 2;

	/**
	 * CAM Message of type Menu.
	 */
	public static final int MESSAGE_TYPE_MENU = 3;

	/**
	 * CAM Message of type Remove. The application should remove the last CAM
	 * message when this message is received.
	 */
	public static final int MESSAGE_TYPE_REMOVE = 4;

	/**
	 * This determines whether the response set using
	 * <code>setSelectedIndex</code> or <code>setMessage</code> is to be
	 * ignored.
	 */
	public static final int MESSAGE_RESPONSE_NO_ACTION = 0;

	/**
	 * This determines whether the response set using
	 * <code>setSelectedIndex</code> or <code>setMessage</code> is to be
	 * considered.
	 */
	public static final int MESSAGE_RESPONSE_ACTION = 1;

	/**
	 * Get the type of CAM Message
	 * 
	 * @return MESSAGE_TYPE_ENQUIRY, MESSAGE_TYPE_LIST, MESSAGE_TYPE_MENU or
	 *         MESSAGE_TYPE_REMOVE.
	 */
	public int getType();

	/**
	 * Get the list of messages(text) to be shown to viewer for this message.
	 * For Menu/List it can be a heading, sub-heading, bottom-text or list
	 * items. For enquiry it can be a caption for text input.
	 * 
	 * @return list of messages.
	 * 
	 */
	public String[] getMessages();

}
