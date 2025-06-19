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
 *  Originated          :  Implementation class for conflict item interface 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.rcm.ConflictItem;

public class ConflictItemImpl implements ConflictItem {
	private String contentIdentifier;
	private int jobType;
	private int itemType;

	/*
	 * Default constructor
	 */
	ConflictItemImpl() {
		/* Default constructor */
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictItem#getLocator()
	 */
	public Locator getLocator() {
		return ContentUtilImpl.getLocator(this.contentIdentifier);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictItem#getJobType()
	 */
	public int getJobType() {
		return this.jobType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictItem#getItemType()
	 */
	public int getItemType() {
		return this.itemType;
	}
}
