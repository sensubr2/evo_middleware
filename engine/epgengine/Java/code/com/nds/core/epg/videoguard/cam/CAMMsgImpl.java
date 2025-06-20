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
 *  File Name           :  CAMMsgEnquiryImpl.java     							*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  CAM Message of type enquiry		          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:46  $ 	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_CAM_START]//

package com.nds.core.epg.videoguard.cam;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.videoguard.cam.CAMMsg;

public class CAMMsgImpl implements CAMMsg {

	protected String[] messages;

	protected int msgID;

	protected int msgType;

	public CAMMsgImpl(int msgID, int msgType) throws InvalidParameterException {

		if ((msgID < 0) || (msgType < CAMMsg.MESSAGE_TYPE_ENQUIRY)
				|| (msgType > CAMMsg.MESSAGE_TYPE_REMOVE)) {
			throw new InvalidParameterException(0);
		}
		this.msgID = msgID;
		this.msgType = msgType;
	}

	public int getMsgID() {
		return msgID;
	}

	public int getType() {
		return msgType;
	}

	public String[] getMessages() {
		return messages;
	}
}
//[FEATURE_CAM_END]//
