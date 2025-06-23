//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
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
 *  File Name           :  SearchFilter.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.core.util.InvalidLocatorException;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.xtvsi.IPEvent;

/**
 * <code>SearchFilter</code> provides an interface to the application to set a
 * filter criteria whether it is search or for auto complete result sets.<br>
 * <p>
 * <h5>Filter criteria can be:</h5>
 * <ol>
 * <li>Setting the Max number of results required from the search engines.</li>
 * <li>Sources from which results can be fetched.</li>
 * <li>Time out, if required explicitly by Application.</li>
 * <li>Advanced Search Criteria.</li>
 * <li>Search field.</li>
 * </ol>
 * </p>
 *
 * <p>
 * <b>NOTE:</b> Using <code>SearchFilter</code> application can request for the
 * following: <br>
 * <ol>
 * <li>List of Search Results based on string and other criteria provided. <br>
 * </li>
 * <li>Filter the results based on the Source Type. <br>
 * </li>
 * <li>Filter results based on the search fields. <br>
 * </li>
 * <li>Set the timelimit for the SearchResults to be provided to Application. <br>
 * </li>
 * <li>Set the maximum number of results to be searched. <br>
 * </li>
 * </ol>
 * </p>
 *
 * @see GlobalSearchFilter
 * @see AutoCompleteSearchFilter
 */
public interface SearchFilter {

	/**
	 * Constant to get/set the audio language as filter.
	 */
	public static final int AUDIO_LANG = 0x01;

	/**
	 * Constant to get/set the subtitle language as filter.
	 */
	public static final int SUBTITLE_LANG = 0x02;

	/**
	 * Constant to get/set either of audio or Subtitle language as filter.
	 */
	public static final int AUDIO_OR_SUBTITLE_LANG = 0x04;

	/**
	 * Constant for indicating the search type is Normal.
	 */
	public static final int SEARCH_TYPE_NORMAL = 0x01;

	/**
	 * Constant for indicating the search type is Incremental.
	 */
	public static final int AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL =  0x02;

	/**
	 * Constant for indicating the search type is Recommendation.
	 */
	public static final int SEARCH_TYPE_RECOMMENDATION = 0x02;

	/**
	 * Constant for indicating the search type is Labeled Multi Word Suggestion.<br>
	 * This is to retrieve suggestions along with respective labels. The labels
	 * here represent the fields {@link SearchFields}.<br>
	 * In this search the results are given along with type of the field where
	 * the suggestion match is occured. this value can be get using
	 * {@link AutoCompleteSearchResultItem#getSearchField()}
	 */
	public static final int AUTO_COMPLETE_SEARCH_TYPE_LABELED_SUGGESTION = 0x04;

	/**
	 * Constant for indicating the result element type as Individual.
	 *
	 * <p>
	 * Application can use this constant if they intend to get only individual
	 * results as part of response.
	 * </p>
	 */
	public static final int RESULT_ELEMENT_TYPE_INDIVIDUAL = 0x1;

	/**
	 * Constant for indicating the result element type as Group.
	 *
	 * <p>
	 * Application can use this constant if they intend to get the GroupContent
	 * as part of response.
	 * </p>
	 */
	public static final int RESULT_ELEMENT_TYPE_GROUP = 0x2;

	/**
	 * Constant for indicating the result element type is Grid item based. By
	 * indicating this results are aligned per Grid item type.
	 * <p>
	 * <strong>Please Note:</strong> <br>
	 * For Grid query, filters Start time {@link #setStartTime(int)} & End time
	 * {@link #setEndTime(int)} are mandatory </br>
	 * </p>
	 * <p>
	 * Application can use this constant for Guide grid listing by specifying
	 * the grid item identifier type as
	 * {@link #RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE}
	 * </p>
	 * <p>
	 * The result of Guide grid listing are {@link SearchResultGridItem} list
	 * which contains the grid item identifier as {@link DVBService} object and
	 * the content list contains list of {@link DVBEvent} for Broadcast source
	 * or {@link IPEvent} for VoD Source.
	 * </p>
	 *
	 * <p>
	 * <strong>Please Note:</strong> <br>
	 * On Search complete the step of setting the {@link RetrievalConfig} is not
	 * required as the guide query is time window based. so the complete search
	 * results can be retrieved immediately. </br>
	 * </p>
	 */
	public static final int RESULT_ELEMENT_TYPE_GRID_ITEM = 0x04;

	/**
	 * Constant for indicating the result element Grid item type is Service
	 * based.
	 * <p>
	 * Application can use this constant to specify the grid item identifier
	 * when result type is {@link #RESULT_ELEMENT_TYPE_GRID_ITEM}
	 * </p>
	 */
	public static final int RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE = 0x01;

	/**
	 * Constant to disable a filter.
	 *
	 * <p>
	 * The application can use this constant if a specific filter need to be
	 * disabled.
	 * </p>
	 */
	public static final int DISABLE = 0;

	/**
	 * Constant to enable the a filter.
	 *
	 * <p>
	 * The application can use this constant if a specific filter need to be
	 * enabled.
	 * </p>
	 */
	public static final int ENABLE = 1;

	/**
	 * Constant to ignore a filter.
	 *
	 * <p>
	 * The application can use this constant if a specific filter need to be
	 * ignored. <b>NOTE:</b> if application does not set any constant, by
	 * default that filter will be ignored.
	 * </p>
	 */
	public static final int IGNORE = 2;

