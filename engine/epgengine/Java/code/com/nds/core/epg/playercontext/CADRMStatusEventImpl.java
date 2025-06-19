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
 *  Project Name        :  DRM                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  CADRMStatusEvent.java                       *
 *  Author              :  Bharathi S                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with CA and DRM event status *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.playercontext;

import com.nds.core.epg.videoguard.VideoGuardMessageImpl;
import com.nds.epg.playercontext.CADRMStatusEvent;
import com.nds.epg.videoguard.VideoGuardMessage;

public abstract class CADRMStatusEventImpl extends PlayerContextEventImpl
		implements CADRMStatusEvent {

	protected int messageNumber;
	protected int encryptionType;

	protected CADRMStatusEventImpl() {
		this.messageNumber = VideoGuardMessage.UNKNOWN;
	}

	protected CADRMStatusEventImpl(final int contextID) {
		super(contextID);
		this.messageNumber = VideoGuardMessage.UNKNOWN;
	}

	protected CADRMStatusEventImpl(final int contextID, final int messageNum) {
		super(contextID);
		this.messageNumber = messageNum;
	}

	public VideoGuardMessage getMessage() {
		return new VideoGuardMessageImpl(this.messageNumber);
	}

	public int getContentProtectionScheme() {
		return encryptionType;
	}
}
