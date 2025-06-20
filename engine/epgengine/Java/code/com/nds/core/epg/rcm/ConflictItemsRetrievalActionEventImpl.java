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
 *  File Name           :  ConflictItemsRetrievalActionEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict item retrieval event 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictItemList;
import com.nds.epg.rcm.ConflictItemsRetrievalActionEvent;

public class ConflictItemsRetrievalActionEventImpl implements
		ConflictItemsRetrievalActionEvent {
	private ConflictItemListImpl conflictItemList;
	private int requestTag;
	private int actionStatus;
	private int conflictItemCount;

	ConflictItemsRetrievalActionEventImpl(final int requestTag,
			final int actionStatus, final int count) {
				
		this.actionStatus = actionStatus;
		this.requestTag = requestTag;
		this.conflictItemCount = count;
		/*
		 * conflictItemList will be filled on need basic from Native, as its
		 * cache data
		 */
		this.conflictItemList = null;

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
		return ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE;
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
	 * com.nds.epg.rcm.ConflictItemsRetrievalActionEvent#getConflictItemList()
	 */
	public ConflictItemList getConflictItemList() {
		/* ConflictItemListImpl will be created only very first time*/
		if ((null == this.conflictItemList)
				&& (0 < this.conflictItemCount)
				&& (ConflictActionEvent.CONFLICT_ACTION_STATUS_SUCCESS == this.actionStatus)) {
			this.conflictItemList = new ConflictItemListImpl();
			/* In ConflictItemRetrievalEvent, there is no set so that, this method passes SetIndex as '0' */
			this.conflictItemList.addConflictItemsInList(this.requestTag, 0,
					this.conflictItemCount);
		}
		
		return this.conflictItemList;
	}
}
