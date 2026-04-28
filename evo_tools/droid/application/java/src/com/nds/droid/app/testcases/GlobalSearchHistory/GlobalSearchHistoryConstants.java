/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search History
 *  File Name           :  GlobalSearchHistoryConstants.java
 *  Description         :  Constants and helper methods for Global Search History test cases
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearchHistory;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * GlobalSearchHistoryConstants
 * 
 * Constants used in Global Search History test cases
 */
public class GlobalSearchHistoryConstants {

    private static final String SUITE_NAME = "GlobalSearchHistoryConstants";

    // Search History specific constants
    public static final int GSA_INITIALIZATION_WAIT = 5000; // wait for GSA context initialization
    public static final int CLEANUP_STALL_TIME = 500;      // milliseconds
    public static final int HISTORY_RETRIEVE_STALL_TIME = 100;  // milliseconds
    public static final int SEARCH_FILTER_CONFIG_COMMIT_WAIT = 500; // delay after setting filter fields
    public static final int SEARCH_START_STALL_TIME = 500;   // delay before invoking startSearch()
    public static final int MAX_HISTORY_ITEMS = 50;         // maximum history items to retrieve
    public static final int MAX_GSA_VERIFICATION_ATTEMPTS = 10; // max GSA context verification attempts
    public static final int MAX_LOG_HISTORY_ITEMS = 10;     // max history items to log on failure

    // Expected values
    public static final int EMPTY_HISTORY_COUNT = 0;        // Expected count for first launch
    public static final String EMPTY_HISTORY_REASON = "Search history should be empty on first time launch";

    // Error codes
    public static final int ERROR_HISTORY_NULL = 1001;      // SearchHistoryList is null
    public static final int ERROR_HISTORY_RETRIEVAL = 1002; // Failed to retrieve history
    public static final int ERROR_HISTORY_NOT_EMPTY = 1003; // History not empty on first launch

    // Sort Order Constants
    int SEARCH_SORT_ORDER_ASCENDING = SortCriteria.SORT_ORDER_ASCENDING;
    int SEARCH_SORT_ORDER_DESCENDING = SortCriteria.SORT_ORDER_DESCENDING;

    // Language Constants
    public static final String SEARCH_LANGUAGE_ENGLISH = ISO639Lang.English;
    public static final String SEARCH_LANGUAGE_FRENCH = ISO639Lang.French;

    // Search Field Constants
    public static final int SEARCH_FIELD_TITLE = SearchFields.TITLE;
    public static final int SEARCH_FIELD_SYNOPSIS = SearchFields.SYNOPSIS;
    public static final int SEARCH_FIELD_ALL_STRING_FIELDS = SearchFields.ALL_STRING_FIELDS;


    /**
     * Validates that history count matches expected empty count
     * 
     * @param historyCount The actual history count
     * @return true if count is 0 (empty), false otherwise
     */
    public static boolean isHistoryEmpty(int historyCount) {
        boolean isEmpty = (historyCount == EMPTY_HISTORY_COUNT);
        TestLog.debug(SUITE_NAME + " History validation - Count: " + historyCount + 
                     ", Empty: " + isEmpty);
        return isEmpty;
    }

    /**
     * Gets error description for specified error code
     * 
     * @param errorCode The error code
     * @return Error description string
     */
    public static String getErrorDescription(int errorCode) {
        switch (errorCode) {
            case ERROR_HISTORY_NULL:
                return "SearchHistoryList is null";
            case ERROR_HISTORY_RETRIEVAL:
                return "Failed to retrieve search history";
            case ERROR_HISTORY_NOT_EMPTY:
                return "Search history is not empty on first launch";
            default:
                return "Unknown error code: " + errorCode;
        }
    }
}
