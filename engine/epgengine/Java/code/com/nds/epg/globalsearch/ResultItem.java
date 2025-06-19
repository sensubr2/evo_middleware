//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ResultItem.java
 *  Author              :  Satish Ambati
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>ResultItem</code> provides interface to application for getting the
 * information about the result retrieved through search process.
 * 
 * @see GlobalSearchResultList
 */
public interface ResultItem {
	/**
	 * Constant to indicate the Global search result list contains
	 * {@link SearchResultItem}.
	 */
	public static final int TYPE_CONTENT = 0x01;

	/**
	 * Constant to indicate the Global search result list contains
	 * {@link SearchResultGridItem}.
	 */
	public static final int TYPE_GRID_ITEM = 0x02;

	
	/**
	 * Method to return the Result Item type associated with this search result.
	 * 
	 * @return the result type value associated with the search Result object.
	 * 
	 */
	public int getType();
}
//[FEATURE_GLOBAL_SEARCH_END]//