	/**
	 * Method to set the sources in which the search has to be executed.
	 *
	 * <p>
	 * <b>NOTE: </b>This field indicates the search will be initiated in the
	 * sources specified. If application fails to provide any source then search
	 * will be executed in {@link SourceType#ALL} by default.
	 * </p>
	 *
	 * @param source
	 *            Sources to search the content from. <br> {@link SourceType#ALL},<br>
	 *            {@link SourceType#BROADCAST},<br> {@link SourceType#RECORDED},<br>
	 *            {@link SourceType#PDL},<br> {@link SourceType#VOD},<br>
	 *            {@link SourceType#CATCHUP_TV},<br> {@link SourceType#RESTART_TV}<br>
	 *
	 * @throws IllegalArgumentException
	 *             If the input source type is other than defined in
	 *             {@link SourceType}.
	 */
	public void setSource(int source) throws IllegalArgumentException;

	/**
	 * Method to set the maximum number of search results required by the
	 * application.
	 *
	 * <p>
	 * <b>NOTE: </b>If application does not set the maximum number of results to
	 * be fetched, in that case a default value of
	 * {@link AutoCompleteSearchFilter#DEFAULT_MAX_AUTO_COMPLETE_SEARCH_RESULTS}
	 * or {@link GlobalSearchFilter#DEFAULT_MAX_GLOBAL_SEARCH_RESULTS} will be
	 * fetched.
	 * </p>
	 *
	 * <p>
	 * <b>NOTE: </b>In case of GRID request this filter is applicable for the
	 * contents of each service.
	 * </p>
	 *
	 * @param maxResults
	 *            Maximum number of search results needed
	 *
	 * @throws IllegalArgumentException
	 *             If the input size is less than or equal to 0.
	 */
	public void setMaxResults(int maxResults) throws IllegalArgumentException;

	/**
	 * Method to set the criteria flags to search the events. If not set, search
	 * will apply to all.
	 *
	 * @param criteriaFlags
	 *            Criteria of the events to search {@link SearchCriteriaFlags}
	 *
	 * @throws IllegalArgumentException
	 *             If flags passed are other than specified in
	 *             {@link SearchCriteriaFlags}
	 */
	public void setCriteriaFlags(long criteriaFlags)
			throws IllegalArgumentException;

	/**
	 * Method to set the timeout.
	 * <p>
	 * <b>NOTE:</b> This timeout means that the user expected the search results
	 * to be available to him within this duration. <br>
	 * A value of 0 indicates that there is no time limit on retrieving the
	 * search results
	 * </p>
	 *
	 * @param timeLimit
	 *            time limit value.
	 *
	 * @throws IllegalArgumentException
	 *             If timeout is less than 0.
	 */
	public void setTimeLimit(int timeLimit) throws IllegalArgumentException;

	/**
	 * Method to set the fields in which the string should be search for.
	 * <p>
	 * <b>NOTE:</b> Search Engines will search the database for the string
	 * matches in the following fields: <br>
	 * <ol>
	 * <li>Title.</li>
	 * <li>Keywords</li>
	 * <li>Credits.</li>
	 * <li>Synopsis.</li>
	 * </ol>
	 * Application can identify which all fields need to be searched for and
	 * then set the same by passing those fields to this method.<br>
	 * </p>
	 *
	 * @param searchField
	 *            Fields in which the search should be performed. Could be
	 *            {@link SearchFields#ALL_STRING_FIELDS},
	 *            {@link SearchFields#TITLE}, {@link SearchFields#KEYWORD},
	 *            {@link SearchFields#SYNOPSIS},
	 *            {@link SearchFields#CHARACTER_CREDIT},
	 *            {@link SearchFields#ORGANISATION_CREDIT}
	 * @throws IllegalArgumentException
	 *             If an unknown field is provided by Application. Other than
	 *             {@link SearchFields#ALL_STRING_FIELDS},
	 *             {@link SearchFields#TITLE}, {@link SearchFields#KEYWORD},
	 *             {@link SearchFields#SYNOPSIS},
	 *             {@link SearchFields#CHARACTER_CREDIT},
	 *             {@link SearchFields#ORGANISATION_CREDIT}
	 */
	public void setSearchField(int searchField) throws IllegalArgumentException;

	/**
	 * This method set the search language.
	 *
	 * <p>
	 * At a time only one language can be set in the filter. <br>
	 * <b>NOTE:</b> This is a <b>mandatory</b> field that shall be provided by
	 * application. If not provided, then default search language picked would
	 * be English i.e. {@link ISO639Lang#English}. This field indicates that the
	 * result shall be encoded in this language. </br>
	 * </p>
	 *
	 * @param languageCode
	 *            To identify the search language {@link ISO639Lang}.
	 *
	 * @throws IllegalArgumentException
	 *             If the passed string is null.
	 */
	public void setSearchLanguage(String languageCode)
			throws IllegalArgumentException;

	/**
	 * Method to set the region id to which the STB belongs to.
	 *
	 * <p>
	 * <strong>NOTE:</strong> This is <b>mandatory</b> filter to be set by
	 * application. <br>
	 * Region Id can be string containing the bouquet Id of the STB or country
	 * to which STB belongs or region in which STB is or any combination of
	 * these, separated by "~". </br>
	 * </p>
	 *
	 * @param regiodId
	 *            Region id.
	 * @throws IllegalArgumentException
	 *             If passed parameter is null.
	 */
	public void setRegionId(String regionId) throws IllegalArgumentException;

