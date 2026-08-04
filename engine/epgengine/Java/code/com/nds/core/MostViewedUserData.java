/*******************************************************************************
* Copyright (c) Synamedia Limited 2025
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
********************************************************************************
*                                                                              *
*  Project Name        :  EPG engine                                           *
*  Task/Module Name    :  com.nds.core                                         *
*  File Name           :  MostViewedUserData.java                              *
*  Author              :                                                       *
*  Originated          :                                                       *
*                                                                              *
*  Description         :  interface for getting the most viewed languages,     *
*                         categories and other details                         *
*                                                                              *
********************************************************************************
*                                                                              *
*  Last Modification  (Ref. PVCS for Modification History)                     *
*  -------------------------------------------------------                     *
*                                                                              *
*                                                                              *
********************************************************************************/
//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//

package com.nds.core;

/**
 * <p>
 * The class <code>MostViewedUserData</code> is a singleton class that provides
 * user most viewed languages and categories.
 * </p>
 */

public final class MostViewedUserData{

    /**
     * Instance of MostViewedUserData class
     */
    private static MostViewedUserData _instance = null;

    private static final int MOST_VIEWED_REQUEST_TYPE_CATEGORY = 0;

    private static final int MOST_VIEWED_REQUEST_TYPE_LANGUAGE = 1;

    public static final int CHANNEL_LIST_TYPE_MOST_WATCHED = 0;

    public static final int CHANNEL_LIST_TYPE_RECENT_WATCHED = 1;

    /* Maximum channel list sizes per request type */
    private static final int MAX_MOST_WATCHED_CHANNELS = 20;

    private static final int MAX_RECENT_WATCHED_CHANNELS = 10;


    /** constructor */
    private MostViewedUserData()
    {
    }

    /*** Native functions ***/

    /** Get the most viewed info **/
    private static native byte[] natGetMostViewedInfo(int type);

    private static native int[] natGetChannelList(int type, int size);

    /**
     * Create a <code>MostViewedUserData</code> object.
     */
    public static MostViewedUserData getInstance() {
        if (_instance == null) {
            _instance = new MostViewedUserData();
        }
        return _instance;
    }

    /**
     * Retrieves most viewed languages information.
     * <p>
     * The most viewed ranking precedence is in descending order.
     * </p>
     * <p>
     * The returned byte array {@code result} is structured as follows:
     * <ul>
     *   <li>{@code result[0]}: Contains the ID of the first language. This ID directly
     *       corresponds to one of the languages listed in the table below.</li>
     *   <li>{@code result[1]}: Represents the second language. This ID directly
     *       corresponds to one of the languages listed in the table below.</li>
     * </ul>
     * </p>
     * <p>
     * The function returns {@code null} under the following conditions:
     * <ul>
     *   <li>If the source returns null data or data with 0 length.</li>
     * </ul>
     * </p>
     * <p>
     * The language IDs are mapped as follows:
     * <ul>
     *   <li>{@code 1} : TAMIL</li>
     *   <li>{@code 2} : TELUGU</li>
     *   <li>{@code 3} : MARATHI</li>
     *   <li>{@code 4} : KANNADA</li>
     *   <li>{@code 5} : BENGALI</li>
     *   <li>{@code 6} : MALAYALAM</li>
     *   <li>{@code 7} : GUJARATI</li>
     *   <li>{@code 8} : PUNJABI</li>
     *   <li>{@code 9} : ODIA</li>
     *   <li>{@code 10} : OTHERS</li>
     *   <li>{@code 11} : HINDI_REGIONAL</li>
     *   <li>{@code 12} : HINDI</li>
     *   <li>{@code 13} : ENGLISH</li>
     * </ul>
     * </p>
     *
     * @return byte array {@code result} containing processed language information,
     *         or {@code null} if the source data is not available.
     */
    public byte[] getLanguages() {
        byte[] dataByte = null;
        dataByte = natGetMostViewedInfo(MOST_VIEWED_REQUEST_TYPE_LANGUAGE);

        // Explicitly check if dataByte[0] != 0
        if ((dataByte != null) && (dataByte.length != 0) && (dataByte[0] != 0)) {
            return dataByte;
        }

        // This handles cases where dataByte (after natGetMostViewedInfo()) is null
        return null;
    }


