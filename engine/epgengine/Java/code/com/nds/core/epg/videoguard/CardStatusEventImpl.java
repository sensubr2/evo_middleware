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
 *  File Name           :  CardStatusEventImpl.java                             *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with CardStatusEvent		        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.CardStatusEvent;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardStatusEvent;

public class CardStatusEventImpl extends VideoGuardStatusEventImpl implements
		CardStatusEvent {

	private int cardStatus;
	private int messageNumber;

	protected CardStatusEventImpl(final int status, final int messageID)
			throws VideoGuardException {
		super(messageID);
		this.cardStatus = status;
		this.messageNumber = messageID;
	}

	public int getType() {
		return VideoGuardStatusEvent.EVENT_TYPE_CARD_STATUS;
	}

	public VideoGuardMessage getMessage() {
		return new VideoGuardMessageImpl(this.messageNumber);
	}

	public int getStatus() {
		return this.cardStatus;
	}
}
