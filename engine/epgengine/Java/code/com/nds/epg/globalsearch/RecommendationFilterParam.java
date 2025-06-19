//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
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
 *  File Name           :  RecommendationFilterParam.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.RecommendationFilterParamImpl;

/**
 * <code>RecommendationFilterParam</code> provides application, interfaces to set the
 * recommendation specific filter parameters. <br>
 * 
 * <p>
 * <b>NOTE:</b> For recommendation content list application should provide the
 * recommendation panel id which is specific to the recommendation engine. <br>
 * 
 * <p>
 * <b>For Example:</b> If application are interested in getting the
 * recommendation list based on the highlighted classification from the VOD menu
 * i.e. if user is on VOD menu corresponding to catalog id 7, and
 * classification id 1139 then EPG can set the below filters: <br>
 * 
 * <pre>
 * <code>
 * 1. <B>CONTENT_CONTEXT_KEYED_RECOMMENDATION</B> with mandatory filters (window, panel id)
 * // Get the Global Search filter
 * GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
 * 
 * // Set the filters
 * gsFliter.setSource(SourceType.VOD);
 * gsFilter.setMaxResults(100);
 * gsFilter.setCatalogId(7);
 * gsFilter.setClassificationId(1139);
 * int startTime = EPGTime.getUTCCurrentTime();
 * int endTime = startTime + (24*60*60);			// 24 Hrs
 * gsFilter.setStartTime(startTime);
 * gsFilter.setEndTime(endTime);
 * gsFilter.setSearchType(GlobalSearchFilter.SEARCH_TYPE_RECOMMENDATION);
 * 
 * // Set the Recommendation specific filters.
 * RecommendationFilterParam recsFilterParam = RecommendationFilterParam
 * 		.getRecommendationFilterParam();
 * 
 * int panelId = -1;
 *  // Recommendation Engine's Panel Id, fetched from MDM call 
 * MetadataDescriptorList mdDescriptorList = statusEvent.getDescriptorList(); // on successful MDM query
 * if (mdDescriptorList != null) {
 * 		MetadataDescriptor mdDescriptor = (MetadataDescriptor) mdDescriptorList.elementAt(0);
 * 		if(mdDescriptor != null) {
 * 			Classification classification =  mdDescriptor.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
 * 			if (classification != null) {
 * 				panelId = Integer.getInteger(classification.getRecommendationAttributes());
 * 			}
 * 		}
 * }
 * recsFilterParam.setPanelId(panelId);
 * recsFilterParam.setType(RecommendationFilterParam.CONTENT_CONTEXT_KEYED_RECOMMENDATION);
 * 
 * // Create an array to set filter
 * ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[1];
 * exFilterParam[0] = recsFilterParam;
 * 
 * // Set the recommendation filter with Global search filter
 * gsFilter.setExtendedFilterParam(exFilterParam);
 * 
 * // Set the sorting criteria
 * SortCriteria sortCriteria = new SortCriteria();
 * sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
 * sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
 * 
 * // Get the Global Search Provider.
 * GlobalSearchManager gsManager = GlobalSearchManager.getInstance();
 * 
 * GlobalSearchProvider gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
 * 		sortCriteria, this);
 * 
 * // Application can now start the search for fetching the recommendation content
 * // list.
 * gsProvider.startSearch();
 * 
 * Following will be the pattern of request URI generated
 * "cmdc/recommend/{panel}/classification/{classificationIdList}/window/{window}/content/context/recommend?" 
 * </pre>
 * <br><B>Note</B> : Presently only a single classification ID can be set for {@link #CONTENT_CONTEXT_KEYED_RECOMMENDATION}
 * </p>
 * </p>
 * <br><br>
 * 
 * <pre>
 * 2. <B>CONTENT_RELATED_KEYED_RECOMMENDATION</B> with mandatory filters (window, panel id)
 * // Get the Global Search filter
 * GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
 * 
 * // Set the filters
 * gsFliter.setSource(SourceType.VOD);
 * gsFilter.setMaxResults(100);
 * gsFilter.setCatalogId(7);
 * gsFilter.setClassificationId(1139);
 * int startTime = EPGTime.getUTCCurrentTime();
 * int endTime = startTime + (24*60*60);				// 24 Hrs
 * gsFilter.setStartTime(startTime);
 * gsFilter.setEndTime(endTime);
 * EventLocator loc = event.getEventLocator();			// for current event get locator
 * Locator[] locArray = new Locator[1];
 * locArray[0] = loc;
 * gsFilter.setLocators(locArray);
 * gsFilter.setSearchType(GlobalSearchFilter.SEARCH_TYPE_RECOMMENDATION);
 * 
 * // Set the Recommendation specific filters.
 * RecommendationFilterParam recsFilterParam = RecommendationFilterParam
 * 		.getRecommendationFilterParam();
 * 
 * int panelId = -1;
 *  // Recommendation Engine's Panel Id, fetched from MDM call 
 * MetadataDescriptorList mdDescriptorList = statusEvent.getDescriptorList(); // on successful MDM query
 * if (mdDescriptorList != null) {
 * 		MetadataDescriptor mdDescriptor = (MetadataDescriptor) mdDescriptorList.elementAt(0);
 * 		if(mdDescriptor != null) {
 * 			Classification classification =  mdDescriptor.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
 * 			if (classification != null) {
 * 				panelId = Integer.getInteger(classification.getRecommendationAttributes());
 * 			}
 * 		}
 * }
 * 
 * recsFilterParam.setPanelId(panelId);
 * recsFilterParam.setType(RecommendationFilterParam.CONTENT_RELATED_KEYED_RECOMMENDATION);
 * 
 * // Create an array to set filter
 * ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[1];
 * exFilterParam[0] = recsFilterParam;
 * 
 * // Set the recommendation filter with Global search filter
 * gsFilter.setExtendedFilterParam(exFilterParam);
 * 
 * // Set the sorting criteria
 * SortCriteria sortCriteria = new SortCriteria();
 * sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
 * sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
 * 
 * // Get the Global Search Provider.
 * GlobalSearchManager gsManager = GlobalSearchManager.getInstance();
 * 
 * GlobalSearchProvider gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
 * 		sortCriteria, this);
 * 
 * // Application can now start the search for fetching the recommendation content
 * // list.
 * gsProvider.startSearch();
 * 
 * Following will be the pattern of request URI generated
 * "/cmdc/recommend/{panel}/related/sourceAndContent/{sourceAndContentIdList}/window/{window}/content/related/recommend?"
 * 
 * Note : Application will have to take care that request URL length does not cross the threshold when setting multiple locators
 * via setLocators (for channelList and contentIdList).  
 * </pre>
 * </code>
 */
