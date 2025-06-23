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
 *  File Name           :  WebKeyImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.WebKey;

public class WebKeyImpl implements WebKey {

	private String webKey;
	private String sourceName;
	private String sourceLogo;
	private String sourceHomePage;
	private String sourceUri;
	private long selfHandle;

	/*
	 * Default constructor
	 */
	protected WebKeyImpl() {
		webKey = null;
		sourceName = null;
		sourceLogo = null;
		sourceHomePage = null;
		sourceUri = null;
		this.selfHandle = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.WebKey#getKey()
	 */
	public String getKey() {
		return this.webKey;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.WebKey#getSourceName()
	 */
	public String getSourceName() {
		return this.sourceName;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.WebKey#getSourceLogo()
	 */
	public String getSourceLogo() {
		return this.sourceLogo;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.WebKey#getSourceHomePage()
	 */
	public String getSourceHomePage() {
		return this.sourceHomePage;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.WebKey#getUri()
	 */
	public String getUri() {
		return this.sourceUri;
	}
}
//[FEATURE_RICH_METADATA_END]//
