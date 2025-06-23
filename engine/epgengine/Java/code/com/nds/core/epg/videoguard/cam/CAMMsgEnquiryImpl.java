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
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.cam.CAMException;
import com.nds.epg.videoguard.cam.CAMMsg;
import com.nds.epg.videoguard.cam.CAMMsgEnquiry;

public class CAMMsgEnquiryImpl extends CAMMsgImpl implements CAMMsgEnquiry {

	private int responseLength;

	private int hiddenFlag;

	public CAMMsgEnquiryImpl(int msgID, int msgType)
			throws InvalidParameterException, CAMException {
		super(msgID, msgType);

		/* vector of size one, holds caption text only */
		this.messages = new String[1];
		if (natGetMsgEnquiry(this) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_GET_FAILED);
		}
	}

	public int getResponseLength() {
		return responseLength;
	}

	public boolean isHidden() {
		if (hiddenFlag != JNI.FALSE) {
			return true;
		}

		return false;
	}

	public void setMessage(int action, String message)
			throws InvalidParameterException, CAMException {
		if ((message == null)
				|| ((action != CAMMsg.MESSAGE_RESPONSE_ACTION) && (action != CAMMsg.MESSAGE_RESPONSE_NO_ACTION))) {
			throw new InvalidParameterException(0);
		}

		if (natSetEnquiryResponse(action, message, msgID) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_RESPONSE_FAILED);
		}

	}

	public static native int natGetMsgEnquiry(CAMMsgEnquiryImpl camMsgEnquiry);

	public static native int natSetEnquiryResponse(int action, String message,
			int msgID);

}
//[FEATURE_CAM_END]//
