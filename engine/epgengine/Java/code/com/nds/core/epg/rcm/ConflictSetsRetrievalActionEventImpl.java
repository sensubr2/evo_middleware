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
 *  File Name           :  ConflictSetsRetrievalActionEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict sets retrieval event 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.epg.appbase.JNI;
import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictSet;
import com.nds.epg.rcm.ConflictSetsRetrievalActionEvent;

public class ConflictSetsRetrievalActionEventImpl implements
		ConflictSetsRetrievalActionEvent {
	private ConflictSet [] conflictSet;
	private int actionStatus;
	private int requestTag;
	private int setCount;
	
	/* Default constructor */
	protected ConflictSetsRetrievalActionEventImpl() {
		/* Default constructor */
	}

	/*
	 * Constructor used when async response event notified to application
	 */
	protected ConflictSetsRetrievalActionEventImpl(final int requestTag,
			final int actionStatus, final int count) {

		this.requestTag = requestTag;
		this.actionStatus = actionStatus;
		this.setCount = count;
		/*
		 * conflictSet will be filled on need basic from Native, as its cache
		 * data
		 */
		this.conflictSet = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getEventType()
	 */
	public int getEventType() {
		return ConflictActionEvent.CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE;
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
	 * @see com.nds.epg.rcm.ConflictSetsRetrievalActionEvent#getConflictSets()
	 */
	public ConflictSet[] getConflictSets() {
		if ((ConflictActionEvent.CONFLICT_ACTION_STATUS_SUCCESS == this.actionStatus)
				&& (null == this.conflictSet) && (0 < this.setCount)) {
			this.conflictSet = new ConflictSet[this.setCount];

			for (int setIndex = 0; setIndex < this.setCount; setIndex++) {
				conflictSet[setIndex] = new ConflictSetImpl(this.requestTag,
						setIndex);
			}

			if (JNI.OK != natRetrieveConflictSets(this.conflictSet, requestTag)) {
				this.conflictSet = null;
				this.setCount = 0;
			}
			}

		return this.conflictSet;
		}
		
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictActionEvent#getRequestTag()
	 */
	public int getRequestTag() {
		return this.requestTag;
	}

	/* Native method to retrieve the array of conflict set */
	public native int natRetrieveConflictSets(ConflictSet [] conflictSets,
			int requestTag);

}
