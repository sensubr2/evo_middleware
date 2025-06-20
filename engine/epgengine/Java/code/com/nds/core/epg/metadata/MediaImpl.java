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
 *  File Name           :  MediaImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.Media;

public class MediaImpl implements Media {

	private String uri;
	private long selfHandle;
	private int mediaType;

	/*
	 * Default constructor
	 */
	protected MediaImpl() {
		this.uri = null;
		this.mediaType = 0;
		this.selfHandle = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.Media#getUri()
	 */
	public String getUri() {
		return this.uri;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.Media#getType()
	 */
	public int getType() {
		return this.mediaType;
	}
}
//[FEATURE_RICH_METADATA_END]//
