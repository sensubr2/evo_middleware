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
 *  Task/Module Name    :  com.nds.core.epg.gateway        	                    *
 *  File Name           :  GatewayStatusEventImpl.java                     		*
 *  Author              :  Surendra Singh                                       *
 *******************************************************************************/
package com.nds.core.epg.gateway;

import com.nds.epg.gateway.GatewayStatusEvent;

public class GatewayStatusEventImpl implements GatewayStatusEvent {
	private int status;
	private int reason;

	GatewayStatusEventImpl(int status, int reason) {
		this.status = status;
		this.reason = reason;
	}

	public int getStatus() {
		return this.status;
	}

	public int getReason() {
		return this.reason;
	}
}