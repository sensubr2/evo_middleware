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
 *  Task/Module Name    :  com.nds.core.search
 *  File Name           :  SortCriteria.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>SortCriteria</code> provide the sorting constants and Sorting methods
 * to Application. <br>
 * 
 * For sorting the results obtained for Global Search. </br>
 * </p>
 * 
 */
public class SortCriteria {
	/**
	 * Sort Order - NONE
	 */
	public static final byte SORT_ORDER_NONE = 0;

	/**
	 * Sort Order - Ascending
	 */
	public static final byte SORT_ORDER_ASCENDING = 1;

	/**
	 * Sort Order - Descending
	 */
	public static final byte SORT_ORDER_DESCENDING = 2;

	/**
	 * Constant for sort type NONE.
	 */
	public static final int SORT_TYPE_NONE = 0;

	/**
	 * Constant for sorting results based on Title.
	 */
	public static final int SORT_TYPE_TITLE = 1;

	/**
	 * Constant for sorting results based on start time.
	 */
	public static final int SORT_TYPE_START_TIME = 2;

	/**
	 * Constant for sorting based on Result Source.
	 * <p>
	 * Source can be: <br>
	 * <ol>
	 * <li>Broadcast.</li>
	 * <li>Recorded/Downloaded</li>
	 * <li>VOD Catalogue</li>
	 * <li>PDL Catalogue</li>
	 * <li>DLNA</li>
	 * <li>ALL</li>
	 * </ol>
	 * </p>
	 */
	public static final int SORT_TYPE_SOURCE = 3;

	/**
	 * Constant for sorting based on business relevance.
	 */
	public static final int SORT_TYPE_RELEVANCE = 6;

	/**
	 * Constant for sorting based on added time. Added time is the time at which
	 * assets are added to VOD catalog.
	 */
	public static final int SORT_TYPE_ADDED_TIME = 7;

	/**
	 * Constant for sorting based on expiration time.
	 */
	public static final int SORT_TYPE_EXPIRATION_TIME = 9;

    /**
     *  Constant for sorting results based on sort title.
     *  <p>
     *  Sort Title is another field associated with each event 
     *  where articles are removed from the actual event title 
     *  and stored in this field,for making search or sort faster.
     *  <p>
     *  <strong>For Example:</strong>
     *  <pre>
     *  Event 1:
     *  Event Title: “The pirates of Caribbean”
     *  Sort title: “pirates of Caribbean”
     *  
     *  Event 2:
     *  Event Title: “A homemaker”
     *  Sort title: “homemaker”
     *  
     *  Event 3:
     *  Event Title: “An elevator”
     *  Sort title: “elevator”
     *  
     *  On applying sorting with SORT_TITLE, results returned to application 
     *  will be in the below order:
     *  Event 3, Event 2, Event 1.
     *  
     *  If applied with TITLE, then
     *  Event 2, Event 3, Event 1.
     *  </pre>
     *  </p>
     *
     *  Hence while sorting, Sort Title field will be taken to compare the results
     *  and provide the sorted list to application.
     */
    public static final int SORT_TYPE_SORT_TITLE = 12;

	/**
	 * Constant for sorting based on star rating.
	 */
	public static final int SORT_TYPE_STAR_RATING = 13;

	/**
	 * Constant for sorting based on year of release.
	 */
	public static final int SORT_TYPE_YEAR_OF_RELEASE = 14;

	/**
	 * Constant for sorting based on event genre.
	 */
	public static final int SORT_TYPE_GENRE = 15;
	
	/**
	 * Constant for sorting results based on video format.
	 * <p>
	 * Video Format can be: <br>
	 * <ol>
	 * <li>SD</li>
	 * <li>HD</li>
	 * <li>3D</li>
	 * <li>ALL</li>
	 * </ol>
	 * </p>
	 */
	public static final int SORT_TYPE_VIDEO_FORMAT = 16;

