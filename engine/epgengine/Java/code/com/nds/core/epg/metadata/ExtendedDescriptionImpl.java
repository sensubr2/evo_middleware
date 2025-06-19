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
 *  File Name           :  ExtendedDescriptionImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.ExtendedDescription;

public class ExtendedDescriptionImpl implements ExtendedDescription {

	private String descKey;
	private String descValue;
	private long selfHandle;
	
	public ExtendedDescriptionImpl() {
		descKey = null;
		descValue = null;
		selfHandle = 0;
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ExtendedDescription#getKey()
	 */
	public String getKey() {
		return this.descKey;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ExtendedDescription#getValue()
	 */
	public String getValue() {
		return this.descValue;
	}
}
//[FEATURE_RICH_METADATA_END]//
