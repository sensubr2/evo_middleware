/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  GlobalSearchConstants.java
 *  Description         :  Constants and enumerations for Global Search test cases
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

/**
 * Global Search Test Constants
 * Contains all constant values used across Global Search test cases
 */
public interface GlobalSearchConstants {

    // Source Type Constants
    int SEARCH_SOURCE_RECORDED = SourceType.RECORDED;
    int SEARCH_SOURCE_BROADCAST = SourceType.BROADCAST;
    int SEARCH_SOURCE_VOD = SourceType.VOD;
    int SEARCH_SOURCE_PDL = SourceType.PDL;
    int SEARCH_SOURCE_RESTART_TV = SourceType.RESTART_TV;
    int SEARCH_SOURCE_CATCHUP_TV = SourceType.CATCHUP_TV;
    int SEARCH_SOURCE_DLNA = SourceType.DLNA;
    int SEARCH_SOURCE_ALL = SourceType.ALL;
    
    // Language Constants
    String SEARCH_LANGUAGE_ENGLISH = ISO639Lang.English;
    String SEARCH_LANGUAGE_FRENCH = ISO639Lang.French;
    
    // Search Field Constants
    int SEARCH_FIELD_TITLE = SearchFields.TITLE;
    int SEARCH_FIELD_SYNOPSIS = SearchFields.SYNOPSIS;
    int SEARCH_FIELD_ALL_STRING_FIELDS = SearchFields.ALL_STRING_FIELDS;
    
    // Sort Order Constants
    int SEARCH_SORT_ORDER_ASCENDING = SortCriteria.SORT_ORDER_ASCENDING;
    int SEARCH_SORT_ORDER_DESCENDING = SortCriteria.SORT_ORDER_DESCENDING;
    
    // Sort Type Constants
    int SEARCH_SORT_TYPE_TITLE = SortCriteria.SORT_TYPE_TITLE;
    
    // Region ID - Default value, can be overridden by config
    String SEARCH_REGION_ID = "3";
    
    // Timing Constants (in milliseconds)
    int SEARCH_CLEANUP_STALL_TIME = 2000;           // Wait time for cleanup operations
    int SEARCH_PAGE_RETRIEVE_STALL_TIME = 5000;     // Wait time for page retrieval
    int SEARCH_INITIALIZATION_WAIT = 2000;           // Wait time after getting GlobalSearchManager
    int SEARCH_MANAGER_INITIALIZATION_WAIT = 5000;   // Wait time after manager acquisition in delayed-start tests
    int SEARCH_FILTER_CONFIG_COMMIT_WAIT = 500;      // Small delay after setting filter fields before creating provider
    int SEARCH_RETRIEVAL_BUFFER_STALL_TIME = 10000; // Extra buffer wait time after search timeout for retrieval
    
    // Minimum character count for auto-suggestion
    int MIN_SEARCH_CHARS = 3;
}
