//[FEATURE_MEDIA_GATEWAY_START]//
/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	:  NDS EPG Engine
 *  Task/Module Name    	:  com.nds.core.epg.diagnostics
 *  File Name           	:  MediaGatewayClientInfo.java
 *  Author              	:  Gaurav B
 *  Originated          	:
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.MediaGatewayClientInfo;

public class MediaGatewayClientInfoImpl implements MediaGatewayClientInfo {

	private String clientIP;

	private String clientID;

	public String getIp() {
		return this.clientIP;
	}

	public String getId() {
		return this.clientID;
	}
	
	public Locator getLocator() {
		int locType = natGetLocatorType(this.clientID);
		Locator locator = null;
		if (locType == Locator.LOCATOR_TYPE_DVB_EVENT) {
			locator = new DVBEventLocatorImpl();

			if(natGetLocator(this.clientID, locator) != JNI.OK)
			{
				locator = null;
			}
		}

		return locator;
	}

	/********************** Native Functions ************************/
	private static native int natGetLocator(String clientID,
			Locator dvbEventLocator);

	private static native int natGetLocatorType(String clientID);
}
//[FEATURE_MEDIA_GATEWAY_END]//
