//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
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
 *  File Name           :  SearchResultItem.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.content.Content;

/**
 * <code>SearchResultItem</code> provides interface to application for getting
 * the information about the result retrieved through search process.
 * <p>
 * The <code>GlobalSearchResultList</code> Gives the collection
 * <code>SearchResultItem</code> with {@link ResultItem#TYPE_CONTENT}.
 * </p>
 * 
 * <p>
 * Search results consists of relevance score, collapsed information and
 * <code>Content</code>. <br>
 * Application can get a list of {@link SearchResultItem} i.e.
 * {@link GlobalSearchResultList} by calling
 * {@link GlobalSearchProvider#getSearchResultList()} or
 * {@link GlobalSearchProvider#getExpandedSearchResultList(long)}. <br>
 * <B>NOTE:</B> Application should call the above mentioned methods only after
 * Receiving the retrieval or expansion successful notification.
 * </p>
 * 
 * @see GlobalSearchResultList
 * @see SearchResultGridItem
 * 
 */
public interface SearchResultItem extends ResultItem{

	/**
	 * Method to return the <code>Content</code> object associated with this
	 * search result.
	 * 
	 * <p>
	 * Using this method application can retrieve the <code>Content</code>
	 * object and hence can fetch the content specific properties like name,
	 * start time, duration etc.
	 * </p>
	 * 
	 * @return {@link Content}
	 */
	public Content getContent();

	/**
	 * Method returns the relevance score associated with the
	 * <code>SearchResultItem</code>.
	 * 
	 * @return the relevancyScore
	 */
	public int getRelevancyScore();

	/**
	 * Method returns whether the current <code>SearchResultItem</code> is
	 * collapsed or not.
	 * 
	 * @return true if <code>SearchResultItem</code> is collapsed.
	 */
	public boolean isCollapsed();

	/**
	 * Method returns the collapsed information associated with the
	 * SearchResultItem, if it is collapsed.
	 * 
	 * @return the collapsedInfo i.e. {@link CollapsedInfo}
	 */
	public CollapsedInfo getCollapsedInfo();
	
	/**
	 * Method returns the event flags associated with it.
	 * 
	 * @return the resultAttributes could be {@link ResultAttributeFlags}
	 */
	public long getAttributes();
}
//[FEATURE_GLOBAL_SEARCH_END]//
