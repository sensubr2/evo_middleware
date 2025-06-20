//[FEATURE_MEDIA_EXTENDER_START]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO systems			                *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  UPNPStatusEventImpl.java                             *
 *  Author              :  Kunal Kishor                                         *
 *******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.UPNPStatusEvent;

public class UPNPStatusEventImpl implements UPNPStatusEvent {

	/* private variable to store status of UPNP status */
	private int status;

	/* Constructor */
	UPNPStatusEventImpl(int status) {
		this.status = status;
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.epg.system.UPNPStatusEvent#getStatus()
	 */
	public int getStatus() {
		return status;
	}

}
//[FEATURE_MEDIA_EXTENDER_END]// || //[FEATURE_MEDIA_GATEWAY_CLIENT_END]//