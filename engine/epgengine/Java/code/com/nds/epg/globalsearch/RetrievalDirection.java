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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  RetrievalDirection.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>RetrievalDirection</code> provides interface to Application regarding
 * the Retrieval Directions.
 * 
 * <p>
 * <b>Retrieval Directions</b> could be:
 * <ol>
 * <li>First Page</il>
 * <li>Next Page</il>
 * <li>Previous Page</il>
 * <li>Jump locator Page</il>
 * </ol>
 * </p>
 */
public interface RetrievalDirection {

	/**
	 * Constant to indicate the search engine to retrieve the first page.
	 */
	public static final int FIRST_PAGE = 0;

	/**
	 * Constant to indicate the search engine to retrieve the next page.
	 */
	public static final int NEXT_PAGE = 1;

	/**
	 * Constant to indicate the search engine to retrieve the previous page.
	 */
	public static final int PREVIOUS_PAGE = 2;
	
	/**
	 * Constant to indicate the search engine to retrieve the page from a
	 * particular index (matched locator position).
	 */
	public static final int JUMP_LOCATOR_PAGE = 3;
}
//[FEATURE_GLOBAL_SEARCH_END]//
