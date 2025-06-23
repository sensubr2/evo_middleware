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
 *  Project Name        :  NDS Core EPG Engine - Core 4.0 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GlobalSearchMultiFilter.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 *******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.GlobalSearchMultiFilterImpl;

/**
 * <p>
 * <code>GlobalSearchMultiFilter</code> providers the support for composition of
 * the Global Search filters for multi search request related functionality.
 * </p>
 * 
 * <p>
 * The application should add the required filter in GlobalSearchMultiFilter to
 * create the global search multi provider request.
 * </p>
 * 
 */
public abstract class GlobalSearchMultiFilter {

	/**
	 * Method to get the GlobalSearchMultiFilter object.
	 * 
	 * @return GlobalSearchMultiFilter object.
	 */
	static public GlobalSearchMultiFilter getSearchMultiFilter() {
		return new GlobalSearchMultiFilterImpl();
	}

	/**
	 * Method to Add the Search Filter in Composite search Filter.
	 * 
	 * @param filter
	 *            Search Filter criteria object i.e. {@link GlobalSearchFilter}
	 * 
	 * @throws IllegalArgumentException
	 *             If the input parameter is null or filter is not an instance
	 *             of {@link GlobalSearchFilter}.
	 * 
	 * @return true if successfully added else false
	 * 
	 */
	public abstract boolean add(SearchFilter filter);
}
//[FEATURE_GLOBAL_SEARCH_END]//
