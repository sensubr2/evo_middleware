//[FEATURE_MEDIA_GATEWAY_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : Cisco Video Technology             		*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamFollowMeInfoImpl.java    						*
 *  Author              :  Surendra Singh	                                   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class implemenents Stream Follow Me information		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamFollowMeInfo;

public class StreamFollowMeInfoImpl implements StreamFollowMeInfo {
	private int position = 0;

	private int isInitiated = 0;

	public StreamFollowMeInfoImpl() {
		this.position = 0;
		this.isInitiated = 0;
	}

	public boolean isFollowMeInitiated() {
		return (this.isInitiated != 0) ? true : false;
	}

	public int getFollowMePosition() throws StreamException {
		if (this.isInitiated == 0) {
			throw new StreamException(StreamException.GET_FAILED);
		}
		return this.position;
	}
}
//[FEATURE_MEDIA_GATEWAY_END]//