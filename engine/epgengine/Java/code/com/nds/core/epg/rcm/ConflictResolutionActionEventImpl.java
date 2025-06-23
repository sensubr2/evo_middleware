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
 *  File Name           :  ConflictResolutionActionEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict resolution response event 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictResolutionActionEvent;

public class ConflictResolutionActionEventImpl implements
		ConflictResolutionActionEvent {
	private int actionStatus;
	private int conflictResolutionStatus;
	private int requestTag;

	/*
	 * Constructor used to notify response event to application
	 */
	ConflictResolutionActionEventImpl(final int requestTag, final int actionStatus,
			final int resolutionStatus) {
		this.actionStatus = actionStatus;
		this.conflictResolutionStatus = resolutionStatus;
		this.requestTag = requestTag;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getEventType()
	 */
	public int getEventType() {
		return ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getConflicActionStatus()
	 */
	public int getConflicActionStatus() {
		return this.actionStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.rcm.ConflictResolutionActionEvent#getConflictResolutionStatus
	 * ()
	 */
	public int getConflictResolutionStatus() {
		return this.conflictResolutionStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getRequestTag()
	 */
	public int getRequestTag() {
		return this.requestTag;
	}

}