	/**
	 * Method to enable the entitlement based filtering i.e if application is
	 * interested in the contents which user is entitled to view, then this
	 * method should be called.
	 *
	 * <p>
	 * When it is enabled, content associated with the linear TV (broadcast)
	 * source will be entitlement checked so that only content to which the user
	 * is entitled to view will be included in the response.
	 * </p>
	 *
	 * @param isEnable
	 *            boolean to indicate whether to enable the entitlement based
	 *            filtering or not.
	 */
	public void subscriptionEntitlement(boolean isEnable);

	/**
	 * Sets the event category that need to be filtered while retrieving the
	 * content.
	 *
	 * @param evtCategory
	 *            category that needs to be filtered i.e.
	 *            {@link DVBEventCategory}
	 * @throws IllegalArgumentException
	 *             If object passed is null.
	 */
	public void setCategory(EventCategory evtCategory)
			throws IllegalArgumentException;

	/**
	 * Sets the minimum parental rating of the events to be filtered.
	 *
	 * @param minParentalRating
	 *            Minimum parental rating that needs to be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setMinParentalRating(int minParentalRating)
			throws IllegalArgumentException;

	/**
	 * Sets the maximum parental rating of the events to be filtered.
	 *
	 * <p>
	 * <strong>NOTE:</strong> At present application should not call this as
	 * even after setting, this field will be ignored as the search engines do
	 * not support these.
	 * </p>
	 *
	 * @param maxParentalRating
	 *            Maximum parental rating that needs to be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0.
	 */
	public void setMaxParentalRating(int maxParentalRating)
			throws IllegalArgumentException;

	/**
	 * Sets the maximum Star Rating of the events to be filtered.
	 *
	 * <p>
	 * <strong>NOTE:</strong> At present application should not call this as
	 * even after setting, this field will be ignored as the search engines do
	 * not support these.
	 * </p>
	 *
	 * @param maxStarRating
	 *            Maximum Star Rating.
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0.
	 */
	public void setMaxStarRating(int maxStarRating)
			throws IllegalArgumentException;

	/**
	 * Sets the minimum star rating filtering criteria.
	 *
	 * @param minStarRating
	 *            Minimum star rating
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setMinStarRating(int minStarRating)
			throws IllegalArgumentException;

	/**
	 * Method sets the event search start time in the UTC time format(number of
	 * seconds since from 01-JAN-1970))set in the filter in the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for Broadcast events filtering
	 * only. For Instance: If the source to be searched is <code>RECORDED</code>
	 * and application has set this property, then while filtering, this
	 * criteria will be ignored.
	 * </p>
	 *
	 * @param startTime
	 *            event search start time in UTC format.
	 *
	 * @throws IllegalArgumentException
	 *             If time passed is 0 or less than 0.
	 */
	public void setStartTime(int startTime) throws IllegalArgumentException;

	/**
	 * Method sets the event search end time in the UTC time format(number of
	 * seconds since from 01-JAN-1970))set in the filter in the filter
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for Broadcast events only. For
	 * Instance: If the source to be searched is <code>RECORDED</code> and
	 * application has set this property, then while filtering, this criteria
	 * will be ignored.
	 * </p>
	 *
	 * @param endTime
	 *            event search end time
	 *
	 * @throws IllegalArgumentException
	 *             If time passed is 0 or less than 0.
	 */
	public void setEndTime(int endTime) throws IllegalArgumentException;

	/**
	 * Sets the currency code that need to be filtered while retrieving the
	 * list. Currency code is a 3 byte ISO4217 code.
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for On Demand contents only.
	 * For Instance: If the source to be searched is <code>RECORDED</code> and
	 * application has set this property, then while filtering, this criteria
	 * will be ignored.
	 * </p>
	 *
	 * @param currencyCode
	 *            Currency Code for which assets shall be filtered.
	 *
	 * @throws NullPointerException
	 *             if input parameter is null.
	 * @throws illegalargumentexception
	 *             if the currencycode string length is not equal to 3.
	 */
	public void setCurrencyCode(String currencyCode)
			throws IllegalArgumentException;

	/**
	 * Sets the catalogue Id required for filtering.
	 *
	 * <p>
	 * Setting this property enables Application to filter on a particular
	 * catalogue, if there are more than one catalogue accessible to user.<br>
	 * <b>NOTE:</b> This is a <b>mandatory</b> field to be provided by
	 * application.
	 * </p>
	 *
	 * @param catalogueId
	 *            Catalogue Id for which assets shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setCatalogueId(int catalogueId) throws IllegalArgumentException;

	/**
	 * Sets the classification Id required for filtering
	 *
	 * <p>
	 * Setting this property enables Application to filter on a particular
	 * classification, if there are more than one classification available to
	 * user.<br>
	 * <b>NOTE:</b> If this field is not set, then filtering will be performed
	 * on all available <B><i>Classifications</i></B>.
	 * </p>
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for On Demand contents only. For
	 * Instance: If the source to be searched is <code>RECORDED</code> and
	 * application has set this property, then while filtering, this criteria
	 * will be ignored.
	 * </p>
	 *
	 * @param classificationId
	 *            Classification id for which assets shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setClassificationId(int classificationId)
			throws IllegalArgumentException;

	/**
	 * Method to set the media classification ID to which poster of the asset
	 * must belong.
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for On Demand contents only. For
	 * Instance: If the source to be searched is <code>RECORDED</code> and
	 * application has set this property, then while filtering, this criteria
	 * will be ignored.
	 * </p>
	 *
	 * @param classificationId
	 *            Poster Media Classification id for which assets shall be
	 *            filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setPosterMediaClassificationId(int classificationId)
			throws IllegalArgumentException;

	/**
	 * Method to set the media classification ID to which thumbnail of the asset
	 * must belong.
	 *
	 * <p>
	 * <B>NOTE:</B> This property should be set for On Demand contents only. For
	 * Instance: If the source to be searched is <code>RECORDED</code> and
	 * application has set this property, then while filtering, this criteria
	 * will be ignored.
	 * </p>
	 *
	 * @param classificationId
	 *            Thumbnail Classification id for which assets shall be
	 *            filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than 0
	 */
	public void setThumbNailMediaClassificationId(int classificationId)
			throws IllegalArgumentException;

