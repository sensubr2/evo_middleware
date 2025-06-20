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
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  ViewingStatusEventImpl.java                          *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with viewing status                *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.core.epg.videoguard.CAMessageImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.ViewingStatusEvent;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.ContentEncryptionScheme;;

public class ViewingStatusEventImpl extends CADRMStatusEventImpl implements
		ViewingStatusEvent {

	private int viewingProblem;
	private int secondaryViewingProblem;
	private int viewingProbStreamComponentType;

	private native int natGetViewingStatus(int contextID);

	private native int natGetComponentViewingProblem(int contextID,
			int streamComponentType, Integer viewingProblem);

	protected ViewingStatusEventImpl() {
		super();
	}

	protected ViewingStatusEventImpl(final int contextID)
			throws PlayerContextException {
		super(contextID);
		if (JNI.OK != natGetViewingStatus(contextID)) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
	}

	public CAMessage getComponentCAMessage(final int componentType)
			throws PlayerContextException {
		return new CAMessageImpl(getComponentViewingProblem(componentType));
	}

	public int getComponentViewingProblem(final int streamComponentType)
			throws PlayerContextException {
		final Integer viewingProblem = new Integer(0);

		if (JNI.OK != natGetComponentViewingProblem(this.contextID,
				streamComponentType, viewingProblem)) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
		return viewingProblem.intValue();
	}

	public int getCurrentViewingProblemStreamComponentType() {
		return viewingProbStreamComponentType;
	}

	public int getEventSecondaryViewingProblem() {
		return secondaryViewingProblem;
	}

	public int getEventViewingProblem() {
		return viewingProblem;
	}

	public CAMessage getSecondaryComponentCAMessage()
			throws PlayerContextException {

		int[] viewingProblem = new int[1];
		viewingProblem[0] = secondaryViewingProblem;
		try {
			return VideoGuardManager.getInstance().getCAMessage(viewingProblem);
		} catch (VideoGuardException e) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
	}

	public VideoGuardMessage getSecondaryComponentMessage()
			throws PlayerContextException {
		if(this.encryptionType == ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM){
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}			
		return (VideoGuardMessage) this.getSecondaryComponentCAMessage();
	}

	public VideoGuardMessage getComponentMessage(final int componentType)
			throws PlayerContextException {
		return (VideoGuardMessage) this.getComponentCAMessage(componentType);
	}

	public int getType() {
		return PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS;
	}

}
