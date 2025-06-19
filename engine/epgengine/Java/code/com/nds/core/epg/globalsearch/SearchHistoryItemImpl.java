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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchHistoryItemImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentType;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchHistoryItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.globalsearch.DLNASearchItemType;

/**
 * <code>SearchHistoryItemImpl</code> provides interface to Application for
 * getting the Search History Result Item.
 *
 */
public class SearchHistoryItemImpl implements SearchHistoryItem {

	/*
	 * Holds the sort criteria object.
	 */
	private SortCriteria sortCriteria;
	/*
	 * Holds the locator object.
	 */
	private Locator loc;

	/*
	 * Holds the search string with which the search was performed.
	 */
	private String searchString;

	/*
	 * Holds the broadcaster name string
	 */
	private String broadcasterName;

	/*
	 * Holds the country of production string
	 */
	private String countryOfProduction;

	/*
	 * Holds the audio language string.
	 */
	private String audioLanguage;

	/*
	 * Holds the subtitle language string
	 */
	private String subtitleLanguage;

	/*
	 * Holds the audio/subtitle language string
	 */
	private String audioOrSubtitleLanguage;

	/*
	 * Holds the criteria with which the search was performed.
	 */
	private long criteriaFlags;

	/*
	 * Holds the offer id string
	 */
	private long offerId;

	/*
	 * Holds the sources on which the search was performed.
	 */
	private int source;

	/*
	 * Holds the search fields in which the string was searched i.e. either
	 * Title/Keywords/Credits/Synopsis or combination of these.
	 */
	private int searchField;

	/*
	 * Main Category
	 */
	private int mainCategory;

	/*
	 * Sub category
	 */
	private int subCategory;

	/*
	 * Minimum Parental Rating
	 */
	private int minParentalRating;

	/*
	 * Max Parental Rating;
	 */
	private int maxParentalRating;

	/*
	 * Min Star Rating
	 */
	private int minStarRating;

	/*
	 * Max Star Rating
	 */
	private int maxStarRating;

	/*
	 * Content type
	 */
	private int contentType;

	/*
	 * Start time. broadcast specific paramteres.
	 */
	private int startTime;

	/*
	 * End time. broadcast specific paramteres.
	 */
	private int endTime;

	/*
	 * Catalog Id. on Demand Content specific parameters
	 */
	private int catalogueId;

	/*
	 * Classification Id. on Demand Content specific parameters
	 */
	private int classificationId;

	/*
	 * Poster media classification Id. on Demand Content specific parameters
	 */
	private int posterMediaClassificationId;

	/*
	 * Thumbnail Media classification Id. on Demand Content specific parameters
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
	 * Item type mask.
	 */
	private int itemTypeMask;

	/*
	 * Result Element Type
	 */
	private int resultElementType;

	/*
	 * Group Type
	 */
	private int groupType;

	/*
	 * Holds Collapsing Enabled value.
	 */
	private boolean isCollapseEnabled;

	/*
	 * Holds the Subscription Entitlement Enabled value.
	 */
	private boolean subscriptionEntitlementEnabled;

