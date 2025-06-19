/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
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
 *  File Name           :  AutoCompleteSearchFilterImpl.java					*
 *  Author              :  Abhoy Goyal				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  														*
 *                      :  		                                       	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.core.si.event.IDVBGenre;
import com.nds.core.util.InvalidLocatorException;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.ExtendedSearchParam;
import com.nds.epg.globalsearch.SearchCriteriaFlags;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.GenericEventCategory;
import  com.nds.epg.xtvsi.BookingOptions;

public class AutoCompleteSearchFilterImpl extends AutoCompleteSearchFilter {
	/*
	 * Holds the DVR filters for booking type, event status & classification
	 * type.
	 */
	private DVRFilter[] dvrFilters;

	/*
	 * Holds the locator array object
	 */
	private Locator[] locators;

	/*
	 * Holds the ContentOriginFilter array.
	 */
	private ContentOriginFilter[] originFilters;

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
	 * Holds the criteria
	 */
	private long criteriaFlags;

	/*
	 * Holds the filter mask i.e. what all filters are requested by application.
	 */
	private long filterMask;

	/*
	 * Holds the max number of results to be fetched.
	 */
	private int maxResults;

	/*
	 * Holds the source types on which the search should be pursued.
	 */
	private int sourceType;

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
	 * Maximum Year of Release.
	 */
	private int endYearOfRelease;

	/*
	 * Minimum Year of Release.
	 */
	private int startYearOfRelease;

	/*
	 * Search Type.
	 */
	private int searchType;

	/*
	 * Result Element Type
	 */
	private int resultElementType;

	/*
	 * Offer type filter.
	 */
	private int offerType;

	/*
	* is purchasable flag.
	*/
	private int purchasableProperty;

	/*
	 *  hasParentGroup flag.
	 */
	private int hasParentGroup;

	/*
	 * subscription Entitlement Enabled.
	 */
	private boolean subscriptionEntitlementEnabled;

	/*
	 * Whether next char support is enabled or not.
	 */
	private boolean enableNextChar;

