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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchResultItemImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.GroupContentImpl;
import com.nds.core.epg.xtvsi.IPEventImpl;
import com.nds.core.epg.xtvsi.XTVEventImpl;
import com.nds.core.epg.xtvsi.PDLEventImpl;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.globalsearch.CollapsedInfo;
import com.nds.epg.globalsearch.ResultItem;
import com.nds.epg.globalsearch.SearchResultItem;
//[FEATURE_GLOBAL_SEARCH_END]//
//[FEATURE_GLOBAL_SEARCH_START]// && //[FEATURE_MEDIA_EXTENDER_START]//
import com.nds.core.dlna.HNDObject;
//[FEATURE_GLOBAL_SEARCH_END]// && //[FEATURE_MEDIA_EXTENDER_END]//
//[FEATURE_GLOBAL_SEARCH_START]// && //[FEATURE_GSA_PURCHASE_HISTORY_START]//
import com.nds.core.epg.xtvsi.HEPHistoryInfoImpl;
//[FEATURE_GLOBAL_SEARCH_END]// && //[FEATURE_GSA_PURCHASE_HISTORY_END]//

//[FEATURE_GLOBAL_SEARCH_START]//

public class SearchResultItemImpl implements SearchResultItem {

	/*
	 * Event related properties are stored in it.
	 */
	private Content resultElement;

	/*
	 * The collapsed information for this event, if it is a part of collapsed
	 * event.
	 */
	private CollapsedInfo collapsedInfo;

	/*
	 * Result attributes.
	 */
	private long resultAttributes;

	/*
	 * Relevency score associated with the result.
	 */
	private int relevancyScore;

	/*
	 * Whether result is a part of collapsed or not.
	 */
	private boolean isCollapsed;

	/*
	 * Protected constructor.
	 *
	 */
	protected SearchResultItemImpl(final int resultSourceType, final boolean collapsed,
			final int itemType) throws IllegalArgumentException{
		resultElement = null;

		if (collapsed == true) {
			collapsedInfo = new CollapsedInfoImpl();
		} else {
			collapsedInfo = null;
		}

		relevancyScore = 0;
		isCollapsed = false;
		resultAttributes = 0x0;
		if (resultSourceType == ContentSourceType.TYPE_BROADCAST) {
			resultElement = new DVBEventImpl();
		} else if (resultSourceType == ContentSourceType.TYPE_RECORDED) {
			resultElement = new XTVEventImpl();
		} else if (resultSourceType == ContentSourceType.TYPE_DOWNLOADED) {
			resultElement = new PDLEventImpl();
		} else if ((resultSourceType == ContentSourceType.TYPE_CATCHUP_TV)
				|| (resultSourceType == ContentSourceType.TYPE_PDL)
				|| (resultSourceType == ContentSourceType.TYPE_RESTART_TV)
				|| (resultSourceType == ContentSourceType.TYPE_VOD)) {
			resultElement = new IPEventImpl(resultSourceType);
		}
		else if (resultSourceType == ContentSourceType.TYPE_GROUP) {
			resultElement = new GroupContentImpl();
		}
//[FEATURE_GLOBAL_SEARCH_END]//

//[FEATURE_GLOBAL_SEARCH_START]// && //[FEATURE_GSA_PURCHASE_HISTORY_START]//
		else if (resultSourceType == ContentSourceType.TYPE_PURCHASE_HISTORY) {
			resultElement = new HEPHistoryInfoImpl();
		}
//[FEATURE_GLOBAL_SEARCH_END]// && //[FEATURE_GSA_PURCHASE_HISTORY_END]//

//[FEATURE_GLOBAL_SEARCH_START]// && //[FEATURE_MEDIA_EXTENDER_START]//
		else if (resultSourceType == ContentSourceType.TYPE_DLNA) {
			resultElement = HNDObject.getDLNAObject(itemType);
		}
//[FEATURE_GLOBAL_SEARCH_END]// && //[FEATURE_MEDIA_EXTENDER_END]//
//[FEATURE_GLOBAL_SEARCH_START]//
		else {
			throw new IllegalArgumentException();
		}

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchResultItem#getContent()
	 */
	public Content getContent() {
		return this.resultElement;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchResultItem#getRelevencyScore()
	 */
	public int getRelevancyScore() {
		return this.relevancyScore;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchResultItem#isCollapsed()
	 */
	public boolean isCollapsed() {
		return this.isCollapsed;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchResultItem#getCollapsedInfo()
	 */
	public CollapsedInfo getCollapsedInfo() {
		return this.collapsedInfo;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchResultItem#getAttributes()
	 */
	public long getAttributes() {
		return this.resultAttributes;
	}


	public int getType() {
		return ResultItem.TYPE_CONTENT;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
