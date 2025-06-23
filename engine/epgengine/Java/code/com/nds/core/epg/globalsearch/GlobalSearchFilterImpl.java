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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  GlobalSearchFilterImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.core.si.event.IDVBGenre;
import com.nds.core.util.InvalidLocatorException;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.CollapsedInfo;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.ContentType;
import com.nds.epg.globalsearch.DLNAFilterParam;
import com.nds.epg.globalsearch.DLNASearchItemType;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.ExtendedSearchParam;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.PurchaseHistoryFilterParam;
import com.nds.epg.globalsearch.RecommendationFilterParam;
import com.nds.epg.globalsearch.SearchCriteriaFlags;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.ServiceFilter;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.GenericEventCategory;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.globalsearch.GridQueryDirection;
import  com.nds.epg.xtvsi.BookingOptions;

public class GlobalSearchFilterImpl extends GlobalSearchFilter {

	/*
	 * Holds the DVR filters for booking type, event status & classification
	 * type.
	 */
	private DVRFilter[] dvrFilters;

	/*
	 * Holds the locator Array object
	 */
	private Locator[] locators;

	/*
	 * Holds the ContentOriginFilter array.
	 */
	private ContentOriginFilter[] originFilters;

	/*
	 * ClassificationKeys.
	 */
	 private String[] classificationKeys;

	/*
	 * Holds content group Locator
	 */
	private Locator groupLocator;

	/*
	 * Holds jump Locator
	 */
	private Locator jumpLocator;

	/*
	 * Holds recommendation filter parameters
	 */
	private RecommendationFilterParam recsFilter;

	/*
	 * Holds DLNA filter parameters
	 */
	private DLNAFilterParam dlnaFilter;

	/*
	 * Holds CollapsedInfo object
	 */
	private CollapsedInfo collpasedInfo;

	/*
	 * Holds Purchase History Related Parameters.
	 */
	private PurchaseHistoryFilterParam historyFilter;

	private ServiceFilter serviceFilter;

	/*
	 * Holds the search string
	 */
	private String searchString;

	/*
	 * Holds search language
	 */
	private String searchLanguage;

	/*
	 * Holds audio language
	 */
	private String audioLang;

	/*
	 * Holds subtitle language
	 */
	private String subLang;

	/*
	 * Holds audio or subtitle language
	 */
	private String audioOrSubtitleLang;

	/*
	 * Holds broadcaster name
	 */
	private String broadcasterName;

	/*
	 * Holds region id
	 */
	private String regionId;

	/*
	 * Holds country of production
	 */
	private String countryOfProduction;

	/*
	 * Holds profile id
	 */
	private String profileId;

	/*
	 * Currency Code
	 */
	private String currencyCode;

	/*
	 * Starting letter of the String.
	 */
	private String startString;

	/*
	 * CMDC content locator
	 */
	private String cmdcContentLocator;

	/*
	 * Holds the criteria
	 */
	private long criteriaFlags;

	/*
	 * Holds the filter mask i.e. what all filters are requested by application.
	 */
	private long filterMask;

	/*
	 * Holds offer id
	 */
	private long offerId;

	/*
	 * Holds expiry date.
	 */
	private long expiryDate;

	/*
	 * Holds the max number of results to be fetched.
	 */
	private int maxResults;

	/*
	 * Holds the threshold value for which Application will be notified if
	 * at-least those many events are acquired irrespective of search complete
	 * notification
	 */
	private int threshold;

	/*
	 * Holds the source types on which the search should be pursued.
	 */
	private int source;

	/*
	 * Holds the time out value, that user has provided.
	 */
	private int timeLimit;

	/*
	 * Holds the search fields in which the given string will be searched for
	 * i.e. either Title/Keywords/Credits/Synopsis or combination of these.
	 */
	private int searchField;

	/*
	 * Main Category
	 */
	private int mainCategory;

	/*
	 * Sub Category
	 */
	private int subCategory;

	/*
	 * Event filtered shall not be started before this.
	 */
	private int startTime;

	/*
	 * Event shall not be ending after this.
	 */
	private int endTime;

	/*
	 * Content Type
	 */
	private int content;

	/*
	 * Minimum Parental Rating
	 */
	private int minParentalRating;

	/*
	 * Maximum Parental Rating
	 */
	private int maxParentalRating;

	/*
	 * Maximum Star Rating
	 */
	private int maxStarRating;

	/*
	 * Minimum Star Rating
	 */
	private int minStarRating;

	/*
	 * Catalogue Id
	 */
	private int catalogueId;

	/*
	 * Classification Id
	 */
	private int classificationId;

	/*
	 * Poster Media Classification Id
	 */
	private int posterClassificationMediaId;

	/*
	 * Thumbnail Media Classification Id.
	 */
	private int thumbnailMediaClassificationId;

	/*
	 * Thumbnail Url Type.
	 */
	private int thumbnailUrlType;

	/*
	 * Maximum Year of Release.
	 */
	private int endYearOfRelease;

	/*
	 * Minimum Year of Release.
	 */
	private int startYearOfRelease;

	/*
	 * CircularMode Search.
	 */
	private int circularMode;

	/*
	 * Skip count.
	 */
	private int skipCount;

	/*
	 * Holds the logical channel number to be filtered on.
	 */
	private int channelNumber;

	/*
	 * Used to filter content that is resident or non_resident.
	 */
	private int contentResidentStatus;

	/*
	 * Used to filter content that is viewed or not.
	 */
	private int contentViewedStatus;

	/*
	 * My Entitlement .
	 */
	private int entitlement;

	/*
	 * Search Type
	 */
	private int searchType;

	/*
	 * Search direction
	 */
	private int direction;

	/*
	 * is purchasable flag.
	 */
	private int purchasableProperty;

	/*
	 * is hasParentGroup flag.
	 */
	private int hasParentGroup;

	/*
	 * Result Element Type
	 */
	private int resultElementType;

	/*
	 * Group Type
	 */
	private int groupType;

	/*
	 * The Number of results which shall be cached in the Client on a single request to server.
	 */
	private int resultWindowSize;

	/*
	 * Item type for grid result element
	 */
	private int gridItemType;

	/*
	 * grid Query direction
	 */
	private int gridQueryDirection;

	 /*
	  * epgInfoMask
	  */
	 private int epgInfoMask;

	 /*
	 * Offer type filter.
	 */
	private int offerType;

    /*
	 * episode number.
	 */
	private int episodeNumber;

	/*
	 * season number.
	 */
	private int seasonNumber;

	/**
	 * By default, archived content flag is ignored while querying.
	 */
	private int isArchivedContent;

	/*
	 * Collapsing Enabled.
	 */
	private boolean collapseEnabled;

	/*
	 * subscription Entitlement Enabled.
	 */
	private boolean subscriptionEntitlementEnabled;

	/*
	 * negate the filter.
	 */
	private boolean negateEpgInfoMask;