     /**
     * Retrieves most viewed categories information.
     * <p>
     * The most viewed ranking precedence is in descending order.
     * </p>
     * <p>
     * The returned array {@code result} is structured as follows:
     * <ul>
     *   <li>{@code result[0]}: Contains the ID of the first category. This ID directly
     *       corresponds to one of the categories listed in the table below.</li>
     *   <li>{@code result[1]}: Represents the second category. This ID directly
     *       corresponds to one of the categories listed in the table below.</li>
     * </ul>
     * </p>
     * <p>
     * The function returns {@code null} under the following conditions:
     * <ul>
     *   <li>If the source returns null data or data with 0 length.</li>
     * </ul>
     * </p>
     * <p>
     * The category IDs are mapped as follows:
     * <ul>
     *   <li>{@code 1} : TV_SHOWS</li>
     *   <li>{@code 2} : MOVIES</li>
     *   <li>{@code 3} : SPORTS</li>
     *   <li>{@code 4} : NEWS</li>
     *   <li>{@code 5} : MUSIC</li>
     *   <li>{@code 6} : LIFESTYLE</li>
     *   <li>{@code 7} : SPIRITUAL</li>
     *   <li>{@code 8} : KIDS</li>
     *   <li>{@code 9} : KNOWLEDGE</li>
     * </ul>
     * </p>
     *
     * @return byte array {@code result} containing processed category information,
     *         or {@code null} if the source data is not available.
     */
    public byte[] getCategories() {
        byte[] dataByte = null;
        dataByte = natGetMostViewedInfo(MOST_VIEWED_REQUEST_TYPE_CATEGORY);

        // Explicitly check if dataByte[0] != 0
        if ((dataByte != null) && (dataByte.length != 0) && (dataByte[0] != 0)) {
            return dataByte;
        }

        // This handles cases where dataByte (after natGetMostViewedInfo()) is null
        return null;
    }
	 
  /**
     * Retrieves channel LCNs for the requested list type.
     * <p>
     * Supported request types:
     * <ul>
     *   <li>{@code CHANNEL_LIST_TYPE_MOST_WATCHED} ({@code 0})</li>
     *   <li>{@code CHANNEL_LIST_TYPE_RECENT_WATCHED} ({@code 1})</li>
     * </ul>
     * </p>
     * <p>
     * Ordering:
     * <ul>
     *   <li>Most Watched: ordered by backend most-watched ranking.</li>
     *   <li>Recent Watched: ordered by most recently tuned/viewed first.</li>
     * </ul>
     * </p>
     * <p>
     * Size limits:
     * <ul>
     *   <li>Most Watched: maximum {@link #MAX_MOST_WATCHED_CHANNELS} channels</li>
     *   <li>Recent Watched: maximum {@link #MAX_RECENT_WATCHED_CHANNELS} channels</li>
     * </ul>
     * Maximum result size is fixed per request type: MOST_WATCHED supports up to 20 LCNs, 
     * and RECENT_WATCHED supports up to 10 LCNs. Any requested size above these limits 
     * will be capped to the configured maximum.
     * </p>
     *
     * @param type request type:
     *             {@code CHANNEL_LIST_TYPE_MOST_WATCHED} or
     *             {@code CHANNEL_LIST_TYPE_RECENT_WATCHED}
     * @param size requested number of channels (must be greater than 0)
     * @return array of channel LCNs in ranked order, or {@code null} if no data is available
     * @throws IllegalArgumentException if {@code size <= 0}
     * @throws IllegalArgumentException if {@code type} is not 0 or 1
     */
    public int[] getChannels(int type, int size) throws IllegalArgumentException {
        // Validate input size
        if (size <= 0) {
            throw new IllegalArgumentException("getChannels: size must be > 0, got " + size);
        }
        
        // Validate request type and cap size to maximum
        if (type == CHANNEL_LIST_TYPE_MOST_WATCHED) {
            if (size > MAX_MOST_WATCHED_CHANNELS) {
                size = MAX_MOST_WATCHED_CHANNELS;
            }
        } else if (type == CHANNEL_LIST_TYPE_RECENT_WATCHED) {
            if (size > MAX_RECENT_WATCHED_CHANNELS) {
                size = MAX_RECENT_WATCHED_CHANNELS;
            }
        } else {
            throw new IllegalArgumentException("getChannels: invalid type " + type + ", expected 0 (MOST_WATCHED) or 1 (RECENT_WATCHED)");
        }
        
        // Call native layer for LCN data
        int[] result = natGetChannelList(type, size);

        return result;
    }
}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
