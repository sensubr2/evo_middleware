/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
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
 *  File Name           :  AutoCompeteSearchResultItemImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;

/**
 * <code>AutoCompleteSearchResultItemImpl</code> provides interface to application for
 * accessing the auto complete search results.
 * 
 */
public class AutoCompleteSearchResultItemImpl implements AutoCompleteSearchResultItem {
	
	/*
	 * Auto completed String
	 */
	private String autoCompletedString = null;

	/*
	 * Result Attributes
	 */
	private long resultAttributes;

	/*
	 * Result Source
	 */
	private int resultSource;

	/*
	 * Number of instances
	 */
	private int numInstance;

	/*
	 * SearchField type
	 */
	private int searchField;

	/*
	 * Protected constructor to ensure application cannot instantiate.
	 * 
	 */
	protected AutoCompleteSearchResultItemImpl() {
		autoCompletedString = null;
		resultAttributes = 0;
		resultSource = 0;
		numInstance = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.AutoCompleteSearchResultItem#getAutoCompletedString()
	 */
	public String getAutoCompletedString() {
		return autoCompletedString;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.AutoCompleteSearchResultItem#getResultAttributes()
	 */
	public long getResultAttributes() {
		return resultAttributes;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.AutoCompleteSearchResultItem#getResultSource()
	 */
	public int getResultSource() {
		return resultSource;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.AutoCompleteSearchResultItem#getNumInstance()
	 */
	public int getNumInstance() {
		return numInstance;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.AutoCompleteSearchResultItem#getSearchField()
	 */
	public int getSearchField() {
		return searchField;
	}

}
//[FEATURE_GLOBAL_SEARCH_END]//
