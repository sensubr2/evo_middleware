//[FEATURE_GLOBAL_SEARCH_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchFailureResponseImpl.java
 *  Author              :  Loganathan Ramdass
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.SearchFailureResponse;

public class SearchFailureResponseImpl implements
		SearchFailureResponse {

	protected String errorDesc;
	protected int errorSource;
	protected int errorID;

	/**
	 * Constructs an <code>SearchFailureResponseImpl</code> object
	 */
	protected SearchFailureResponseImpl() {

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorSource()
	 */
	public int getErrorSource() {
		return this.errorSource;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorID()
	 */
	public int getErrorID() {
		return this.errorID;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorDescription()
	 */
	public String getErrorDescription() {
		return this.errorDesc;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