	/**
	 * Method to set the starting year of release, while filtering for a
	 * content.
	 *
	 * <p>
	 * <B>NOTE:</B> This method is required when application need to filter the
	 * contents based on the year of release. using this method, application can
	 * specify the range start. <br>
	 * <strong>For Example:</strong>
	 *
	 * <pre>
	 * // If application requirement is for filtering the contents which released
	 * // between
	 * // 1990 and 2000 then
	 * gsFilter.setStartYearOfRelease(1990);
	 * gsFilter.setEndYearOfRelease(2000);
	 * </pre>
	 *
	 * </p>
	 *
	 * @param startYearOfRelease
	 *            Starting year of release for the content while trying to
	 *            filter based on release year.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is 0 or less than that.
	 */
	public void setStartYearOfRelease(int startYearOfRelease)
			throws IllegalArgumentException;

	/**
	 * Method to set the ending year of release, while filtering for a content.
	 *
	 * <p>
	 * <B>NOTE:</B> This method is required when application need to filter the
	 * contents based on the year of release. using this method, application can
	 * specify the range end. <br>
	 * <strong>For Example:</strong><br>
	 *
	 * <pre>
	 * // If application requirement is for filtering the contents which released
	 * // between
	 * // 1990 and 2000 then
	 * gsFilter.setStartYearOfRelease(1990);
	 * gsFilter.setEndYearOfRelease(2000);
	 * </pre>
	 *
	 * </p>
	 *
	 * @param endYearOfRelease
	 *            Ending year of release for the content while trying to filter
	 *            based on release year.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is 0 or less than that.
	 */
	public void setEndYearOfRelease(int endYearOfRelease)
			throws IllegalArgumentException;

	/**
	 * @deprecated replaced by {@link #setLanguage(int, String)}
	 *             <p>
	 *             Method to set the audio language on which the filtering
	 *             should be performed.
	 *             </p>
	 *
	 * @param audioLang
	 *            Audio language i.e. {@link ISO639Lang}
	 *
	 * @throws IllegalArgumentException
	 *             If passed string is null.
	 */
	public void setAudioLanguage(String audioLang)
			throws IllegalArgumentException;

	/**
	 * @deprecated replaced by {@link #setLanguage(int, String)}
	 *             <p>
	 *             Method to set the subtitle language on which filtering should
	 *             be performed.
	 *             </p>
	 *
	 * @param subLang
	 *            Subtitle Language i.e. {@link ISO639Lang}
	 * @throws IllegalArgumentException
	 *             If passed string is null.
	 */
	public void setSubtitleLanguage(String subLang)
			throws IllegalArgumentException;

	/**
	 * Method to set the country of production on which filtering should be
	 * performed.
	 *
	 * <p>
	 * <strong>Code Snippet:</strong>
	 *
	 * <pre>
	 * // If user is interested in results originated in &quot;France&quot;
	 * gcFilter.setCountryOfProduction(&quot;France&quot;);
	 * </pre>
	 *
	 * </p>
	 *
	 * @param productionCountry
	 *            Country of Production.
	 * @throws IllegalArgumentException
	 *             If passed string in null.
	 */
	public void setCountryOfProduction(String productionCountry)
			throws IllegalArgumentException;

	/**
	 * Method to set the broadcaster name on which the contents should be
	 * filtered.
	 *
	 * <p>
	 * <strong>Code Snippet:</strong>
	 *
	 * <pre>
	 * // If user is interested in results originated from broadcaser &quot;Star&quot;
	 * gcFilter.setBroadcasterName(&quot;Star&quot;);
	 * </pre>
	 *
	 * </p>
	 *
	 * @param broadcasterName
	 *            Broadcaster name.
	 * @throws IllegalArgumentException
	 *             If passed string is null.
	 */
	public void setBroadcasterName(String broadcasterName)
			throws IllegalArgumentException;

	/**
	 * Method to set the list of <code>Locator</code> for which the content
	 * detail need to be retrieved, if the locator type is a Event locator. If
	 * the locator type of <code>Locator</code> is a Service locator i.e.
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_SERVICE} or
	 * {@link Locator#LOCATOR_TYPE_DVB_SERVICE}, then filtering needs to be
	 * performed on a particular service.
	 *
	 * <p>
	 * <b>NOTE:</b> Either ServiceLocator or EventLocator can be set as filter
	 * but not both in the same filter. If application tries to set
	 * ServiceLocator and then EventLocator, previous value will be over-ridden
	 * with the latest value.
	 * </p>
	 *
	 * <p>
	 * <b>NOTE:</b> At present only one service locator is supported for Content
	 * List Query and multiple service locator for Grid Query.
	 * </p>
	 *
	 * @param Locator
	 *            Array containing the Locator, on which filtering needs to be
	 *            performed. {@link Locator}
	 *
	 * @throws InvalidLocatorException
	 *             If input parameter locator array, has both service and event
	 *             locator.
	 */
	public void setLocators(Locator[] locator)
			throws IllegalArgumentException,InvalidLocatorException;

	/**
	 * Method to set the profile id for which the contents can be filtered for.
	 *
	 * @param profileId
	 *            Profile Id for which content shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is NULL
	 */
	public void setProfileId(String profileId) throws NullPointerException;