public abstract class RecommendationFilterParam implements ExtendedFilterParam {

	/**
	 * Constant to indicate the recommendation sub-type is Content Preference
	 * based. This sub-type is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation sub-type, contents based on viewer's
	 * previous viewing habits will be returned from the recommendation engine.
	 * <br><br>
	 * Previous viewing habits of a viewer could include, content based on
	 * specific genre or could be content based on parental/star rating etc.
	 * <br><br>
	 * <B>Standard</B> implies channel list, start and end time are request config parameters.
	 * <br><br>
	 * <B>Mandatory filters</B> - panel id, start and end time.
	 * </p>
	 * 
	 */
	public static final int CONTENT_PREFERENCE_STANDARD_RECOMMENDATION = 1;

	/**
	 * Constant to indicate the recommendation sub-type is Content Context
	 * based. This sub-type is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation sub-type, content's based on viewer's
	 * current location in EPG will be returned.
	 * <br><br>
	 * <B>Standard</B> implies genre, start and end time are request config parameters.
	 * <br><br>
	 * <B>Mandatory filters</B> - panel id, start and end time.
	 * </p>
	 */
	public static final int CONTENT_CONTEXT_STANDARD_RECOMMENDATION = 2;
	
	/**
	 * Constant to indicate the recommendation sub-type is Content Preference
	 * based. This sub-type is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation sub-type, contents based on viewer's
	 * previous viewing habits will be returned from the recommendation engine.
	 * <br><br>
	 * Previous viewing habits of a viewer could include, content based on
	 * specific genre or could be content based on parental/star rating etc.
	 * <br><br>
	 * <B>Keyed</B> implies classification ID list, start and end time are request config parameters.
	 * <br><B>Note</B> : Presently only a single classification ID can be set in request with {@link SearchFilter#setClassificationId(int)}.
	 *  New API / modification to existing API is required to add list of classificationId.
	 * <br><br>
	 * <B>Mandatory filters</B> - panel id, start and end time.
	 * </p>
	 */
	public static final int CONTENT_PREFERENCE_KEYED_RECOMMENDATION = 3;
	
	/**
	 * Constant to indicate the recommendation sub-type is Content Context
	 * based. This sub-type is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation sub-type, content's based on viewer's
	 * current location in EPG will be returned.
	 * <br><br>
	 * <B>Keyed</B> implies sourceList, channelList, contenIdList, classificationIdList start and end time are
	 * request config parameters.
	 * <br><B>Note</B> : Presently only a single classification ID can be set in request with {@link SearchFilter#setClassificationId(int)}.
	 *  New API / modification to existing API is required to add list of classificationId.
	 * <br><br>
	 * <B>Mandatory filters</B> - panel id, start and end time.
	 */
	public static final int CONTENT_CONTEXT_KEYED_RECOMMENDATION = 4;
	
