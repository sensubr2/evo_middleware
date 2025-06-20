//[FEATURE_DRM_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  OTTDrm                                               *
 *  Task/Module Name    :  com.nds.core.epg.videoguard                       	*
 *  File Name           :  SACStatusEventImpl.java                              *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with VideoGuardStatusEvent         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.SACStatus;
import com.nds.epg.videoguard.SACStatusEvent;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardStatusEvent;

public class SACStatusEventImpl extends VideoGuardStatusEventImpl
		implements SACStatusEvent {

	private SACStatus sacStatus;
	
	protected SACStatusEventImpl(final int status, final int messageID)
			throws VideoGuardException {
		super(messageID);
		this.sacStatus = new SACStatusImpl(status);		
	}

	public int getType() {
		return VideoGuardStatusEvent.EVENT_TYPE_SAC_STATUS;
	}

	public SACStatus getStatus() {
		return this.sacStatus;
	}
}

//[FEATURE_DRM_SUPPORT_END]//