	/**
	 * @deprecated replaced by {@link SearchFilter#setExtendedFilterParam(ExtendedFilterParam[])}
	 * Method to set source specific search filters like, search path, item
	 * types etc.
	 *
	 * @param exSearchParam
	 *            This will hold the information related to the source. The
	 *            server location is a mandstory field.
	 *            {@link ExtendedSearchParam}
	 * @throws NullPointerException
	 *             If input parameter is null. IllegalArgumentException If
	 *             invalid parameter passed.
	 */
	public abstract void setExtendedSearchParam(
			ExtendedSearchParam exSearchParam) throws IllegalArgumentException,
			NullPointerException;

	/**
	 * Method to set extended filter parameters - example {@link RecommendationFilterParam},
	 * {@link DLNAFilterParam}, {@link PurchaseHistoryFilterParam}. <br>
	 *
	 * Multiple filters params can be added, and hence argument is array.
	 *
	 * @param exFilterParam
	 * 				array of extended filter params.
	 *
	 * @throws IllegalArgumentException
	 * 				If input parameter is null or filterParam type is unknown.
	 */
	public void setExtendedFilterParam(ExtendedFilterParam[] exFilterParam)
			throws IllegalArgumentException;

	/**
	 * Method to set the language for either audio language only based filtering
	 * or subtitle language only based filtering or either of audio and subtitle
	 * language.
	 *
	 * <b>NOTE:</b> <br>
	 * On setting the language with <code>langType</code> as (
	 * {@link #AUDIO_LANG} | {@link #SUBTITLE_LANG}), then the filtering will
	 * take place for all those assets whose audio and subtitle languages are
	 * matching with given <code>lang</code>. </br>
	 *
	 * @param langType
	 *            Type of language i.e. {@link #AUDIO_LANG}
	 *
	 * @param lang
	 *            language code i.e. {@link ISO639Lang}.
	 *
	 * @throws IllegalArgumentException
	 *             If <code>langType</code> is other than the
	 *             {@link #AUDIO_LANG} or {@link #SUBTITLE_LANG} or
	 *             {@link #AUDIO_OR_SUBTITLE_LANG} or ({@link #AUDIO_LANG} |
	 *             {@link #SUBTITLE_LANG}).<br>
	 *             If <code>lang</code> is null or size is other than 3.
	 */
	public abstract void setLanguage(int langType, String lang)
			throws IllegalArgumentException;

	/**
	 * Method to set the search type
	 *
	 * <p>
	 * <b>NOTE:</b> By default the search type will be configured as
	 * {@link #SEARCH_TYPE_NORMAL} i.e. normal search for contents based on the
	 * user provided criteria. Application can use the same framework for
	 * getting the recommendation result set by setting search type as
	 * {@link #SEARCH_TYPE_RECOMMENDATION}. Currently this is supported only for
	 * Global Search functionality and not for auto complete search. Application
	 * can use the same framework for getting the incremental suggestions by
	 * setting search type as {@link #AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL} and
	 * this is supported only for auto complete search.
	 * </p>
	 *
	 * @param searchType
	 *            - which search to be performed i.e.
	 *            {@link #SEARCH_TYPE_NORMAL} or
	 *            {@link #SEARCH_TYPE_RECOMMENDATION} or
	 *            {@link #AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL}
	 * @throws java.lang.IllegalArgumentException
	 *             - If input is other than the values specified above.
	 *
	 */
	public abstract void setSearchType(int searchType)
			throws java.lang.IllegalArgumentException;

	/**
	 * Method to indicate whether group or individual results are desired in the
	 * response.
	 *
	 * <p>
	 * <strong>NOTE: </strong> If this filter is not provided by application,
	 * then by default {@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP} |
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL} will be returned to
	 * application.
	 * </p>
	 *
	 * <p>
	 * <strong>NOTE: </strong> The
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM} should be used for
	 * Global search only.
	 * </p>
	 *
	 * @param resultElementType
	 *            integer to indicate whether {@link #RESULT_ELEMENT_TYPE_GROUP}
	 *            / {@link #RESULT_ELEMENT_TYPE_INDIVIDUAL} /
	 *            {@link #RESULT_ELEMENT_TYPE_GRID_ITEM} are required.
	 *            <p>
	 *            Also Application can use the combination of
	 *            {@link #RESULT_ELEMENT_TYPE_GROUP} &
	 *            {@link #RESULT_ELEMENT_TYPE_INDIVIDUAL}
	 *            </p>
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 *
	 */
	public abstract void setResultElementType(int resultElementType);

	/**
	 * Method to indicate the Grid item identifier type.
	 *
	 * <p>
	 * <strong>NOTE: </strong> the results elements are order by the given
	 * Result element grid item type.
	 * </p>
	 *
	 * @param gridItemType
	 *            to indicate grid item type. Supported values are
	 *            {@link #RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE}
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 *
	 */
	public abstract void setResultElementGridItemType(int gridItemType);

	/**
	 * Method to set the search sources along with related attributes like
	 * origin for the selected source.
	 *
	 * <p>
	 * <b>NOTE:</b> By default the source attributes will not be configured and
	 * hence search will be performed on all available origins for the provided
	 * sources by application using {@link #setSource(int)}.
	 * <p>
	 *
	 * @param originFilters
	 *            - Array of {@link ContentOriginFilter}
	 * @throws IllegalArgumentException
	 *             - If input is invalid.
	 */
	public abstract void setContentOriginFilters(
			ContentOriginFilter[] originFilters);

