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
 *  File Name           :  SearchResultGridItem.java
 *  Author              :  Satish Ambati
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.Service;
import com.nds.epg.xtvsi.IPEvent;

/**
 * <code>SearchResultGridItem</code> provides interface to application for
 * getting the information about the result retrieved through search process.
 * <p>
 * The <code>GlobalSearchResultList</code> contains the
 * <code>GridSearchResultItem</code> when the
 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM} is used.
 * </p>
 * <p>
 * The <code>GlobalSearchResultList</code> Gives the
 * <code>SearchResultGridItem</code> with type as
 * {@link ResultItem#TYPE_GRID_ITEM}.
 * </p>
 * 
 * <p>
 * Grid Search results consists of Grid Item Identifier type value and Content
 * list. <br>
 * Application can get a list of {@link SearchResultGridItem} i.e.
 * {@link GlobalSearchResultList} by calling
 * {@link GlobalSearchProvider#getSearchResultList()} <br>
 * </p>
 * 
 * @see GlobalSearchResultList
 * @see SearchResultItem
 */
public interface SearchResultGridItem extends ResultItem {

	/**
	 * Method returns the Grid item identifier object.
	 * <p>
	 * If the Grid Result element item type is
	 * {@link SearchFilter#RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE} then the item
	 * is {@link DVBService}
	 * </p>
	 * Note: this is the filter parameter set for the search filter.
	 * 
	 * @return the grid item object
	 */
	public Service getGridItem();

	/**
	 * Method returns the content list associated with the given grid item.
	 * <p>
	 * The content list contains list of {@link DVBEvent} for Broadcast source
	 * or {@link IPEvent} for VoD Source.
	 * </p>
	 * 
	 * @return the list of contents associated in each Grid row.
	 */
	public ContentIterator getGridItemContents();

}
//[FEATURE_GLOBAL_SEARCH_END]//