	/**
	 * Constant to indicate the recommendation sub-type is Related Content
	 * based. This sub-type is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation sub-type, content's based on the
	 * currently selected content would be returned.
	 * <br><br>
	 * <B>Keyed</B> implies sourceList, channelList, contenIdList, start and end time are
	 * request config parameters.
	 * <br><br>
	 * <B>Mandatory filters</B> - panel id, client id, start and end time. Also region
	 * is mandatory if source is LTV or if source is not specified.
	 * </p>
	 */
	public static final int CONTENT_RELATED_KEYED_RECOMMENDATION = 5;

	/**
	 * Constant to indicate the recommendation origin is default.  
	 * This is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * Setting this has not effect on the global search query.
	 * <br>
	 */	
	public static final int ORIGIN_TYPE_UNDEF = 0;
	
	/**
	 * Constant to indicate the recommendation origin is from a cached copy in the box. 
	 * This is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION}.
	 * 
	 * <p>
	 * When setting this as recommendation origin, content's from the cached copy of the 
	 * personalized recommendation would be returned
	 * <br>
	 */	
	public static final int ORIGIN_TYPE_CACHED_RECOMMENDATIONS = 1;
	
	/**
	 * Constant to indicate the recommendation origin is default(server). 
	 * This is applicable only if the search type set previously
	 * is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION} and the panel id and type is set.
	 * 
	 * <p>
	 * When setting this as recommendation origin, recommendations similar to the current 
	 * content would be returned from the server.
	 * 
	 * <p>
	 * Setting this has not effect on the regular global search query.  
	 * In multi-provider query this is handled to create GSA queries. 
	 * The maximum supported individual sessions for multi-provider 
	 * when this filter is set is 1
	 * <br>
	 */	
	public static final int ORIGIN_TYPE_SERVER_RECOMMENDATIONS = 2;
		
	/**
	 * Protected constructor.
	 */
	protected RecommendationFilterParam() {
		/* Default constructor */
	}

	/**
	 * Method to return the instance of <code>RecommendationFilterParam</code>.
	 * 
	 * @return RecommendationFilterParam instance.
	 */
	public static RecommendationFilterParam getRecommendationFilterParam() {
		return new RecommendationFilterParamImpl();
	}

	/**
	 * Method to set the panel id for the recommendation search.
	 * 
	 * <p>
	 * <b>NOTE:</b> This filter should be set by application only when search
	 * type is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION} else it will be
	 * ignored.
	 * </p>
	 * 
	 * @param panelId
	 *            Recommendation panel id.
	 */
	public abstract void setPanelId(int panelId);

	/**
	 * Method to set the recommendation type.
	 * 
	 * <p>
	 * <b>NOTE:</b> This filter should be set by application only when search
	 * type is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION} else it will be
	 * ignored.
	 * </p>
	 * 
	 * @param type
	 *            Recommendation type could be <br>
	 *            {@link #CONTENT_CONTEXT_STANDARD_RECOMMENDATION} or <br>
	 *            {@link #CONTENT_PREFERENCE_STANDARD_RECOMMENDATION} or <br>
	 *            {@link #CONTENT_PREFERENCE_KEYED_RECOMMENDATION} or <br>
	 *            {@link #CONTENT_CONTEXT_KEYED_RECOMMENDATION} or <br>
	 *            {@link #CONTENT_RELATED_KEYED_RECOMMENDATION}
	 */
	public abstract void setType(int type);

	/**
	 * Method to set the recommendation origin.
	 * 
	 * <p>
	 * <b>NOTE:</b> This filter should be set by application only when search
	 * type is {@link SearchFilter#SEARCH_TYPE_RECOMMENDATION} else it will be
	 * ignored.
	 * </p>
	 * 
	 * @param origin
	 *            Recommendation origin could be <br>
	 *            {@link #ORIGIN_TYPE_DEFAULT}
	 *            {@link #ORIGIN_TYPE_CACHED_RECOMMENDATIONS}
	 */
	public abstract void setOrigin(int orgType);
	
	/**
	 * Method to get the panel id for the recommendation search which was set in
	 * this filter previously using {@link #setPanelId(int)}.
	 * 
	 * @return panelId Recommendation panel id.
	 */
	public abstract int getPanelId();

	/**
	 * Method to get the recommendation type which is set in this filter by a
	 * previous call to {@link #setType(int)}.
	 * 
	 * @return type Recommendation type.
	 */
	public abstract int getType();
	
	/**
	 * Method to get the recommendation source which is set in this filter by a
	 * previous call to {@link #setOrigin(int)}.
	 * 
	 * @return type Recommendation source.
	 */
	public abstract int getOrigin();
	
}
//[FEATURE_GLOBAL_SEARCH_END]//