	/**
	 * Method to enable or disable <b>purchasableProperty</b> property based
	 * filtering i.e. if application is interested in listing only the
	 * purchasable assets which are not expired, then this method should be
	 * called with <b>purchasableProperty</b> as {@link SearchFilter#ENABLE}.
	 *
	 * <p>
	 * <B>NOTE:</B> If application sets the <b>purchasableProperty</b> flag
	 * value as {@link SearchFilter#IGNORE}, then this filter will be ignored and no action
	 * will be performed on this filter. <br>
	 * </p>
	 *
	 * @param purchasableProperty
	 *			  integer to indicate whether to {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *			  {@link SearchFilter#IGNORE} <b>purchasableProperty</b> flag based
	 *			  filtering.
	 *
	 * @throws IllegalArgumentException
	 *			   If input passed is other than the values specified above.
	 */
	public void setPurchasableProperty(int purchasableProperty);

	/**
	 * Method to enable or disable <b>hasParentGroup</b> property based
	 * filtering i.e. if application is interested in listing only top
	 * parent group and not sub group/episodes, then this method should be
	 * called with <b>hasParentGroup</b> as {@link #DISABLE}.
	 * If application is not intersted in top parent group and intrested only in
	 * sub groups and episodes, then this method should be
	 * called with <b>hasParentGroup</b> as {@link #ENABLE}.
	 *
	 * <p>
	 * <B>NOTE:</B> If application sets the <b>hasParentGroup</b> flag
	 * value as {@link #IGNORE}, then this filter will be ignored and no action
	 * will be performed on this filter. <br>
	 * </p>
	 *
	 * @param hasParentGroup
	 *            integer to indicate whether to {@link ENABLE}/{@link DISABLE}/
	 *            {@link IGNORE} <b>hasParentGroup</b> flag based
	 *            filtering.
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 */
	public void setHasParentGroup(int hasParentGroup);

	/**
	 * Method returns the maximum results to be retrieved that is set in the
	 * filter. <br>
	 * Max result is applicable to event count in case of global search with
	 * result item as {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM}
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setMaxResults(int)},
	 * then default value of
	 * {@link AutoCompleteSearchFilter#DEFAULT_MAX_AUTO_COMPLETE_SEARCH_RESULTS}
	 * or {@link GlobalSearchFilter#DEFAULT_MAX_GLOBAL_SEARCH_RESULTS} will be
	 * returned.
	 * </p>
	 *
	 * @return maxResults that will be retrieved.
	 */
	public int getMaxResults();

	/**
	 * Method to get the sources in which the search has to be executed
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setSource(int)}, then
	 * default value of {@link SourceType#ALL} will be returned.
	 * </p>
	 *
	 * @return {@link SourceType}
	 */
	public int getSource();

	/**
	 * Method to get the event search criteria flags.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setCriteriaFlags(long)}
	 * , then default value of 0 will be returned.
	 * </p>
	 *
	 * @return {@link SearchCriteriaFlags}
	 */
	public long getCriteriaFlags();

	/**
	 * Method to get the time limit.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setTimeLimit(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return timeLimit
	 */
	public int getTimeLimit();

	/**
	 * Method to get the fields in which the string should be search for set in
	 * the filter.
	 *
	 * @return {@link SearchFields}
	 */
	public int getSearchField();

	/**
	 * This method return the search language which is set in the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by
	 * {@link #setSearchLanguage(String)}, then default value of
	 * {@link ISO639Lang#English} will be returned.
	 * </p>
	 *
	 * @return searchLanguage i.e. {@link ISO639Lang}
	 */
	public String getSearchLanguage();

	/**
	 * Method to get the region id which is set in the filter.
	 *
	 * @return the regionId
	 */
	public String getRegionId();

	/**
	 * Method to get whether the entitlement based filtering was enabled or not.
	 *
	 * @return true/false
	 */
	public boolean getSubscriptionEntitlement();

	/**
	 * Get the category that is set with the filter.
	 *
	 * @return {@link EventCategory}
	 */
	public EventCategory getCategory();

	/**
	 * Get the minimum parental rating that is set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by
	 * {@link #setMinParentalRating(int)}, then default value of 0 will be
	 * returned.
	 * </p>
	 *
	 * @return minParentalRating
	 */
	public int getMinParentalRating();

	/**
	 * Get the maximum parental rating that is set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by
	 * {@link #setMaxParentalRating(int)}, then default value of 0 will be
	 * returned.
	 * </p>
	 *
	 * @return maxParentalRating
	 */
	public int getMaxParentalRating();

	/**
	 * Get the maximum star rating set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setMaxStarRating(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return maxStarRating
	 */
	public int getMaxStarRating();

	/**
	 * Get the minimum star rating associated with the current filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setMinStarRating(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return minStarRating
	 */
	public int getMinStarRating();

	/**
	 * Method returns the event search start time in the UTC time format(number
	 * of seconds since from 01-JAN-1970))set in the filter.
	 *
	 * @return startTime
	 */
	public int getStartTime();

	/**
	 * Method returns the event search end time in the UTC time format(number of
	 * seconds since from 01-JAN-1970))set in the filter.
	 *
	 * @return endTime
	 */
	public int getEndTime();

	/**
	 * Get the currency code that is set with the filter.
	 *
	 * @return currencyCode
	 */
	public String getCurrencyCode();

	/**
	 * Get the catalogue Id that is set with the filter.
	 *
	 * @return catalogueId Catalogue Id set with filter
	 */
	public int getCatalogueId();

	/**
	 * Get the classification Id that is set with the filter.
	 *
	 * @return classificationId
	 */
	public int getClassificationId();