	/**
	 * Constant for result ordering.
	 * 
	 * <p>
	 * If this sorting criteria is set, results will be ordered as: Current
	 * Broadcast events, Video-on-Demand Assets, Recorded/Downloaded contents,
	 * Broadcast future events.<br>
	 * <B>NOTE:</B> The corresponding sort order for the field is ignored if
	 * set.
	 * </p>
	 */
	public static final int SORT_TYPE_SPECIAL_CHRONOLOGICAL = 17; 

	/**
	 * Constant for sequence based sorting i.e sorting based on Ingestion time.
	 */
	public static final int SORT_TYPE_SPECIAL_SEQUENCE = 18;

	/**
	 * Constant for sorting based on the event's viewed status.
	 */
	public static final int SORT_TYPE_VIEWED_STATUS = 19;
	
	/**
	 * Constant for sorting based on the series name.
	 */	
	public static final int SORT_TYPE_SERIES_NAME = 20;

	/**
	 * Constant for Default sort type.
	 */	
	public static final int SORT_TYPE_DEFAULT = 21;
	
	/**
	 * Constant for sorting based on the season number.
	 */
	public static final int SORT_TYPE_SEASON_NUMBER  = 22;

	/**
	 * Constant for sorting based on the episode number.
	 */
	public static final int SORT_TYPE_EPISODE_NUMBER  = 23;
	
	/**
	 * Constant for sorting based on the logical channel number.
	 */
	public static final int SORT_TYPE_LOGICAL_CHANNEL_NUMBER  = 24;

	/**
	 * Constant for sorting based on Popularity.
	 */
	public static final int SORT_TYPE_POPULARITY = 25;

	/**
	 * Constant for sorting based on Exhibition date.
	 */
	public static final int SORT_TYPE_EXHIBITION_DATE = 26;

	/**
	 * Constant for sorting based on the download end time.
	 */
	public static final int SORT_TYPE_DOWNLOAD_END_TIME  = 27;

	/**
	 * Constant for sorting based on the recorded duration.
	 */
	public static final int SORT_TYPE_RECORDED_DURATION = 28;

	/**
	 * Constant for sorting content list where groups will be given priority.
	 */
	public static final int SORT_TYPE_SERIES_FIRST  = 29;
	
	/**
	 * Constant for sorting the episodes within a specific group based on the
	 * order number defined during ingestion <br>
	 * <p>
	 * <strong>For Example:</strong><br>
	 * Consider a group content say “GroupA” having episodes, ingested in the
	 * order "Episode1, Episode2, Episode3, Episode10, Episode20, Episode30"<br>
	 * 
	 * - On applying sorting with {@link #SORT_TYPE_GROUP_ORDER}, results
	 * returned to application will be in the same order as ingested i.e.
	 * "Episode1, Episode2, Episode3, Episode10, Episode20, Episode30"
	 * </p>
	 * 
	 * <b>NOTE:</b> <br>
	 * 1. This constant must only be used in conjunction with the filter,
	 * {@link GlobalSearchFilter#setGroupContentLocator(com.nds.epg.appbase.Locator)}
	 * <br>
	 * 2. This constant must be used only for Linear and VOD group contents.
	 */
	public static final int SORT_TYPE_GROUP_ORDER = 30;
	
	/**
	 * Constant for sorting the download assets which could be in following
	 * state downloading, queued, paused or suspended based on the list order
	 * which is maintained in MSP <br>
	 * <p>
	 */
	public static final int SORT_TYPE_DOWNLOAD_LIST_ORDER = 31;
	
	/**
	 * Constant for sorting based on Order Number
	 */
	public static final int SORT_TYPE_CONTENT_ORDER_NUMBER  = 32;

	/*
	 * Variable to store the order in which the result list should be provided
	 * to the Application.<br> Sort order can be any one from {@link
	 * #SORT_ORDER_NONE}/ {@link #SORT_ORDER_ASCENDING}/ {@link
	 * #SORT_ORDER_DESCENDING}
	 */
	private int order;