	/**
     * true if clientId has to be considered while querying, false otherwise.
     * By default, it is always true.
     */
    private boolean isClientIdEnabled;

	/**
	 * Default constructor to get the <code>GlobalSearchFilterImpl</code>
	 * object. <br>
	 */
	public GlobalSearchFilterImpl() {
		this.criteriaFlags = SearchCriteriaFlags.FLAG_NONE;
		this.maxResults = GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS;
		this.searchField = SearchFields.ALL_STRING_FIELDS;
		this.searchString = null;
		this.source = SourceType.ALL;
		this.threshold = 0;
		this.timeLimit = 0;
		this.searchLanguage = new String (ISO639Lang.English);
		this.mainCategory = DVBEventCategory.CATEGORY_NONE;
		this.subCategory = DVBEventCategory.CATEGORY_NONE;
		this.startTime = 0;
		this.endTime = 0;
		this.content = ContentType.ALL;
		this.maxParentalRating = 0;
		this.minParentalRating = 0;
		this.maxStarRating = 0;
		this.minStarRating = 0;
		this.currencyCode = null;
		this.catalogueId = 0;
		this.classificationId = 0;
		this.posterClassificationMediaId = 0;
		this.thumbnailMediaClassificationId = 0;
		this.thumbnailUrlType = 0;
		this.endYearOfRelease = 0;
		this.startYearOfRelease = 0;
		this.offerId = 0;
		this.entitlement = SearchFilter.IGNORE;
		this.filterMask = SearchFilterMask.FILTER_MASK_NONE;
		this.collapseEnabled = false;
		this.subscriptionEntitlementEnabled = false;
		this.audioLang = null;
		this.subLang = null;
		this.audioOrSubtitleLang = null;
		this.broadcasterName = null;
		this.regionId = null;
		this.countryOfProduction = null;
		this.recsFilter = null;
		this.dlnaFilter = null;
		this.collpasedInfo = null;
		this.historyFilter = null;
		this.profileId = null;
		this.groupLocator = null;
		this.startString = null;
		this.circularMode = GlobalSearchFilter.CIRCULAR_MODE_OFF;
		this.classificationKeys = null;
		this.skipCount = 0;
		this.searchType = SearchFilter.SEARCH_TYPE_NORMAL;
		this.dvrFilters = null;
		this.channelNumber = 0;
		this.expiryDate = 0;
		this.contentResidentStatus =SearchFilter.IGNORE;
		this.contentViewedStatus =SearchFilter.IGNORE;
		this.locators = null;
		this.direction = GlobalSearchFilter.DIRECTION_FORWARD_FIRST;
		this.purchasableProperty = SearchFilter.IGNORE;
		this.isArchivedContent = SearchFilter.IGNORE;
		this.originFilters = null;
		this.resultElementType = SearchFilter.RESULT_ELEMENT_TYPE_GROUP | SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL;
                           this.resultWindowSize = 0;
		this.gridItemType = SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE;
		this.gridQueryDirection = 0; // Default set to invalid value(0)
		this.epgInfoMask = 0;
		this.negateEpgInfoMask = false;
		this.isClientIdEnabled = true; //GSA client Id is always enabled(or sent), unless specified otherwise.
		this.offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;
		this.serviceFilter = null;
		this.episodeNumber = 0;
		this.seasonNumber = 0;
		this.cmdcContentLocator = null;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#clone()
	 */
	public GlobalSearchFilter clone() {
		final GlobalSearchFilterImpl gsFilter = new GlobalSearchFilterImpl();

		gsFilter.criteriaFlags = this.criteriaFlags;
		gsFilter.maxResults = this.maxResults;
		gsFilter.searchField = this.searchField;
		gsFilter.searchString = this.searchString;
		gsFilter.source = this.source;
		gsFilter.threshold = this.threshold;
		gsFilter.timeLimit = this.timeLimit;
		gsFilter.searchLanguage = this.searchLanguage;
		gsFilter.mainCategory = this.mainCategory;
		gsFilter.subCategory = this.subCategory;
		gsFilter.startTime = this.startTime;
		gsFilter.endTime = this.endTime;
		gsFilter.content = this.content;
		gsFilter.maxParentalRating = this.maxParentalRating;
		gsFilter.minParentalRating = this.minParentalRating;
		gsFilter.maxStarRating = this.maxStarRating;
		gsFilter.minStarRating = this.minStarRating;
		gsFilter.currencyCode = this.currencyCode;
		gsFilter.catalogueId = this.catalogueId;
		gsFilter.classificationId = this.classificationId;
		gsFilter.posterClassificationMediaId = this.posterClassificationMediaId;
		gsFilter.thumbnailMediaClassificationId = this.thumbnailMediaClassificationId;
		gsFilter.thumbnailUrlType = this.thumbnailUrlType;
		gsFilter.endYearOfRelease = this.endYearOfRelease;
		gsFilter.startYearOfRelease = this.startYearOfRelease;
		gsFilter.offerId = this.offerId;
		gsFilter.entitlement = this.entitlement;
		gsFilter.filterMask = this.filterMask;
		gsFilter.collapseEnabled = this.collapseEnabled;
		gsFilter.subscriptionEntitlementEnabled = this.subscriptionEntitlementEnabled;
		gsFilter.audioLang = this.audioLang;
		gsFilter.subLang = this.subLang;
		gsFilter.audioOrSubtitleLang = this.audioOrSubtitleLang;
		gsFilter.broadcasterName = this.broadcasterName;
		gsFilter.regionId = this.regionId;
		gsFilter.countryOfProduction = this.countryOfProduction;
		/*Below two members are non modifiable objects.*/
		gsFilter.groupLocator = this.groupLocator;
		gsFilter.collpasedInfo = this.collpasedInfo;

		if (this.serviceFilter != null) {
			gsFilter.serviceFilter = new ServiceFilterImpl((ServiceFilterImpl)this.serviceFilter);
		}

		if (this.recsFilter != null) {
			gsFilter.recsFilter = new RecommendationFilterParamImpl((RecommendationFilterParamImpl)this.recsFilter);
		}

		if (this.dlnaFilter != null) {
			gsFilter.dlnaFilter = new DLNAFilterParamImpl((DLNAFilterParamImpl)this.dlnaFilter);
		}

		if (this.historyFilter != null) {
			gsFilter.historyFilter = new PurchaseHistoryFilterParamImpl((PurchaseHistoryFilterParamImpl)this.historyFilter);
		}

		if (this.dvrFilters != null) {
			gsFilter.dvrFilters = new DVRFilter[this.dvrFilters.length];
			for (int loopIndex = 0; loopIndex < this.dvrFilters.length; loopIndex++) {
				gsFilter.dvrFilters[loopIndex] = new DVRFilterImpl(
						(DVRFilterImpl)this.dvrFilters[loopIndex]);
			}
		}

		if (this.originFilters != null) {
			gsFilter.originFilters = new ContentOriginFilter[this.originFilters.length];
			for (int loopIndex = 0; loopIndex < this.originFilters.length; loopIndex++) {
				gsFilter.originFilters[loopIndex] = new ContentOriginFilterImpl(
						(ContentOriginFilterImpl)this.originFilters[loopIndex]);
			}
		}

		if (this.classificationKeys != null) {
			gsFilter.classificationKeys = new String[this.classificationKeys.length];
			for (int loopIndex = 0; loopIndex < this.classificationKeys.length; loopIndex++) {
				gsFilter.classificationKeys[loopIndex] = this.classificationKeys[loopIndex];
			}
		}

		if (this.locators != null) {
			gsFilter.locators = new Locator[this.locators.length];
			for (int loopIndex = 0; loopIndex < this.locators.length; loopIndex++) {
				gsFilter.locators[loopIndex] = this.locators[loopIndex];
			}
		}

		gsFilter.profileId = this.profileId;
		gsFilter.startString = this.startString;
		gsFilter.circularMode = this.circularMode;
		gsFilter.skipCount = this.skipCount;
		gsFilter.searchType = this.searchType;
		gsFilter.channelNumber = this.channelNumber;
		gsFilter.expiryDate = this.expiryDate;
		gsFilter.contentResidentStatus = this.contentResidentStatus;
		gsFilter.contentViewedStatus = this.contentViewedStatus;
		gsFilter.direction = this.direction;
		gsFilter.purchasableProperty = this.purchasableProperty;
		gsFilter.resultElementType = this.resultElementType;
		gsFilter.gridItemType = this.gridItemType;
		gsFilter.gridQueryDirection = this.gridQueryDirection;
		gsFilter.offerType=this.offerType;
		gsFilter.episodeNumber = this.episodeNumber;
		gsFilter.seasonNumber = this.seasonNumber;
		gsFilter.cmdcContentLocator = this.cmdcContentLocator;
		gsFilter.isArchivedContent = this.isArchivedContent;

		return gsFilter;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSource(int)
	 */
	public void setSource(final int source) throws IllegalArgumentException {
		if ((source < SourceType.BROADCAST) || (source > SourceType.ALL)) {
			throw new IllegalArgumentException();
		}

		this.source = source;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMaxResults(int)
	 */
	public void setMaxResults(final int maxResults) throws IllegalArgumentException {
		if (maxResults < 0) {
			throw new IllegalArgumentException();
		}

		this.maxResults = maxResults;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setThreshold(int)
	 */
	public void setThreshold(final int threshold) throws IllegalArgumentException {
		if (threshold < 0) {
			throw new IllegalArgumentException();
		}

		this.threshold = threshold;
	}

	public void setPropertyGroup(final int propertyGroup){

	}

	public int getPropertyGroup(){
		return 0;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setSearchString(java.lang.String)
	 */
	public void setSearchString(final String searchString)
			throws IllegalArgumentException {
		if (searchString == null) {
			throw new IllegalArgumentException();
		}

		this.searchString = searchString;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SEARCH_STRING;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCriteriaFlags(long)
	 */
	public void setCriteriaFlags(final long criteria) throws IllegalArgumentException {
		if (criteria < SearchCriteriaFlags.FLAG_SD_EVENT) {
			throw new IllegalArgumentException();
		}

		this.criteriaFlags = criteria;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CRITERIA_FLAGS;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setTimeout(int)
	 */
	public void setTimeLimit(final int timeout) throws IllegalArgumentException {
		if (timeout < 0) {
			throw new IllegalArgumentException();
		}

		this.timeLimit = timeout;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSearchField(int)
	 */
	public void setSearchField(final int searchField) throws IllegalArgumentException {
		if ((searchField < SearchFields.TITLE)
				|| (searchField > SearchFields.ALL_STRING_FIELDS)) {
			throw new IllegalArgumentException();
		}

		this.searchField = searchField;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SEARCH_FIELD;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSearchLanguage(java.lang.String)
	 */
	public void setSearchLanguage(final String searchLanguage)
			throws IllegalArgumentException {
		if (searchLanguage == null) {
			throw new IllegalArgumentException();
		}
		if (searchLanguage.length() != 3) {
			throw new IllegalArgumentException();
		}

		this.searchLanguage = searchLanguage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setRegionId(java.lang.String)
	 */
	public void setRegionId(final String regionId) throws IllegalArgumentException {
		if (regionId == null) {
			throw new IllegalArgumentException();
		}
		this.regionId = regionId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_REGION_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setStartTime(int)
	 */
	public void setStartTime(final int startTime) throws IllegalArgumentException {
		if (startTime <= 0) {
			throw new IllegalArgumentException();
		}

		this.startTime = startTime;
		this.filterMask |= SearchFilterMask.FILTER_MASK_START_TIME;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setEndTime(int)
	 */
	public void setEndTime(final int endTime) throws IllegalArgumentException {
		if (endTime <= 0) {
			throw new IllegalArgumentException();
		}

		this.endTime = endTime;
		this.filterMask |= SearchFilterMask.FILTER_MASK_END_TIME;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setGridQueryDirection(int)
	 */
	public void setGridQueryDirection(final int gridQueryDirection) {
		if ((gridQueryDirection <= 0) || (gridQueryDirection > GridQueryDirection.GRID_QUERY_DIRECTION_REVERSE)) {
			throw new IllegalArgumentException();
		}

		this.gridQueryDirection = gridQueryDirection;
		this.filterMask |= SearchFilterMask.FILTER_MASK_GRID_QUERY_DIRECTION_MASK;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setContentType(int)
	 */
	public void setContentType(final int content) throws IllegalArgumentException {
		if ((content < ContentType.AUDIO_ONLY) || (content > ContentType.ALL)) {
			throw new IllegalArgumentException();
		}

		this.content = content;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CONTENT_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMinParentalRating(int)
	 */
	public void setMinParentalRating(final int minParentalRating)
			throws IllegalArgumentException {
		if (minParentalRating < 0) {
			throw new IllegalArgumentException();
		}

		this.minParentalRating = minParentalRating;
		this.filterMask |= SearchFilterMask.FILTER_MASK_MIN_PARENTAL_RATING;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMaxParentalRating(int)
	 */
	public void setMaxParentalRating(final int maxParentalRating)
			throws IllegalArgumentException {
		if (maxParentalRating < 0) {
			throw new IllegalArgumentException();
		}

		this.maxParentalRating = maxParentalRating;
		this.filterMask |= SearchFilterMask.FILTER_MASK_MAX_PARENTAL_RATING;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMaxStarRating(int)
	 */
	public void setMaxStarRating(final int maxStarRating)
			throws IllegalArgumentException {
		if (maxStarRating < 0) {
			throw new IllegalArgumentException();
		}

		this.maxStarRating = maxStarRating;
		this.filterMask |= SearchFilterMask.FILTER_MASK_MAX_STAR_RATING;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMinStarRating(int)
	 */
	public void setMinStarRating(final int minStarRating)
			throws IllegalArgumentException {
		if (minStarRating < 0) {
			throw new IllegalArgumentException();
		}

		this.minStarRating = minStarRating;
		this.filterMask |= SearchFilterMask.FILTER_MASK_MIN_STAR_RATING;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#subscriptionEntitlement(boolean)
	 */
	public void subscriptionEntitlement(final boolean isEnable) {
		this.subscriptionEntitlementEnabled = isEnable;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SUBSCRIPTION_ENTITLEMENT;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCategory(com.nds.epg.si.event.EventCategory)
	 */
	public void setCategory(final EventCategory evtCategory)
			throws IllegalArgumentException {
		if (evtCategory == null) {
			throw new IllegalArgumentException();
		}

		this.mainCategory = ((DVBEventCategory) evtCategory).getMainCategory();
		this.subCategory = ((DVBEventCategory) evtCategory).getSubCategory();

		if (this.mainCategory != GenericEventCategory.CATEGORY_NONE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_MAIN_CATEGORY;
		}
		if (this.subCategory != IDVBGenre.SUB_CATEGORY_ALL) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_SUB_CATEGORY;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCurrencyCode(String)
	 */
	public void setCurrencyCode(final String currencyCode)
			throws IllegalArgumentException {
		if (currencyCode == null) {
			throw new NullPointerException();
		}
		if (currencyCode.length() != 3) {
			throw new IllegalArgumentException();
		}

		this.currencyCode = currencyCode;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CURRENCY_CODE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCatalogueId(int)
	 */
	public void setCatalogueId(final int catalogueId) throws IllegalArgumentException {
		if (catalogueId < 0) {
			throw new IllegalArgumentException();
		}

		this.catalogueId = catalogueId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CATALOGUE_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setClassificationId(int)
	 */
	public void setClassificationId(final int classificationId)
			throws IllegalArgumentException {
		if (classificationId < 0) {
			throw new IllegalArgumentException();
		}

		this.classificationId = classificationId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CLASSIFICATION_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setPosterMediaClassificationId(int)
	 */
	public void setPosterMediaClassificationId(final int classificationId)
			throws IllegalArgumentException {
		if (classificationId < 0) {
			throw new IllegalArgumentException();
		}

		this.posterClassificationMediaId = classificationId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_POSTER_CLASSIFICATION_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setThumbNailMediaClassificationId(int)
	 */
	public void setThumbNailMediaClassificationId(final int classificationId)
			throws IllegalArgumentException {
		if (classificationId < 0) {
			throw new IllegalArgumentException();
		}

		this.thumbnailMediaClassificationId = classificationId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID;
	}


	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMinYearOfRelease(int)
	 */
	public void setStartYearOfRelease(final int minYearOfRelease)
			throws IllegalArgumentException {
		if (minYearOfRelease < 0) {
			throw new IllegalArgumentException();
		}

		this.startYearOfRelease = minYearOfRelease;
		this.filterMask |= SearchFilterMask.FILTER_MASK_START_RELEASE_YEAR;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMaxYearOfRelease(int)
	 */
	public void setEndYearOfRelease(final int maxYearOfRelease)
			throws IllegalArgumentException {
		if (maxYearOfRelease < 0) {
			throw new IllegalArgumentException();
		}

		this.endYearOfRelease = maxYearOfRelease;
		this.filterMask |= SearchFilterMask.FILTER_MASK_END_RELEASE_YEAR;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#collapseResults(boolean)
	 */
	public void collapseResults(final boolean enable) {
		this.collapseEnabled = enable;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setAudioLanguage(java.lang
	 * .String)
	 */
	public void setAudioLanguage(final String audioLang)
			throws IllegalArgumentException {
		if (audioLang == null) {
			throw new IllegalArgumentException();
		}
		if (audioLang.length() != 3) {
			throw new IllegalArgumentException();
		}
		this.audioLang = audioLang;
		this.filterMask |= SearchFilterMask.FILTER_MASK_AUDIO_LANG;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSubtitleLanguage(java.
	 * lang.String)
	 */
	public void setSubtitleLanguage(final String subLang)
			throws IllegalArgumentException {
		if (subLang == null) {
			throw new IllegalArgumentException();
		}
		if (subLang.length() != 3) {
			throw new IllegalArgumentException();
		}
		this.subLang = subLang;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SUBTITLE_LANG;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setLanguage(int,java.lang
	 * .String)
	 */
	public void setLanguage(final int langType, final String lang)
			throws IllegalArgumentException {
		if ((lang == null) || (lang.length() != 3)) {
			throw new IllegalArgumentException();
		}

		switch (langType) {
		case AUDIO_LANG:
			this.audioLang = lang;
			this.filterMask |= SearchFilterMask.FILTER_MASK_AUDIO_LANG;
			break;

		case SUBTITLE_LANG:
			this.subLang = lang;
			this.filterMask |= SearchFilterMask.FILTER_MASK_SUBTITLE_LANG;
			break;

		case AUDIO_LANG | SUBTITLE_LANG:
			this.audioLang = lang;
			this.subLang = lang;
			this.filterMask |= SearchFilterMask.FILTER_MASK_AUDIO_LANG;
			this.filterMask |= SearchFilterMask.FILTER_MASK_SUBTITLE_LANG;
			break;

		case AUDIO_OR_SUBTITLE_LANG:
			this.audioOrSubtitleLang = lang;
			this.filterMask |= SearchFilterMask.FILTER_MASK_AUDIO_OR_SUBTITLE_LANG;
			break;

		default:
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCountryOfProduction(java.lang
	 *      .String)
	 */
	public void setCountryOfProduction(final String countryOfProduction)
			throws IllegalArgumentException {
		if (countryOfProduction == null) {
			throw new IllegalArgumentException();
		}
		this.countryOfProduction = countryOfProduction;
		this.filterMask |= SearchFilterMask.FILTER_MASK_COUNTRY_OF_PRODUCTION;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setBroadcasterName(java.lang.
	 *      String)
	 */
	public void setBroadcasterName(final String broadcasterName)
			throws IllegalArgumentException {
		if (broadcasterName == null) {
			throw new IllegalArgumentException();
		}
		this.broadcasterName = broadcasterName;
		this.filterMask |= SearchFilterMask.FILTER_MASK_BROADCASTER;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setProfileId(java.lang.String)
	 */
	public void setProfileId(final String profileId) throws NullPointerException {
		if (profileId == null) {
			throw new NullPointerException();
		}
		this.profileId = profileId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_PROFILE_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setGroupContentLocator(Locator)
	 */
	public void setGroupContentLocator(final Locator groupLocator) throws IllegalArgumentException {
		if ((groupLocator == null) || (groupLocator.getType() != Locator.LOCATOR_TYPE_GROUP_CONTENT)) {
			throw new IllegalArgumentException();
		}
		this.groupLocator = groupLocator;
		this.filterMask |= SearchFilterMask.FILTER_MASK_GROUP_CONTENT_LOCATOR;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setOfferId(int)
	 */
	public void setOfferId(final long offerId) throws IllegalArgumentException {
		if (offerId < 0) {
			throw new IllegalArgumentException();
		}
		this.offerId = offerId;
		this.filterMask |= SearchFilterMask.FILTER_MASK_OFFER_ID;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setSkipCount(int)
	 */
	public void setSkipCount(final int count) {
		this.skipCount = count;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SKIP_COUNT;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setCircularMode(int)
	 */
	public void setCircularMode(final int mode) throws IllegalArgumentException {
		if ((mode != GlobalSearchFilter.CIRCULAR_MODE_ON)
				&& (mode != GlobalSearchFilter.CIRCULAR_MODE_OFF)) {
			throw new IllegalArgumentException();
		}
		this.circularMode = mode;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CIRCULAR_MODE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setFilterClassificationkeys(String)
	 */
	public void setFilterClassificationKeys(final String[] keys){
		if ((keys == null) || (keys.length == 0)){
			throw new IllegalArgumentException();
		}
		for (int count = 0; count < keys.length; count++){
			if ((keys[count] == null) ||(keys[count].length() == 0)){
				throw new IllegalArgumentException();
			}
		}
		this.classificationKeys = keys;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CLASSIFICATION_KEYS;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setString(String,int)
	 */
	public void setString(final String string, final int type)
			throws IllegalArgumentException {
		if (string == null) {
			throw new NullPointerException();
		}

		switch (type) {
		case GlobalSearchFilter.SEARCH_FULL_STRING:
			this.searchString = string;
			this.filterMask |= SearchFilterMask.FILTER_MASK_SEARCH_STRING;
			break;
		case GlobalSearchFilter.SEARCH_START_STRING:
			this.startString = string;
			this.filterMask |= SearchFilterMask.FILTER_MASK_JUMP_STRING;
			break;
		default:
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchFilter#setLocators(com.nds.epg.appbase
	 * .Locator[])
	 */
	public void setLocators(final Locator[] locators) throws IllegalArgumentException,
			InvalidLocatorException {
		boolean isEventLocator = false;
		boolean isServiceLocator = false;

		if ((locators == null) || (locators.length == 0)) {
			throw new IllegalArgumentException();
		}

		this.locators = new Locator[locators.length];

		for (int idx = 0; idx < locators.length; idx++) {
			switch (locators[idx].getType()) {
			case Locator.LOCATOR_TYPE_DVB_SERVICE:
			case Locator.LOCATOR_TYPE_DVB_REF_SERVICE:
			case Locator.LOCATOR_TYPE_DVB_TS_SERVICE:
				isServiceLocator = true;
				break;
			case Locator.LOCATOR_TYPE_DVB_EVENT:
			case Locator.LOCATOR_TYPE_DVB_REF_EVENT:
			case Locator.LOCATOR_TYPE_DVB_TS_EVENT:
			case Locator.LOCATOR_TYPE_XTV_EVENT:
			case Locator.LOCATOR_TYPE_IP_EVENT:
			case Locator.LOCATOR_TYPE_HND_OBJECT:
			case Locator.LOCATOR_TYPE_GROUP_CONTENT:
			case Locator.LOCATOR_TYPE_LINK_EVENT:
				isEventLocator = true;
				break;
			default:
				throw new InvalidLocatorException(0,
						"Invalid Locator Type.");
			}
		}

		if (isServiceLocator && (!isEventLocator)) {
			this.locators = locators;
			this.filterMask |= SearchFilterMask.FILTER_MASK_SERVICE_LOCATOR_LIST;
		} else if ((!isServiceLocator) && isEventLocator) {
			this.locators = locators;
			this.filterMask |= SearchFilterMask.FILTER_MASK_CONTENT_LOCATOR_LIST;
		} else {
			throw new InvalidLocatorException(0,
					"Locator Type cannot be both service and Event.");
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setExtendedSearchParam()
	 */
	public void setExtendedSearchParam(
			final ExtendedSearchParam extndSearchParam)
			throws IllegalArgumentException, NullPointerException {

		if (extndSearchParam == null) {
			throw new NullPointerException();
		}

		final DLNAFilterParam dlnaFilter = DLNAFilterParam.getDLNAFilterParam();

		Object[] obj = extndSearchParam
				.getExtendedParam(ExtendedSearchParam.PARAM_TYPE_SEARCH_LOCATION_URL);

		if (obj == null || obj.length == 0) {
			/* SEARCH_LOCATION_URL is mandatory param */
			throw new IllegalArgumentException();
		} else {
			dlnaFilter.setParam(DLNAFilterParam.PARAM_TYPE_SEARCH_LOCATION_URL,
					obj);
		}

		obj = extndSearchParam
				.getExtendedParam(ExtendedSearchParam.PARAM_TYPE_DLNA_ITEM_TYPE);
		if (obj != null) {
			dlnaFilter.setParam(DLNAFilterParam.PARAM_TYPE_DLNA_ITEM_TYPE, obj);
		}

		ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[1];
		exFilterParam[0] = dlnaFilter;

		this.setExtendedFilterParam(exFilterParam);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.SearchFilter#setExtendedFilterParam(com.nds.
	 * epg.globalsearch.ExtendedFilterParam[])
	 */
	public void setExtendedFilterParam(final ExtendedFilterParam[] exFilterParam)
			throws IllegalArgumentException {
		int type = 0;

		if (exFilterParam == null || exFilterParam.length == 0) {
			throw new IllegalArgumentException();
		}

		final int size = exFilterParam.length;

		for (int i = 0; i < size; i++) {
			if (exFilterParam[i] == null) {
				throw new IllegalArgumentException();
			}
			type = exFilterParam[i].getParamType();
			if ((type < ExtendedFilterParam.FILTER_PARAM_TYPE_RECOMMENDATION)
					|| (type > ExtendedFilterParam.FILTER_PARAM_TYPE_PURCHASE_HISTORY)) {
				throw new IllegalArgumentException();
			}
		}

		for (int i = 0; i < size; i++) {
			type = exFilterParam[i].getParamType();
			switch (type) {
			case ExtendedFilterParam.FILTER_PARAM_TYPE_RECOMMENDATION:
				this.recsFilter = (RecommendationFilterParam) exFilterParam[i];
				break;
			case ExtendedFilterParam.FILTER_PARAM_TYPE_DLNA:
				this.dlnaFilter = (DLNAFilterParam) exFilterParam[i];
				updateDLNAFilterMask();
				break;
			case ExtendedFilterParam.FILTER_PARAM_TYPE_PURCHASE_HISTORY:
				this.historyFilter = (PurchaseHistoryFilterParam) exFilterParam[i];
				this.filterMask |= SearchFilterMask.FILTER_MASK_PURCHASE_HISTORY_PARAMS;
				break;
			default:
				break;
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSearchType(int)
	 */
	public void setSearchType(final int searchType) throws IllegalArgumentException {
		switch(searchType) {
		case SearchFilter.SEARCH_TYPE_NORMAL:
			this.searchType = searchType;
			/* clear recommendation filter mask bit */
			this.filterMask &= ~SearchFilterMask.FILTER_MASK_RECOMMENDATION_PARAMS;
			break;
		case SearchFilter.SEARCH_TYPE_RECOMMENDATION:
			this.searchType = searchType;
			/* set recommendation filter mask bit */
			this.filterMask |= SearchFilterMask.FILTER_MASK_RECOMMENDATION_PARAMS;
			break;
		default:
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setEntitlement(int)
	 */
	public void setEntitlement(final int entitlement) throws IllegalArgumentException {
		if (entitlement < SearchFilter.DISABLE || entitlement > SearchFilter.IGNORE) {
			throw new IllegalArgumentException();
		}

		if (entitlement == SearchFilter.ENABLE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_ENTITLEMENT;
		}
		this.entitlement = entitlement;
	}


	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setDVRFilters()
	 */
	public void setDVRFilters(final DVRFilter[] dvrFilters)
			throws IllegalArgumentException {

		if ((dvrFilters == null) || (dvrFilters.length == 0)) {
			throw new IllegalArgumentException();
		}
		this.dvrFilters = dvrFilters;
		this.filterMask |= SearchFilterMask.FILTER_MASK_DVR_FILTERS;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setChannelNumber()
	 */
	public void setChannelNumber(final int channelType, final int channelNumber)
			throws IllegalArgumentException {
		if ((channelNumber < 0) || (channelType != LOGICAL)) {
			throw new IllegalArgumentException();
		}
		this.channelNumber = channelNumber;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CHANNEL_NUMBER;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setExpiryDate()
	 */
	public void setExpiryDate(final long expiryDate) throws IllegalArgumentException {

		if (expiryDate <= 0) {
			throw new IllegalArgumentException();
		}

		this.expiryDate = expiryDate;
		this.filterMask |= SearchFilterMask.FILTER_MASK_EXPIRY_DATE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.SearchFilter#setContentResidentStatus()
	 */
	public void setContentResidentStatus(final int contentResidentFilter)
			throws IllegalArgumentException {

		if ((contentResidentFilter < SearchFilter.DISABLE)
				|| (contentResidentFilter > SearchFilter.IGNORE)) {
			throw new IllegalArgumentException();
		}

		if (contentResidentFilter != SearchFilter.IGNORE) {
			this.contentResidentStatus = contentResidentFilter;
			this.filterMask |= SearchFilterMask.FILTER_MASK_DISK_STORE_TYPE;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setContentViewedStatus(int)
	 */
	public void setContentViewedStatus(final int contentViewedFilter)
			throws IllegalArgumentException {

		if ((contentViewedFilter < SearchFilter.DISABLE) || (contentViewedFilter > SearchFilter.IGNORE)) {
			throw new IllegalArgumentException();
		}

		if (contentViewedFilter != SearchFilter.IGNORE) {
			this.contentViewedStatus = contentViewedFilter;
			this.filterMask |= SearchFilterMask.FILTER_MASK_VIEWED_CONTENT;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setPurchasableProperty(int)
	 */
	public void setPurchasableProperty(final int purchasableProperty) {
		if (purchasableProperty < SearchFilter.DISABLE
				|| purchasableProperty > SearchFilter.IGNORE) {
			throw new IllegalArgumentException();
		}

		if (purchasableProperty != SearchFilter.IGNORE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_PURCHASABLE_PROPERTY;
		}
		this.purchasableProperty = purchasableProperty;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setHasParentGroup(int)
	 */
	public void setHasParentGroup(final int hasParentGroup)
	{
		if (hasParentGroup < SearchFilter.DISABLE
				|| hasParentGroup > SearchFilter.IGNORE) {
			throw new IllegalArgumentException();
		}

		if (hasParentGroup != SearchFilter.IGNORE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_HAS_PARENT_GROUP;
		}else {
			this.filterMask &= ~SearchFilterMask.FILTER_MASK_HAS_PARENT_GROUP;
		}

		this.hasParentGroup = hasParentGroup;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setEpisodeNumber(int)
	 */
	public void setEpisodeNumber(final int episodeNumber)
	{
	    if (episodeNumber > 0) {
			this.episodeNumber = episodeNumber;
			this.filterMask |= SearchFilterMask.FILTER_MASK_EPISODE_NUMBER;
	    }else {
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setSeasonNumber(int)
	 */
	public void setSeasonNumber(final int seasonNumber)
	{
	    if (seasonNumber > 0) {
			this.seasonNumber = seasonNumber;
			this.filterMask |= SearchFilterMask.FILTER_MASK_SEASON_NUMBER;
	    } else {
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setContentOriginFilters(
	 * ContentOriginFilter[])
	 */
	public void setContentOriginFilters(
			final ContentOriginFilter[] originFilters) {
		if ((originFilters == null) || (originFilters.length == 0)) {
			throw new IllegalArgumentException();
		}

		for (int count = 0; count < originFilters.length; count++) {
			if (originFilters[count] == null) {
				throw new IllegalArgumentException();
			}
		}

		this.originFilters = originFilters;
		this.filterMask |= SearchFilterMask.FILTER_MASK_ORIGIN_FILTER_LIST;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setResultElementType(int)
	 */
	public void setResultElementType(final int resultElementType) {
		if (resultElementType < SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
				|| resultElementType > (SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
						| SearchFilter.RESULT_ELEMENT_TYPE_GROUP | SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM)) {
			throw new IllegalArgumentException();
		}

		this.resultElementType = resultElementType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_RESULT_ELEMENT_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setGroupType(int)
	 */
	public void setGroupType(final int groupType) {
		if (groupType < GroupContent.GROUP_TYPE_PUSH) {
			throw new IllegalArgumentException();
		}

		this.groupType = groupType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_GROUP_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMaxResults()
	 */
	public int getMaxResults() {
		return this.maxResults;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSource()
	 */
	public int getSource() {
		return this.source;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setResultWindowSize(int windowSize)
	 */
	public void setResultWindowSize(final int windowSize) {
		if (windowSize <= 0) {
			throw new IllegalArgumentException();
		}
		this.resultWindowSize = windowSize;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getThreshold()
	 */
	public int getThreshold() {
		return this.threshold;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getSearchString()
	 */
	public String getSearchString() {
		return this.searchString;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getCriteria()
	 */
	public long getCriteriaFlags() {
		return this.criteriaFlags;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getTimeout()
	 */
	public int getTimeLimit() {
		return this.timeLimit;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSearchField()
	 */
	public int getSearchField() {
		return this.searchField;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSearchLanguage()
	 */
	public String getSearchLanguage() {
		return this.searchLanguage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getRegionId()
	 */
	public String getRegionId() {
		return this.regionId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getStartTime()
	 */
	public int getStartTime() {
		return this.startTime;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getEndTime()
	 */
	public int getEndTime() {
		return this.endTime;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getGridQueryDirection()
	 */
	public int getGridQueryDirection() {
		return this.gridQueryDirection;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getContent()
	 */
	public int getContentType() {
		return this.content;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMinParentalRating()
	 */
	public int getMinParentalRating() {
		return this.minParentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMaxParentalRating()
	 */
	public int getMaxParentalRating() {
		return this.maxParentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMaxStarRating()
	 */
	public int getMaxStarRating() {
		return this.maxStarRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMinStarRating()
	 */
	public int getMinStarRating() {
		return this.minStarRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSubscriptionEntitlement()
	 */
	public boolean getSubscriptionEntitlement() {
		return this.subscriptionEntitlementEnabled;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getCategory()
	 */
	public EventCategory getCategory() {
		return new DVBEventCategoryImpl(this.mainCategory, this.subCategory);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getCurrencyCode()
	 */
	public String getCurrencyCode() {
		return this.currencyCode;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getCatalogueId()
	 */
	public int getCatalogueId() {
		return this.catalogueId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getClassificationId()
	 */
	public int getClassificationId() {
		return this.classificationId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getPosterMediaClassificationId()
	 */
	public int getPosterMediaClassificationId() {
		return this.posterClassificationMediaId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getThumbNailMediaClassificationId()
	 */
	public int getThumbNailMediaClassificationId() {
		return this.thumbnailMediaClassificationId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMinYearOfRelease()
	 */
	public int getStartYearOfRelease() {
		return this.startYearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getMaxYearOfRelease()
	 */
	public int getEndYearOfRelease() {
		return this.endYearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#isCollapseEnabled()
	 */
	public boolean isCollapseEnabled() {
		return this.collapseEnabled;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getAudioLanguage()
	 */
	public String getAudioLanguage() {
		return this.audioLang;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSubtitleLangauge()
	 */
	public String getSubtitleLangauge() {
		return this.subLang;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getLangauge(int)
	 */
	public String getLanguage(final int langType) throws IllegalArgumentException {
		String lang = null;

		switch (langType) {
		case AUDIO_LANG:
			lang = this.audioLang;
			break;

		case SUBTITLE_LANG:
			lang = this.subLang;
			break;

		case AUDIO_LANG | SUBTITLE_LANG:
			if (this.audioLang.equals(this.subLang)) {
				lang = this.audioLang;
			}
			break;

		case AUDIO_OR_SUBTITLE_LANG:
			lang = this.audioOrSubtitleLang;
			break;

		default:
			throw new IllegalArgumentException();
		}
		return lang;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getCountryOfProduction()
	 */
	public String getCountryOfProduction() {
		return this.countryOfProduction;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getBroadcasterName()
	 */
	public String getBroadcasterName() {
		return this.broadcasterName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getExtendedSearchParam()
	 */
	public ExtendedSearchParam getExtendedSearchParam() {
		if (this.dlnaFilter == null) {
			return null;
		}
		else {
			final ExtendedSearchParam exSearchParam = ExtendedSearchParam.getExtendedSearchParam();
			Object[] obj = dlnaFilter.getParam(DLNAFilterParam.PARAM_TYPE_DLNA_ITEM_TYPE);
			if (obj != null) {
				exSearchParam.setExtendedParam(ExtendedSearchParam.PARAM_TYPE_DLNA_ITEM_TYPE, obj);
			}
			obj = dlnaFilter.getParam(DLNAFilterParam.PARAM_TYPE_SEARCH_LOCATION_URL);
			if (obj != null) {
				exSearchParam.setExtendedParam(ExtendedSearchParam.PARAM_TYPE_SEARCH_LOCATION_URL, obj);
			}
			return exSearchParam;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getSearchType()
	 */
	public int getSearchType() {
		return this.searchType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getProfileId()
	 */
	public String getProfileId() {
		return this.profileId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getGroupContentLocator()
	 */
	public Locator getGroupContentLocator() {
		return this.groupLocator;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getOfferId()
	 */
	public long getOfferId() {
		return this.offerId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getSkipCount()
	 */
	public int getSkipCount() {
		return this.skipCount;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getCircularMode()
	 */
	public int getCircularMode() {
		return this.circularMode;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getFilterClassificationKeys()
	 */
	public String[] getFilterClassificationKeys() {
		return this.classificationKeys;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getString(int)
	 */
	public String getString(final int type) throws IllegalArgumentException {
		String retString = null;
		switch (type) {
		case GlobalSearchFilter.SEARCH_FULL_STRING:
			retString = this.searchString;
			break;
		case GlobalSearchFilter.SEARCH_START_STRING:
			retString = this.startString;
			break;
		default:
			throw new IllegalArgumentException();
		}
		return retString;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getEntitlement()
	 */
	public int getEntitlement() {
		return this.entitlement;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getExtendedFilterParam(int)
	 */
	public ExtendedFilterParam getExtendedFilterParam(final int type)
			throws IllegalArgumentException {
		ExtendedFilterParam exFilterParam = null;
		switch (type) {
		case ExtendedFilterParam.FILTER_PARAM_TYPE_RECOMMENDATION:
			exFilterParam = this.recsFilter;
			break;
		case ExtendedFilterParam.FILTER_PARAM_TYPE_DLNA:
			exFilterParam = this.dlnaFilter;
			break;
		case ExtendedFilterParam.FILTER_PARAM_TYPE_PURCHASE_HISTORY:
			exFilterParam = this.historyFilter;
			break;
		default:
			throw new IllegalArgumentException();
		}
		return exFilterParam;
	}

	/*
	 * (non-Javadoc) Method to update DLNA filter mask
	 */
	private void updateDLNAFilterMask() {
		Object[] obj = this.dlnaFilter
				.getParam(DLNAFilterParam.PARAM_TYPE_SEARCH_LOCATION_URL);

		if (obj == null) {
			/* SEARCH_LOCATION_URL is a mandatory param */
			this.dlnaFilter = null;
			throw new IllegalArgumentException();
		} else {
			this.filterMask |= SearchFilterMask.FILTER_MASK_SEARCH_DEVICE;
		}

		obj = this.dlnaFilter
				.getParam(DLNAFilterParam.PARAM_TYPE_DLNA_ITEM_TYPE);

		if (obj != null) {
			final int itemType = ((Integer) obj[0]).intValue();
			if (DLNASearchItemType.DLNA_ITEM_TYPE_INVALID != itemType) {
				this.filterMask |= SearchFilterMask.FILTER_MASK_DLNA_ITEM_TYPE;
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getLocators()
	 */
	public Locator[] getLocators() {
		return this.locators;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getDVRFilters()
	 */
	public DVRFilter[] getDVRFilters() {
		return this.dvrFilters;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getChannelNumber()
	 */
	public int getChannelNumber(final int channelType)
			throws IllegalArgumentException {
		if (LOGICAL != channelType) {
			throw new IllegalArgumentException();
		}
		return this.channelNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getExpiryDate()
	 */
	public long getExpiryDate() {
		return this.expiryDate;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.SearchFilter#getContentResidentStatus()
	 */
	public int getContentResidentStatus() {
		return this.contentResidentStatus;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getContentViewedStatus()
	 */
	public int getContentViewedStatus() {
		return this.contentViewedStatus;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setSearchDirection()
	 */
	public void setSearchDirection(final int direction)
			throws IllegalArgumentException {
		if ((direction < GlobalSearchFilter.DIRECTION_FORWARD_FIRST)
				|| (direction > GlobalSearchFilter.DIRECTION_BACKWARD_LAST)) {
			throw new IllegalArgumentException();
		}
		this.direction = direction;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SEARCH_DIRECTION;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getSearchDirection()
	 */
	public int getSearchDirection() {
		return this.direction;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getPurchasableProperty()
	 */
	public int getPurchasableProperty() {
		return this.purchasableProperty;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchFilter#getHasParentGroup()
	 */
	public int getHasParentGroup()
	{
		return this.hasParentGroup;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getContentOriginFilters()
	 */
	public ContentOriginFilter[] getContentOriginFilters() {
		return this.originFilters;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getResultElementType()
	 */
	public int getResultElementType() {
		return this.resultElementType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getGroupType()
	 */
	public int getGroupType() {
		return this.groupType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setCollapsedInfo()
	 */
	public void setCollapsedInfo(final CollapsedInfo collapsedInfo)
			throws IllegalArgumentException {
		if (collapsedInfo == null) {
			throw new IllegalArgumentException();
		}
		this.collpasedInfo = collapsedInfo;
		this.filterMask |= SearchFilterMask.FILTER_MASK_COLLAPSED_INFO;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getCollapsedInfo()
	 */
	public CollapsedInfo getCollapsedInfo() {
		return this.collpasedInfo;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getResultWindowSize()
	 */
	public int getResultWindowSize() {
		return this.resultWindowSize;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setResultElementGridItemType()
	 */
	public void setResultElementGridItemType(final int gridItemType)
			throws IllegalArgumentException {
		if ((gridItemType < SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE)
				|| (gridItemType > SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE)) {
			throw new IllegalArgumentException();
		}
		this.gridItemType = gridItemType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_GRID_ITEM_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getResultElementGridItemType()
	 */
	public int getResultElementGridItemType() {
		return this.gridItemType;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setEventFilterEPGInfoMask(int)
	 */
	public void setEPGInfoMask(final int epgInfoMask, final boolean negate) {
		if (epgInfoMask < 0) {
			throw new IllegalArgumentException();
		} else {
			this.epgInfoMask = epgInfoMask;
			this.negateEpgInfoMask = negate;
			this.filterMask |= SearchFilterMask.FILTER_MASK_EPG_INFO_MASK;
		}
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getEPGInfoMask()
	 */
	public int getEPGInfoMask() {
		return this.epgInfoMask;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#isEPGInfoMaskNegated()
	 */
	public boolean isEPGInfoMaskNegated() {
		return this.negateEpgInfoMask;
	}

	/* (non-Javadoc)
     * @see com.nds.epg.globalsearch.GlobalSearchFilter#includeClientId(boolean)
     */
    public void includeClientId(boolean enable) {
        this.isClientIdEnabled = enable;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.globalsearch.GlobalSearchFilter#isClientIdEnabled()
     */
    public boolean isClientIdEnabled(){
    	return this.isClientIdEnabled;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.globalsearch.SearchFilter#setOfferType()
     */
	public void setOfferType(final int offerType) {
		if ((offerType <= BookingOptions.PURCHASED_OFFER_TYPE_NONE)
				|| (offerType > BookingOptions.PURCHASED_OFFER_TYPE_BUY_TO_OWN)) {
			throw new IllegalArgumentException();
		}
		this.offerType = offerType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_OFFER_TYPE;
	}

    /* (non-Javadoc)
     * @see com.nds.epg.globalsearch.SearchFilter#getOfferType()
     */
	public int getOfferType() {
		return this.offerType;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setServiceFilters(com.nds.epg.globalsearch.ServiceFilter)
	 */
	public void setServiceFilter(final ServiceFilter serviceFilter) {
		if (serviceFilter == null) {
			throw new IllegalArgumentException();
		}
		this.serviceFilter = serviceFilter;
		this.filterMask |= SearchFilterMask.FILTER_MASK_SERVICE_FILTERS;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getServiceFilters()
	 */
	public ServiceFilter getServiceFilter() {
		return this.serviceFilter;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setJumpLocator()
	 */
	public void setJumpLocator(Locator locator) {
		if (locator == null) {
			throw new IllegalArgumentException();
		}
		this.jumpLocator = locator;
		this.filterMask |= SearchFilterMask.FILTER_MASK_JUMP_LOCATOR;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getJumpLocator()
	 */
	public Locator getJumpLocator() {
		return this.jumpLocator;
	}

	/*
	* (non-Javadoc)
	*
	* @see com.nds.epg.globalsearch.GlobalSearchFilter#setThumbNailUrlType(int)
	*/
	public void setThumbNailUrlType(final int thumbnailUrlType)
			throws IllegalArgumentException {
				if ((thumbnailUrlType < GlobalSearchFilter.THUMBNAIL_URL_TYPE_POSTER) ||
					(thumbnailUrlType > GlobalSearchFilter.THUMBNAIL_URL_TYPE_BARKER_CHANNEL)) {
				throw new IllegalArgumentException();
			}

		this.thumbnailUrlType = thumbnailUrlType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_THUMBNAIL_URL_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getEpisodeNumber()
	 */
	public int getEpisodeNumber() {
		return this.episodeNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getSeasonNumber()
	 */
	public int getSeasonNumber() {
		return this.seasonNumber;
	}


	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setCMDCContentLocator()
	 */
	public void setCMDCContentLocator(String contentLocator) {
	    if (contentLocator == null) {
			throw new IllegalArgumentException();
		}
	    this.cmdcContentLocator = contentLocator;
	    this.filterMask |= SearchFilterMask.FILTER_MASK_CMDC_CONTENT_LOCATOR;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getCMDCContentLocator()
	 */
	public String getCMDCContentLocator() {
	    return this.cmdcContentLocator;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setContentArchivedStatus(int)
	 */
	public void setContentArchivedStatus(final int isArchivedContent) {
		if (isArchivedContent < SearchFilter.DISABLE
				|| isArchivedContent > SearchFilter.IGNORE) {
			throw new IllegalArgumentException();
		}

		if (isArchivedContent != SearchFilter.IGNORE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_ARCHIVED_CONTENT;
		}else {
			this.filterMask &= ~SearchFilterMask.FILTER_MASK_ARCHIVED_CONTENT;
		}

		this.isArchivedContent = isArchivedContent;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getContentArchievedStatus()
	 */
	public int getContentArchievedStatus(){
		return this.isArchivedContent;
	}

}
//[FEATURE_GLOBAL_SEARCH_END]//