	/*
	 * Protected constructor to ensure this object cannot be instantiated by
	 * application.
	 */
	public SearchHistoryItemImpl() {
		this.sortCriteria = new SortCriteria();
		this.catalogueId = 0;
		this.classificationId = 0;
		this.contentType = ContentType.ALL;
		this.criteriaFlags = 0;
		this.endTime = 0;
		this.mainCategory = 0;
		this.maxParentalRating = 0;
		this.maxStarRating = 0;
		this.minParentalRating = 0;
		this.minStarRating = 0;
		this.posterMediaClassificationId = 0;
		this.searchField = SearchFields.ALL_STRING_FIELDS;
		this.searchString = null;
		this.audioLanguage = null;
		this.subtitleLanguage = null;
		this.audioOrSubtitleLanguage = null;
		this.broadcasterName = null;
		this.countryOfProduction = null;
		this.source = SourceType.ALL;
		this.startTime = 0;
		this.subCategory = 0;
		this.thumbnailMediaClassificationId = 0;
		this.endYearOfRelease = 0;
		this.startYearOfRelease = 0;
		this.offerId = 0;
		this.isCollapseEnabled = true;
		this.subscriptionEntitlementEnabled = true;
		this.itemTypeMask = DLNASearchItemType.DLNA_ITEM_TYPE_INVALID;

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getCriteriaFlags()
	 */
	public long getCriteriaFlags() {
		return criteriaFlags;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getSearchField()
	 */
	public int getSearchField() {
		return searchField;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getSearchString()
	 */
	public String getSearchString() {
		return searchString;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getCategory()
	 */
	public EventCategory getCategory() {
		return new DVBEventCategoryImpl(this.mainCategory, this.subCategory);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMaxParentalRating()
	 */
	public int getMaxParentalRating() {
		return maxParentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMaxStarRating()
	 */
	public int getMaxStarRating() {
		return maxStarRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMinParentalRating()
	 */
	public int getMinParentalRating() {
		return minParentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMinStarRating()
	 */
	public int getMinStarRating() {
		return minStarRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getSources()
	 */
	public int getSources() {
		return source;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getCatalogueId()
	 */
	public int getCatalogueId() {
		return catalogueId;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getClassificationId()
	 */
	public int getClassificationId() {
		return classificationId;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getContentType()
	 */
	public int getContentType() {
		return contentType;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getEndTime()
	 */
	public int getEndTime() {
		return endTime;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getPosterMediaClassificationId()
	 */
	public int getPosterMediaClassificationId() {
		return posterMediaClassificationId;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getStartTime()
	 */
	public int getStartTime() {
		return startTime;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getThumbnailMediaClassificationId()
	 */
	public int getThumbnailMediaClassificationId() {
		return thumbnailMediaClassificationId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMinYearOfRelease()
	 */
	public int getStartYearOfRelease() {
		return this.startYearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getMaxYearOfRelease()
	 */
	public int getEndYearOfRelease() {
		return this.endYearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getSortCriteria()
	 */
	public SortCriteria getSortCriteria() {
		return this.sortCriteria;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see see com.nds.epg.globalsearch.SearchHistoryItem#isCollapsingEnabled()
	 */
	public boolean isCollapsingEnabled() {
		return this.isCollapseEnabled;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getAudioLanguage()
	 */
	public String getAudioLanguage() {
		return this.audioLanguage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getSubtitleLangauge()
	 */
	public String getSubtitleLangauge() {
		return this.subtitleLanguage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getCountryOfProduction()
	 */
	public String getCountryOfProduction() {
		return this.countryOfProduction;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getBroadcaster()
	 */
	public String getBroadcaster() {
		return this.broadcasterName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getOfferId()
	 */
	public long getOfferId() {
		return this.offerId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#isSubscriptionEntitlementEnabled()
	 */
	public boolean isSubscriptionEntitlementEnabled() {
		return this.subscriptionEntitlementEnabled;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getItemTypeMask()
	 */
	public int getItemTypeMask() {
		return this.itemTypeMask;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getLanguage(int)
	 */
	public String getLanguage(final int langType)
			throws IllegalArgumentException {
		String lang = null;

		switch (langType) {
		case SearchFilter.AUDIO_LANG:
			lang = this.audioLanguage;
			break;

		case SearchFilter.SUBTITLE_LANG:
			lang = this.subtitleLanguage;
			break;

		case SearchFilter.AUDIO_LANG | SearchFilter.SUBTITLE_LANG:
			if (this.audioLanguage.equals(this.subtitleLanguage)) {
				lang = this.audioLanguage;
			}
			break;

		case SearchFilter.AUDIO_OR_SUBTITLE_LANG:
			lang = this.audioOrSubtitleLanguage;
			break;
		default:
			throw new IllegalArgumentException();
		}
		return lang;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getResultElementType()
	 */
	public int getResultElementType() {
		return resultElementType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.SearchHistoryItem#getGroupType()
	 */
	public int getGroupType() {
		return groupType;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
