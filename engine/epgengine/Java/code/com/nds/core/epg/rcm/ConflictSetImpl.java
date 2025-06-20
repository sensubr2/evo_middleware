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
 *  File Name           :  ConflictItemListImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict set interface 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.epg.rcm.ConflictItemList;
import com.nds.epg.rcm.ConflictSet;

public class ConflictSetImpl implements ConflictSet {
	private ConflictItemListImpl conflictItems;
	private String targetIdentifier;
	private int targetType;
	private int setType;
	private int setIndex;
	private int conflictItemCount;
	private int requestTag;

	/*
	 * Based on application query conflict item list will be assigned
	 */
	ConflictSetImpl(final int requestTag, final int setIndex) {
		this.requestTag = requestTag;
		this.setIndex = setIndex;
		/*conflictItems is filled from native cache on need basic, only very first time */
		this.conflictItems = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictSet#getSetType()
	 */
	public int getSetType() {
		return this.setType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictSet#getConflictItemList()
	 */
	public ConflictItemList getConflictItemList() {
		if ((null == this.conflictItems) && (0 < this.conflictItemCount)) {
			this.conflictItems = new ConflictItemListImpl();
			this.conflictItems.addConflictItemsInList(this.requestTag,
					this.setIndex, this.conflictItemCount);
		}
		
		return this.conflictItems;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictSet#getTargetType()
	 */
	public int getTargetType() {
		return this.targetType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictSet#getTargetIdentifier()
	 */
	public String getTargetIdentifier() {
		return this.targetIdentifier;
	}
}
