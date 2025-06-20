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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  SearchHistoryItem.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.GroupContent;

/**
 * <code>SearchHistoryItem</code> provides interface to application for getting
 * the criteria related to previous search like the fields in which the search
 * was executed, the string with which the search was initiated etc.
 *
 */
public interface SearchHistoryItem {

	/**
	 * Methods returns the criteria flags used for this search.
	 *
	 * @return the criteria i.e. {@link SearchCriteriaFlags}
	 */
	public long getCriteriaFlags();

	/**
	 * Methods returns the search fields used for this search.
	 *
	 * @return the searchField i.e. {@link SearchFields}
	 */
	public int getSearchField();

	/**
	 * Methods returns the search string used for this search.
	 *
	 * @return the searchString
	 */
	public String getSearchString();

	/**
	 * Method returns the category with which last search was executed.
	 *
	 * @return the category i.e. {@link EventCategory}
	 */
	public EventCategory getCategory();

	/**
	 * Method returns the maximum parental rating with which last search was
	 * executed.
	 *
	 * @return the maxParentalRating
	 */
	public int getMaxParentalRating();

	/**
	 * Method returns the maximum star rating with which last search was
	 * executed.
	 *
	 * @return the maxStarRating
	 */
	public int getMaxStarRating();

	/**
	 * Method returns the minimum parental rating with which last search was
	 * executed.
	 *
	 * @return the minParentalRating
	 */
	public int getMinParentalRating();

	/**
	 * Method returns the minimum star rating with which last search was
	 * executed
	 *
	 * @return the minStarRating
	 */
	public int getMinStarRating();

	/**
	 * Methods returns the sources on which the search was performed.
	 *
	 * @return the source i.e. {@link SourceType}
	 */
	public int getSources();

	/**
	 * Method returns the Catalogue id on which the search was initiated.
	 *
	 * @return the catalogueId
	 */
	public int getCatalogueId();

	/**
	 * Method returns the classification id further on which the search was
	 * initiated.
	 *
	 * @return the classificationId
	 */
	public int getClassificationId();

	/**
	 * Method returns the content type which was associated with the search.
	 *
	 * @return the contentType i.e. {@link ContentType}
	 */
	public int getContentType();

	/**
	 * Method returns the end time.
	 *
	 * @return the endTime
	 */
	public int getEndTime();

	/**
	 * Method returns the poster media classification Id.
	 *
	 * @return the posterMediaClassificationId
	 */
	public int getPosterMediaClassificationId();

	/**
	 * Method returns the start time.
	 *
	 * @return the startTime
	 */
	public int getStartTime();

	/**
	 * Method returns the thumbnail media classification id used for filtering.
	 *
	 * @return the thumbnailMediaClassificationId
	 */
	public int getThumbnailMediaClassificationId();

	/**
	 * Method to get the start year of release.
	 *
	 * @return startYearOfRelease
	 */
	public abstract int getStartYearOfRelease();

	/**
	 * Method to get the end year of release.
	 *
	 * @return endYearOfRelease
	 */
	public abstract int getEndYearOfRelease();

	/**
	 * Method to get the sort criteria i.e. sort order and sort type.
	 *
	 * @return sortCriteria
	 */
	public abstract SortCriteria getSortCriteria();

	/**
	 * Method to get whether collapsing of results was enabled or not.
	 *
	 * @return isCollapseEnabled
	 */
	public abstract boolean isCollapsingEnabled();

	/**
	 * @deprecated replaced by {@link #getLanguage(int)}
	 *             <p>
	 *             Method to get the audio language if search was executed with
	 *             <code>audioLang</code> as the filtering criteria.
	 *            </p>
	 *
	 * @return the audioLang
	 */
	public abstract String getAudioLanguage();

	/**
	 * @deprecated replaced by {@link #getLanguage(int)}
	 *             <p>
	 *             Method to get the subtitle language if search was executed
	 *             with <code>subLang</code> as the filtering criteria.
	 *            </p>
	 *
	 * @return the subLang
	 */
	public abstract String getSubtitleLangauge();

	/**
	 * Method to get the country of production if search was executed with
	 * <code>countryOfProduction</code> as the filtering criteria.
	 *
	 * @return the countryOfProduction
	 */
	public abstract String getCountryOfProduction();

	/**
	 * Method to get the broadcaster name if search was executed with
	 * <code>broadcasterName</code> as the filtering criteria.
	 *
	 * @return the broadcasterName
	 */
	public abstract String getBroadcaster();

	/**
	 * Method to get the service locator, if filtering was performed on a
	 * particular service.
	 *
	 * @return loc Locator to the service on which filtering was performed.
	 *         {@link Locator}
	 */
	public abstract Locator getLocator();

	/**
	 * Method to get whether entitlement based filtering was enabled or not.
	 *
	 * @return the isSubscriptionEntitlementEnabled
	 */
	public abstract boolean isSubscriptionEntitlementEnabled();

	/**
	 * Method to get whether previous search was done to get the content list
	 * corresponding to an offer or not.
	 *
	 * @return the offerId
	 */
	public abstract long getOfferId();

	/**
	 * Method to get Mask of DLNA Item Types, if search was performed on certain
	 * DLNA items.
	 * <b>NOTE:</b> This API should be used only when source type is
	 *  {@link SourceType#DLNA}.
	 *
	 * @return int Mask of DLNA Item Types which were searched.
	 *         {@link DLNASearchItemType}
	 */
	public abstract int getItemTypeMask();

	/**
	 * Method to get the audio or subtitle language based on the
	 * <code>langType</code>, if search was executed with <code>audioLang</code>
	 * or <code>subLang</code> or <code>audioOrSubtitleLang</code> as the
	 * filtering criteria.
	 * 
	 * <p>
	 * If not set previously by application, null will be returned.
	 * </p>
	 * 
	 * @param langType
	 *            Integer to indicate whether the langType is
	 *            {@link SearchFilter#AUDIO_LANG} or
	 *            {@link SearchFilter#SUBTITLE_LANG} or
	 *            {@link SearchFilter#AUDIO_OR_SUBTITLE_LANG}
	 * 
	 * @return the {@link ISO639Lang} Language.
	 */
	public abstract String getLanguage(int langType);

	/**
	 * Method to get the configured result element type previously set by
	 * application as a filtering criteria.
	 * 
	 * <p>
	 * <strong>NOTE: </strong> If not set previously by application, then by
	 * default {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL} |
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP} will be returned to
	 * application.
	 * </p>
	 * 
	 * @return resultElementType either
	 *         {@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP}/
	 *         {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL} or both.
	 */
	public abstract int getResultElementType();

	/**
	 * Method to get the group type configured previously as filtering criteria.
	 * 
	 * @return groupType group types defined in {@link GroupContent}
	 */
	public abstract int getGroupType();
}
//[FEATURE_GLOBAL_SEARCH_END]//
