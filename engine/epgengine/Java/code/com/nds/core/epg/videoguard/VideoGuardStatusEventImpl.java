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
 *  File Name           :  VideoGuardStatusEventImpl.java                       *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with VideoGuardStatusEvent         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardStatusEvent;

public abstract class VideoGuardStatusEventImpl implements VideoGuardStatusEvent {
	
	protected int messageNumber;
	
	public VideoGuardStatusEventImpl(final int messageID) {
		this.messageNumber = messageID ;
	}

	public VideoGuardMessage getMessage() {
		return new VideoGuardMessageImpl(this.messageNumber);
	}	

}
