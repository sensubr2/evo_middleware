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
 *  File Name           :  GlobalSearchResultList.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.epg.appbase.ListIterator;
import com.nds.core.content.Content;

/**
 * <code>GlobalSearchResultList</code> is the collection of {@link ResultItem}
 * which is either a {@link SearchResultItem} or {@link SearchResultGridItem}.
 * <p>
 * It provides application interface for the list of
 * <code>SearchResultItem</code> retrieved as a result of global search or <br>
 * It provides application interface for the list
 * <code>SearchResultGridItem</code> in case of global search with result item
 * as {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM}.
 * </p>
 * </p>
 * <p>
 * The result list will be a list of {@link SearchResultItem} providing the
 * search result specific information like collapsed title name or id and
 * {@link Content} <br>
 * The result list could contain following content in any order:
 * <ol>
 * <li>Broadcast Contents.</li>
 * <li>Recorded Contents.</li>
 * <li>Downloaded Contents.</li>
 * <li>Video On Demand Contents.</li>
 * <li>Progressive Download Contents.</li>
 * <li>DLNA Contents.</li>
 * </ol>
 * </p>
 * 
 * <p>
 * The result list will be a list of {@link SearchResultGridItem} providing the
 * search result specific information like <br>
 * The Grid result item could contain following:
 * <ol>
 * <li>Grid row Information per Grid item type.</li>
 * </ol>
 * </p>
 * 
 * 
 * @see ResultItem
 * <li> Purchase History Contents.</li>
 *
 * @see SearchResultItem
 * @see SearchResultGridItem
 */
public interface GlobalSearchResultList extends ListIterator {

}
//[FEATURE_GLOBAL_SEARCH_END]//