	/**
	 * Get the poster media classification Id that is set with the filter.
	 *
	 * @return posterClassificationMediaId
	 */
	public int getPosterMediaClassificationId();

	/**
	 * Get the Thumbnail classification Id that is set with the filter.
	 *
	 * @return thumbnailMediaClassificationId
	 */
	public int getThumbNailMediaClassificationId();

	/**
	 * Method to get the start year of release if set in the filter.
	 *
	 * @return startYearOfRelease
	 */
	public int getStartYearOfRelease();

	/**
	 * Method to get the end year of release if set in the filter.
	 *
	 * @return endYearOfRelease
	 */
	public int getEndYearOfRelease();

	/**
	 * @deprecated replaced by {@link #getLanguage(int)}
	 *             <p>
	 *             Method to get the audio language if set in the filter.
	 *
	 *             <p>
	 *             If not set previously by application, null will be returned.
	 *             </p>
	 *             </p>
	 *
	 * @return the audioLanguage
	 */
	public String getAudioLanguage();

	/**
	 * @deprecated replaced by {@link #getLanguage(int)}
	 *             <p>
	 *             Method to get the subtitle language set with the filter.
	 *
	 *             <p>
	 *             If not set previously by application, null will be returned.
	 *             </p>
	 *             </p>
	 *
	 * @return the subtitleLanguage
	 */
	public String getSubtitleLangauge();

	/**
	 * Method to get the country of production if set in the filter.
	 *
	 * <p>
	 * If not set previously by application, null will be returned.
	 * </p>
	 *
	 * @return the countryOfProduction
	 */
	public String getCountryOfProduction();

	/**
	 * Method to get the broadcaster name if set in the filter.
	 *
	 * <p>
	 * If not set previously by application, null will be returned.
	 * </p>
	 *
	 * @return the broadcasterName
	 */
	public String getBroadcasterName();

	/**
	 * Method to get the list of <code> Locator </code>, which was set in the
	 * filter previously by {@link #setLocators(Locator[])}.
	 *
	 * <p>
	 * <b>NOTE:</b> If not set previously, this method will return NULL.
	 * </p>
	 *
	 * @return the array of {@link Locator} set with filter.
	 */
	public abstract Locator[] getLocators();

	/**
	 * Method to get the profile id, which was set in the filter previously
	 * {@link #setProfileId(String)}.
	 *
	 * @return profileId set with filter
	 */
	public String getProfileId();

	/**
	 * @deprecated replaced by {@link SearchFilter#getExtendedFilterParam}
	 *
	 * Method to get extended search info
	 *
	 * <b>NOTE:</b> This API is used when information specific to a source need
	 * to be retrieved.
	 *
	 * @return ExtendedSearchParam
	 *
	 */
	public abstract ExtendedSearchParam getExtendedSearchParam();

	/**
	 * Method to get the audio or subtitle language set with the filter.
	 *
	 * <p>
	 * If not set previously by application, null will be returned.
	 * </p>
	 *
	 * @param langType
	 *            Type of language i.e. {@link #AUDIO_LANG} or
	 *            {@link #SUBTITLE_LANG} or ({@link #AUDIO_LANG} |
	 *            {@link #SUBTITLE_LANG}) or {@link #AUDIO_OR_SUBTITLE_LANG}
	 *
	 * @throws IllegalArgumentException
	 *             If <code>langType</code> is other than the
	 *             {@link #AUDIO_LANG} or {@link #SUBTITLE_LANG} or
	 *             {@link #AUDIO_OR_SUBTITLE_LANG} or ({@link #AUDIO_LANG} |
	 *             {@link #SUBTITLE_LANG}).<br>
	 *
	 * @return the {@link ISO639Lang} Language.
	 */
	public abstract String getLanguage(int langType)
			throws IllegalArgumentException;

	/**
	 * Method to get the search type
	 *
	 * <p>
	 * <b>NOTE:</b> By default the search type will be configured as
	 * {@link #SEARCH_TYPE_NORMAL} i.e. normal search for contents based on the
	 * user provided criteria if not set previously by
	 * {@link #SEARCH_TYPE_RECOMMENDATION}. Currently this is supported only for
	 * Global Search functionality and not for auto complete search. Also if
	 * search type is not set previously by
	 * {@link #AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL} then by default
	 * {@link #SEARCH_TYPE_NORMAL} will be selected. Currently this is supported
	 * only for auto complete search.
	 * </p>
	 *
	 * @return searchType search type which is performed can be
	 *         {@link #SEARCH_TYPE_NORMAL} or
	 *         {@link #SEARCH_TYPE_RECOMMENDATION}
	 *         {@link #AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL}
	 *
	 * @throws IllegalArgumentException
	 *             If <code>langType</code> is other than the
	 *             {@link #AUDIO_LANG} or {@link #SUBTITLE_LANG} or
	 *             {@link #AUDIO_OR_SUBTITLE_LANG} or ({@link #AUDIO_LANG} |
	 *             {@link #SUBTITLE_LANG}).
	 */
	public abstract int getSearchType()
			throws java.lang.IllegalArgumentException;

