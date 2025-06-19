/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictCheckActionEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict check response event 
 *
 ******************************************************************************/

package com.nds.core.epg.rcm;

import com.nds.epg.appbase.JNI;
import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictCheckActionEvent;
import com.nds.epg.rcm.ConflictStatus;

/* Impl class for ConflictCheckActionEvent*/
public class ConflictCheckActionEventImpl implements ConflictCheckActionEvent {

	private ConflictStatusImpl[] conflictStatus;
	private int conflictActionStatus;
	private int requestTag;

	/*
	 * Constructor to create check response event in case of response received
	 * from urcm
	 */
	ConflictCheckActionEventImpl() {
		/* Default Constructor */
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getRequestTag()
	 */
	public int getRequestTag() {
		return this.requestTag;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getEventType()
	 */
	public int getEventType() {
		return ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getConflicActionStatus()
	 */
	public int getConflicActionStatus() {
		return this.conflictActionStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictCheckActionEvent#getConflictStatus()
	 */
	public ConflictStatus[] getConflictStatus() {
		return this.conflictStatus;
	}

	/* Private method to get the status from App Engine cache */
	void getConflictStatusFromNativeCache(final int requestTag, final int requestStatus,
			final int targetCount) {
		this.requestTag = requestTag;/* Unique request tag */
		this.conflictActionStatus = requestStatus; /* Status of request */
		
		if ((this.conflictActionStatus == ConflictActionEvent.CONFLICT_ACTION_STATUS_SUCCESS)
				&& (targetCount > 0)) {
			this.conflictStatus = new ConflictStatusImpl[targetCount];

			for (int i = 0; i < targetCount; i++) {
				this.conflictStatus[i] = new ConflictStatusImpl();
			}
			if (JNI.OK != natGetConflictCheckActionStatus(this.conflictStatus,
					this.requestTag)) {
				/*
				 * Making the list to null as native call fails, Just for error
				 * handling. Its should not fails usually
											 */
				this.conflictStatus = null;
			}
		} else {
			this.conflictStatus = null;/* Return null if check action fails */
		}
	}

	/* Native method to get the list of status for each target */
	public native int natGetConflictCheckActionStatus(
			ConflictStatusImpl [] conflictStatus, int requestTag);
}
