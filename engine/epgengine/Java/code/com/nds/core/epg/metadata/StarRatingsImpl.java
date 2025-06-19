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
 *  File Name           :  StarRatingsImpl.java
 *  Author              :  Prakash Kumar
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.StarRatings;

public class StarRatingsImpl implements StarRatings {

	private String descKey;
	private long selfHandle;
	private int descValue;

	protected StarRatingsImpl() {
		descKey = null;
		descValue = 0;
		selfHandle = 0;
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.StarRatings#getKey()
	 */
	public String getKey() {
		return this.descKey;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.StarRatings#getValue()
	 */
	public int getValue() {
		return this.descValue;
	}
}
//[FEATURE_RICH_METADATA_END]//