	/*
	 * Variable to store the sort type in which the result list should be
	 * provided to the Application.<br> Sort order can be any one from {@link
	 * #SORT_TYPE_NONE}/ {@link #SORT_TYPE_GENRE}/ {@link #SORT_TYPE_RELEVANCE}/
	 * {@link #SORT_TYPE_TITLE}/{@link #SORT_TYPE_SOURCE}/ {@link
	 * #SORT_TYPE_STAR_RATING}/{@link #SORT_TYPE_START_TIME}/ {@link
	 * #SORT_TYPE_VIDEO_FORMAT}/{@link #SORT_TYPE_YEAR_OF_RELEASE}/{@link
	 * #SORT_TYPE_EXHIBITION_DATE}/{@link #SORT_TYPE_POPULARITY}/{@link
	 * #SORT_TYPE_ADDED_TIME}
	 */
	private int type;

	/**
	 * Default constructor to get the <code>SortCriteria</code> object.
	 */
	public SortCriteria() {
		this.order = SortCriteria.SORT_ORDER_NONE;
		this.type = SortCriteria.SORT_TYPE_NONE;
	}

	/**
	 * Method to set the sorting order which has to be applied on the search
	 * query
	 * 
	 * @param order
	 *            Sorting Order ({@link #SORT_ORDER_ASCENDING} or
	 *            {@link #SORT_ORDER_DESCENDING} or {@link #SORT_ORDER_NONE})
	 * 
	 * @throws IllegalArgumentException
	 *             if sort order is other than above mentioned
	 */
	public void setOrder(final int order) throws IllegalArgumentException {
		if (order < SortCriteria.SORT_ORDER_NONE
				|| order > SortCriteria.SORT_ORDER_DESCENDING) {
			throw new IllegalArgumentException();
		}
		this.order = order;

	}

	/**
	 * Method to set the sort type.
	 * 
	 * @param sortType
	 *            {@link #SORT_TYPE_NONE},{@link #SORT_TYPE_GENRE},
	 *            {@link #SORT_TYPE_RELEVANCE}, {@link #SORT_TYPE_TITLE},
	 *            {@link #SORT_TYPE_SOURCE}, {@link #SORT_TYPE_STAR_RATING},
	 *            {@link #SORT_TYPE_START_TIME}, {@link #SORT_TYPE_VIDEO_FORMAT}
	 *            , {@link #SORT_TYPE_YEAR_OF_RELEASE} ,
	 *            {@link #SORT_TYPE_EXHIBITION_DATE} ,
	 *            {@link #SORT_TYPE_POPULARITY},{@link #SORT_TYPE_ADDED_TIME},
	 *            {@link #SORT_TYPE_GROUP_ORDER},
	 *            {@link #SORT_TYPE_DOWNLOAD_LIST_ORDER}
	 * 
	 * @throws IllegalArgumentException
	 *             if sort type is other than above mentioned
	 */
	public void setType(final int sortType) throws IllegalArgumentException {
		if (sortType < SortCriteria.SORT_TYPE_NONE
				|| sortType > SortCriteria.SORT_TYPE_CONTENT_ORDER_NUMBER) {
			throw new IllegalArgumentException();
		}
		this.type = sortType;

	}

	/**
	 * Method to get the sort order.
	 * 
	 * @return sortOrder. {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 */
	public int getOrder() {
		return this.order;
	}

	/**
	 * Method to set the sort type.
	 * 
	 * @return sortType {@link #SORT_TYPE_NONE},{@link #SORT_TYPE_GENRE},
	 *         {@link #SORT_TYPE_RELEVANCE}, {@link #SORT_TYPE_TITLE},
	 *         {@link #SORT_TYPE_SOURCE}, {@link #SORT_TYPE_STAR_RATING},
	 *         {@link #SORT_TYPE_START_TIME}, {@link #SORT_TYPE_VIDEO_FORMAT} ,
	 *         {@link #SORT_TYPE_YEAR_OF_RELEASE},
	 *         {@link #SORT_TYPE_EXHIBITION_DATE} ,{@link #SORT_TYPE_POPULARITY}
	 *         ,{@link #SORT_TYPE_ADDED_TIME}
	 */
	public int getType() {
		return this.type;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
