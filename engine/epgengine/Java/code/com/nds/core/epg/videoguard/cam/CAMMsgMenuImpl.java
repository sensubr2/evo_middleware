/********************************************************************************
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
 *  Task/Module Name    :  com.nds.core.epg.cam									*
 *  File Name           :  CAMMsgMenuImpl.java     								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  CAM Message of type MENU or LIST	          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:48  $ 	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_CAM_START]//

package com.nds.core.epg.videoguard.cam;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.cam.CAMException;
import com.nds.epg.videoguard.cam.CAMMsgMenu;

public class CAMMsgMenuImpl extends CAMMsgImpl implements CAMMsgMenu {

	public CAMMsgMenuImpl(int msgID, int msgType, int menuSize)
			throws InvalidParameterException, CAMException {

		super(msgID, msgType);
		messages = new String[menuSize];

		if (natGetMsgMenu(this, menuSize) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_GET_FAILED);
		}

	}

	public void setSelectedIndex(int action, int index)
			throws InvalidParameterException, CAMException {
		/*
		 * The first three indices are pre-defined, Heading, Sub-Heading and
		 * Bottom text. These indices should not be passed to set the response
		 */
		if ((index < 3) || (index > (messages.length - 1))) {
			throw new InvalidParameterException(0);
		}

		/* Response to Menu Message is a index that 1 based so index - 2 */
		if (natSetMenuResponse(action, index - 2, msgID) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_RESPONSE_FAILED);
		}
	}

	private static native int natGetMsgMenu(CAMMsgMenuImpl msgMenu, int menuSize);

	private static native int natSetMenuResponse(int action, int index,
			int msgID);
}
//[FEATURE_CAM_END]//
