/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  BlockedChannelStatusEventImpl.java                   *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with blocked event                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.BlockedChannelStatusEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;

public class BlockedChannelStatusEventImpl extends CADRMStatusEventImpl implements
		BlockedChannelStatusEvent {

	protected BlockedChannelStatusEventImpl() {
		super();
	}

	protected BlockedChannelStatusEventImpl(final int contextID)
			throws PlayerContextException {
		super(contextID);
		if (JNI.OK != natGetBlockedStatus(contextID)) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
	}

	public int getType() {
		return PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS;
	}

	private native int natGetBlockedStatus(int contextID);
}