	/**
	 * Default constructor to get the <code>AutoCompleteSearchFilterImpl</code>
	 * object. <br>
	 * This object will be crated with default filter values. <br>
	 * Application can override the default values using the set methods.
	 */
	public AutoCompleteSearchFilterImpl() {
		this.criteriaFlags = SearchCriteriaFlags.FLAG_NONE;
		this.maxResults = AutoCompleteSearchFilter.DEFAULT_MAX_AUTO_COMPLETE_SEARCH_RESULTS;
		this.searchField = SearchFields.ALL_STRING_FIELDS;
		this.sourceType = SourceType.ALL;
		this.timeLimit = 0;
		this.searchLanguage = new String (ISO639Lang.English);
		this.mainCategory = DVBEventCategory.CATEGORY_NONE;
		this.subCategory = DVBEventCategory.CATEGORY_NONE;
		this.startTime = 0;
		this.endTime = 0;
		this.maxParentalRating = 0;
		this.minParentalRating = 0;
		this.maxStarRating = 0;
		this.minStarRating = 0;
		this.currencyCode = null;
		this.catalogueId = 0;
		this.classificationId = 0;
		this.posterClassificationMediaId = 0;
		this.thumbnailMediaClassificationId = 0;
		this.endYearOfRelease = 0;
		this.startYearOfRelease = 0;
		this.filterMask = SearchFilterMask.FILTER_MASK_NONE;
		this.searchType = SearchFilter.SEARCH_TYPE_NORMAL;
		this.subscriptionEntitlementEnabled = false;
		this.audioLang = null;
		this.subLang = null;
		this.audioOrSubtitleLang = null;
		this.broadcasterName = null;
		this.regionId = null;
		this.countryOfProduction = null;
		this.locators = null;
		this.profileId = null;
		this.enableNextChar = false;
		this.originFilters = null;
		this.resultElementType = SearchFilter.RESULT_ELEMENT_TYPE_GROUP | SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL;
		this.offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;
		this.dvrFilters = null;
		this.purchasableProperty = SearchFilter.IGNORE;
        this.hasParentGroup = SearchFilter.IGNORE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSource(int)
	 */
	public void setSource(final int source) throws IllegalArgumentException {
		if ((source < SourceType.BROADCAST) || (source > SourceType.ALL))
			throw new IllegalArgumentException();

		this.sourceType = source;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMaxResults(int)
	 */
	public void setMaxResults(final int maxResults) throws IllegalArgumentException {
		if (maxResults < 0)
			throw new IllegalArgumentException();

		this.maxResults = maxResults;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCriteriaFlags(long)
	 */
	public void setCriteriaFlags(final long criteria) throws IllegalArgumentException {
		if (criteria < SearchCriteriaFlags.FLAG_SD_EVENT)
			throw new IllegalArgumentException();

		this.criteriaFlags = criteria;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CRITERIA_FLAGS;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setTimeLimit(int)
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
				|| (searchField > SearchFields.ALL_STRING_FIELDS))
			throw new IllegalArgumentException();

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
		if (searchLanguage == null)
			throw new IllegalArgumentException();
		if ((searchLanguage.length() != 3))
			throw new IllegalArgumentException();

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
		if (startTime <= 0)
			throw new IllegalArgumentException();

		this.startTime = startTime;
		this.filterMask |= SearchFilterMask.FILTER_MASK_START_TIME;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setEndTime(int)
	 */
	public void setEndTime(final int endTime) throws IllegalArgumentException {
		if (endTime <= 0)
			throw new IllegalArgumentException();

		this.endTime = endTime;
		this.filterMask |= SearchFilterMask.FILTER_MASK_END_TIME;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setMinParentalRating(int)
	 */
	public void setMinParentalRating(final int minParentalRating)
			throws IllegalArgumentException {
		if (minParentalRating < 0)
			throw new IllegalArgumentException();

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
		if (maxParentalRating < 0)
			throw new IllegalArgumentException();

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
		if (maxStarRating < 0)
			throw new IllegalArgumentException();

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
		if (minStarRating < 0)
			throw new IllegalArgumentException();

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
		if (evtCategory == null)
			throw new IllegalArgumentException();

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
		if (currencyCode == null)
			throw new NullPointerException();
		if ((currencyCode.length() != 3))
			throw new IllegalArgumentException();

		this.currencyCode = currencyCode;
		this.filterMask |= SearchFilterMask.FILTER_MASK_CURRENCY_CODE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setCatalogueId(int)
	 */
	public void setCatalogueId(final int catalogueId) throws IllegalArgumentException {
		if (catalogueId < 0)
			throw new IllegalArgumentException();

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
		if (classificationId < 0)
			throw new IllegalArgumentException();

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
		if (classificationId < 0)
			throw new IllegalArgumentException();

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
		if (classificationId < 0)
			throw new IllegalArgumentException();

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
	 * @see com.nds.epg.globalsearch.SearchFilter#setAudioLanguage(java.lang
	 *      .String)
	 */
	public void setAudioLanguage(final String audioLang)
			throws IllegalArgumentException {
		if (audioLang == null) {
			throw new IllegalArgumentException();
		}
		if ((audioLang.length() != 3))
			throw new IllegalArgumentException();
		this.audioLang = audioLang;
		this.filterMask |= SearchFilterMask.FILTER_MASK_AUDIO_LANG;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSubtitleLanguage(java.
	 *      lang.String)
	 */
	public void setSubtitleLanguage(final String subLang)
			throws IllegalArgumentException {
		if (subLang == null) {
			throw new IllegalArgumentException();
		}
		if ((subLang.length() != 3))
			throw new IllegalArgumentException();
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

		case (AUDIO_LANG | SUBTITLE_LANG):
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
	 * Note: Currently there is no support for Autocomplete search while searching
	 * in media server. Hence this API will throw exception.
	 * This is for future use only.
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setExtendedSearchParam()
	 */
	public void setExtendedSearchParam(final ExtendedSearchParam extndSearchParam)
		throws IllegalArgumentException, NullPointerException {

		throw new UnsupportedOperationException();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setExtendedFilterParam(com.nds.epg.globalsearch.ExtendedFilterParam[])
	 */
	public void setExtendedFilterParam(final ExtendedFilterParam[] exFilterParam)
			throws IllegalArgumentException {
		throw new UnsupportedOperationException();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setSearchType(int)
	 */
	public void setSearchType(final int searchType) throws IllegalArgumentException {
		if (searchType == SearchFilter.SEARCH_TYPE_NORMAL
				|| searchType == SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL
				|| searchType == SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_LABELED_SUGGESTION) {
			this.searchType = searchType;
		} else {
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setResultElementType(int)
	 */
	public void setResultElementType(final int resultElementType) {
		if (resultElementType < SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
				|| resultElementType > (SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL | SearchFilter.RESULT_ELEMENT_TYPE_GROUP)) {
			throw new IllegalArgumentException();
		}

		this.resultElementType = resultElementType;
		this.filterMask |= SearchFilterMask.FILTER_MASK_RESULT_ELEMENT_TYPE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.AutoCompleteSearchFilter#enableNextCharSupport
	 * (boolean)
	 */
	public void enableNextCharSupport(final boolean enable) {
		this.enableNextChar = enable;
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
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setPurchasableProperty(int)
	 */
	public void setPurchasableProperty(final int purchasableProperty) {
		if (purchasableProperty < SearchFilter.DISABLE
				|| purchasableProperty > SearchFilter.IGNORE) {
			throw new IllegalArgumentException();
		}

		if (purchasableProperty != SearchFilter.IGNORE) {
			this.filterMask |= SearchFilterMask.FILTER_MASK_PURCHASABLE_PROPERTY;
		}else {
			this.filterMask &= ~SearchFilterMask.FILTER_MASK_PURCHASABLE_PROPERTY;
		}
		this.purchasableProperty = purchasableProperty;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#setHasParentGroup(int)
	 */
	public void setHasParentGroup(final int hasParentGroup) {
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
		return this.sourceType;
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

		if ((langType < AUDIO_LANG) || (langType > AUDIO_OR_SUBTITLE_LANG)) {
			throw new IllegalArgumentException();
		}

		switch (langType) {
		case AUDIO_LANG:
			lang = this.audioLang;
			break;

		case SUBTITLE_LANG:
			lang = this.subLang;
			break;

		case (AUDIO_LANG | SUBTITLE_LANG):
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
	 * @see com.nds.epg.globalsearch.SearchFilter#getProfileId()
	 */
	public String getProfileId() {
		return this.profileId;
	}

	/*
	 * (non-Javadoc)
	 * Note: Currently there is no support for Autocomplete search while searching
	 * in media server. Hence this API will return null object.
	 * This is for future use only.
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#getExtendedSearchParam()
	 */
	public ExtendedSearchParam getExtendedSearchParam() {
		return null;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchFilter#getSearchType()
	 */
	public int getSearchType() throws IllegalArgumentException {
		return this.searchType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchFilter#getExtendedFilterParam(int)
	 */
	public ExtendedFilterParam getExtendedFilterParam(final int type) {
		return null;
	}


	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.AutoCompleteSearchFilter#isNextCharSupportEnabled
	 * ()
	 */
	public boolean isNextCharSupportEnabled() {
		return this.enableNextChar;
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
	 * @see com.nds.epg.globalsearch.SearchFilter#getLocators()
	 */
	public Locator[] getLocators() {
		return this.locators;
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

	public void setResultElementGridItemType(int gridItemType) {
		return;
	}

	public  int getResultElementGridItemType(){
		return 0;
	}

	public void setFacetFieldType(final int field){
		return;
	}

	public int getFacetFieldType(){
		return 0;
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
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchFilter#setDVRFilters()
	 */
	public void setDVRFilters(final DVRFilter[] dvrFilters) {

		if ((dvrFilters == null) || (dvrFilters.length == 0)) {
			throw new IllegalArgumentException();
		}
		this.dvrFilters = dvrFilters;
		this.filterMask |= SearchFilterMask.FILTER_MASK_DVR_FILTERS;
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
}
//[FEATURE_GLOBAL_SEARCH_END]//
