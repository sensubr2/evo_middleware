//[FEATURE_GENIE_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.geniesupport
 *  File Name           :  MediaConnectionImpl.java
 *  Author              :  Thangarasu K
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.geniesupport;

import com.nds.epg.geniesupport.MediaConnection;

public class MediaConnectionImpl implements MediaConnection {

	/* Front end device type */
	private int frontEndDeviceType;
	
	public MediaConnectionImpl(){
		/* Initialized with invalid value 0xFE */
		this.frontEndDeviceType = 0xFE;
	}
	
	/**
	 * @return the frontEndDeviceType {@link com.nds.epg.system.transportstream.FrontEndType}
	 */
	public int getFrontEndDeviceType() {
		return this.frontEndDeviceType;
	}

}
//[FEATURE_GENIE_SUPPORT_END]//