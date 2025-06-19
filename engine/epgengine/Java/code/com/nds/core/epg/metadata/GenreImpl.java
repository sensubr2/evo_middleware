//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  GenreImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.epg.metadata.Genre;
import com.nds.epg.si.event.EventCategory;

public class GenreImpl implements Genre {

	private DVBEventCategoryImpl evtCategory;
	private String name;
	
	/*
	 * Default constructor
	 */
	protected GenreImpl() {
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.name = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.Genre#getCategory()
	 */
	public EventCategory getCategory() {
		return this.evtCategory;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.Genre#getName()
	 */
	public String getName() {
		return this.name;
	}
}
//[FEATURE_RICH_METADATA_END]//
