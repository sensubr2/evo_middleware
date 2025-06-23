//[FEATURE_GLOBAL_SEARCH_START]//
/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.globalsearch						*
 *  File Name           :  RecommendationFilterImpl.java						*
 *  Author              :  ShrinivasK				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Recommended search filters for GS					*
 ****************************************************************************** */
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.RecommendationFilterParam;

public class RecommendationFilterParamImpl extends RecommendationFilterParam {
	
	private static final int INVALID_PANEL_ID = -1;
	private static final int INVALID_RECOMMENDATION_TYPE = 0;
	
	private int panelId;
	
	private int recsType;   
	
	private int orgType;
	
	/**
	 * Default constructor to get the <code>RecommendationFilterImpl</code>
	 * object. <br>
	 * This object will be created with default filter values. <br>
	 * Application can override the default values using the set methods
	 */
	public RecommendationFilterParamImpl() {
		this.panelId = INVALID_PANEL_ID;
		this.recsType = INVALID_RECOMMENDATION_TYPE;
		this.orgType = ORIGIN_TYPE_SERVER_RECOMMENDATIONS;
	}

	protected RecommendationFilterParamImpl(final RecommendationFilterParamImpl RecomFilterParam) {
		this.panelId = RecomFilterParam.panelId;
		this.recsType = RecomFilterParam.recsType;
		this.orgType = RecomFilterParam.orgType;
	}
	
	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#setPanelId(int)
	 */
	public void setPanelId(final int panelId) {
		if (panelId < 0) {
			throw new IllegalArgumentException();
		}
		this.panelId = panelId;
	}

	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#setType(int)
	 */
	public void setType(final int type) {
		if ((type < RecommendationFilterParam.CONTENT_PREFERENCE_STANDARD_RECOMMENDATION)
				|| (type > RecommendationFilterParam.CONTENT_RELATED_KEYED_RECOMMENDATION)) {
			throw new IllegalArgumentException();
		}
		this.recsType = type;
	}
	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#setSource(int)
	 */
	public void setOrigin(final int origin) {
		if ((origin < RecommendationFilterParam.ORIGIN_TYPE_UNDEF) ||
			(origin > RecommendationFilterParam.ORIGIN_TYPE_SERVER_RECOMMENDATIONS)) {
			throw new IllegalArgumentException();
		}
		this.orgType = origin;
	}
	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#getPanelId()
	 */
	public int getPanelId() {
		return this.panelId;
	}

	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#getType()
	 */
	public int getType() {
		return this.recsType;
	}

	/* 
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.RecommendationFilter#getSource()
	 */
	public int getOrigin() {
		return this.orgType;
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.ExtendedFilterParam#getFilterParamType()
	 */
	public int getParamType() {
		return ExtendedFilterParam.FILTER_PARAM_TYPE_RECOMMENDATION;
	}

}
//[FEATURE_GLOBAL_SEARCH_END]//
