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
 *  File Name           :  CASystemStatusEventImpl.java                         *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with VideoGuardStatusEvent         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.CASystemStatusEvent;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardStatusEvent;

public class CASystemStatusEventImpl extends VideoGuardStatusEventImpl
		implements CASystemStatusEvent {

	private int caStatus;
	private int messageNumber;

	protected CASystemStatusEventImpl(final int status, final int messageID)
			throws VideoGuardException {
		super(messageID);
		this.caStatus = status;
		this.messageNumber = messageID;
	}

	public int getType() {
		return VideoGuardStatusEvent.EVENT_TYPE_CA_SYSTEM_STATUS;
	}

	public VideoGuardMessage getMessage() {
		return new VideoGuardMessageImpl(this.messageNumber);
	}

	public int getStatus() {
		return this.caStatus;
	}
}