	/**
	 * Method to get extended filter params set previously using
	 * {@link #setExtendedFilterParam(ExtendedFilterParam[])}.
	 *
	 * @param type
	 * 				Specifies the type of ExFilterParam application need
	 * 				to be retrieved by application.
	 * 				Ex - {@link ExtendedFilterParam#FILTER_PARAM_TYPE_RECOMMENDATION}
	 * 					 {@link ExtendedFilterParam#FILTER_PARAM_TYPE_DLNA}.
	 * @return
	 * 				ExtendedFilterParam object, corresponding to input type.
	 * 				Note - A null check will have to be performed by application for validity
	 * 				of the returned object. If there is no ExFilterParam of corresponding
	 * 				type set this API will return null.
	 *
	 * @throws IllegalArgumentException
	 * 				If input type is invalid.
	 */
	public ExtendedFilterParam getExtendedFilterParam(int type) throws IllegalArgumentException;

	/**
	 * Method to get the search source along with attributes configured
	 * previously using {@link #setContentOriginFilters(ContentOriginFilter[])}
	 *
	 * @return originFilters array of {@link ContentOriginFilter}.
	 */
	public abstract ContentOriginFilter[] getContentOriginFilters();

	/**
	 * Method to get the configured instance type previously set by application
	 * using {@link #setResultElementType(int)}.
	 *
	 * <p>
	 * <strong>NOTE: </strong> If not set previously by application, then by
	 * default {@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP} |
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL} will be returned to
	 * application.
	 * </p>
	 *
	 * @return resultElementType either {@link #RESULT_ELEMENT_TYPE_GROUP}/
	 *         {@link #RESULT_ELEMENT_TYPE_INDIVIDUAL}/
	 *         {@link #RESULT_ELEMENT_TYPE_GRID_ITEM}.
	 */
	public abstract int getResultElementType();

	/**
	 * Method to get the grid item type set in the search filter.
	 *
	 * @return the grid item type
	 *
	 */
	public abstract int getResultElementGridItemType();

	/**
	 * Method to set the offer type for filtering the contents.
	 * <p>
	 * On Setting this filter, Application gets the list of all the events which
	 * is of specified offer type.
	 * </p>
	 *
	 * @param offerType
	 *            the int value contains the offer type.<br>
	 *             {@link #BookingOptions.PURCHASED_OFFER_TYPE_BUY_TO_OWN} <br>
	 *
	 * @throws IllegalArgumentException
	 *             If the offerType value is not in range.
	 */
	public void setOfferType(int offerType);

	/**
	 * Method to get the the offer type set by the application.
	 *
	 * @return the offer type <br>
	 *         {@link #BookingOptions.PURCHASED_OFFER_TYPE_NONE}/ {@link #BookingOptions.PURCHASED_OFFER_TYPE_BUY_TO_OWN} <br>
	 *
	 */
	public int getOfferType();

	/**
	 * Method to get the DVR filters that were set with the
	 * {@link #setDVRFilters(DVRFilter[])}
	 *
	 * @return DVRFilter array that was set by the application.
	 */
	public abstract DVRFilter[] getDVRFilters();

	/**
	 * Method to get whether the <b>purchasableProperty</b> property based
	 * filtering was enabled or disabled or ignored based on the previous call
	 * to {@link #setPurchasableProperty(int)}.
	 *
	 * <p>
	 * <b>NOTE:</b> If not set any value previously by application this method
	 * will return {@link SearchFilter#IGNORE}.
	 * </p>
	 *
	 * @return purchasableProperty, whether {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *		   {@link SearchFilter#IGNORE}.
	 */
	public int getPurchasableProperty();

	/**
	 * Method to get whether the <b>HasParentGroup</b> property based
	 * filtering was enabled or disabled or ignored based on the previous call
	 * to {@link #setHasParentGroup(int)}.
	 *
	 * <p>
	 * <b>NOTE:</b> If not set any value previously by application this method
	 * will return {@link #IGNORE}.
	 * </p>
	 *
	 * @return HasParentGroup, whether {@link #ENABLE}/{@link #DISABLE}/
	 *         {@link #IGNORE}.
	 */
	public int getHasParentGroup();

	/**
	 * Method to set the booking type & event status (combined) filters, that
	 * the application can use to search for specific content.
	 *
	 * <p>
	 * <B>NOTE:</B> The application has to create a DVRFilter object array & use
	 * {@link DVRFilter#setBookingType(int)} &
	 * {@link DVRFilter#setEventStatus(long)} API's to filter out content of
	 * it's choice.
	 * </p>
	 * <p>
	 *
	 * <pre>
	 * <B>For Example:</B> To set DVRFilter for EXPLICIT & SERIES events that are fully/partially recorded,
	 * //Create a DVRFilter object array for 2 booking types.
	 * DVRFilter[] dvrFilterArray = new DVRFilter[2];
	 *
	 * dvrFilterArray[0].setBookingType(CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
	 * dvrFilterArray[0].setEventStatus(EVENT_STATUS_RECORDED_MASK |
	 *                                  EVENT_STATUS_PARTIAL_RECORDED_MASK);
	 *
	 * dvrFilterArray[1].setBookingType(CONTENT_BOOKING_TYPE_FILTER_SERIES);
	 * dvrFilterArray[1].setEventStatus(EVENT_STATUS_RECORDED_MASK |
	 *                                  EVENT_STATUS_PARTIAL_RECORDED_MASK);
	 *
	 * //Use the GlobalSearchFilter instance & set the filter.
	 * gsFilter.setDVRFilters(dvrFilterArray);
	 * </pre>
	 *
	 * </p>
	 *
	 * @param dvrFilters
	 *            Array of DVRFilter objects.
	 *
	 * @throws IllegalArgumentException
	 *             If the array of objects is not an instance of DVRFilter.
	 *
	 * @see DVRFilter
	 * @see ContentFilterConstants
	 */
	public abstract void setDVRFilters(DVRFilter[] dvrFilters);
}
//[FEATURE_GLOBAL_SEARCH_END]//
