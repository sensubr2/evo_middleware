/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  GlobalSearchHelper.java
 *  Description         :  Helper methods for Global Search test cases
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Global Search Helper Class
 * Provides utility methods for Global Search test cases
 */
public class GlobalSearchHelper {

    /**
     * Print details of a search result item
     * @param resultItem SearchResultItem to print
     */
    public static void printGlobalSearchResult(SearchResultItem resultItem) {
        if (resultItem != null) {
            TestLog.info("========== Search Result Item ==========");
            
            Content content = resultItem.getContent();
            if (content != null) {
                int sourceType = content.getSource();
                TestLog.info("Content Source Type: " + sourceType);
                
                switch (sourceType) {
                    case ContentSourceType.TYPE_BROADCAST:
                        printBroadcastEventDetails(content);
                        break;
                    case ContentSourceType.TYPE_RECORDED:
                        printRecordedEventDetails(content);
                        break;
                    case ContentSourceType.TYPE_VOD:
                    case ContentSourceType.TYPE_PDL:
                    case ContentSourceType.TYPE_RESTART_TV:
                    case ContentSourceType.TYPE_CATCHUP_TV:
                        printIPEventDetails(content);
                        break;
                    default:
                        TestLog.info("Unknown content source type");
                        break;
                }
            } else {
                TestLog.info("Content is NULL");
            }
            TestLog.info("========================================");
        } else {
            TestLog.info("NULL SearchResultItem");
        }
    }

    /**
     * Print broadcast event details
     */
    private static void printBroadcastEventDetails(Content content) {
        try {
            DVBEvent event = (DVBEvent) content;
            TestLog.info("Event Name: " + event.getEventName());
            TestLog.info("Event Start Time: " + event.getEventStartTime());
            TestLog.info("Event Duration: " + event.getEventDuration());
            TestLog.info("Event Rating: " + event.getEventRating());
        } catch (Exception e) {
            TestLog.info("Error printing broadcast event details: " + e.getMessage());
            e.printStackTrace();
        }
    }

    /**
     * Print recorded event details
     */
    private static void printRecordedEventDetails(Content content) {
        try {
            DiskEvent event = (DiskEvent) content;
            TestLog.info("Recorded Event Name: " + event.getEventName());
            TestLog.info("Event Start Time: " + event.getEventStartTime());
            TestLog.info("Event Duration: " + event.getEventDuration());
        } catch (Exception e) {
            TestLog.info("Error printing recorded event details: " + e.getMessage());
            e.printStackTrace();
        }
    }

    /**
     * Print IP event details (VOD, PDL, etc.)
     */
    private static void printIPEventDetails(Content content) {
        try {
            IPEvent event = (IPEvent) content;
            TestLog.info("Asset Title: " + event.getEventName());
            TestLog.info("Program ID: " + Integer.toHexString(event.getEventProgramID()));
            TestLog.info("Group Program ID: " + event.getGroupProgramID());
            TestLog.info("Event Duration: " + event.getEventDuration());
            TestLog.info("Event Rating: " + event.getEventRating());
            TestLog.info("Catalogue ID: " + event.getEventCatalogID());
            TestLog.info("Star Rating: " + event.getStarRating());
            TestLog.info("Year Of Release: " + event.getYearOfRelease());
        } catch (Exception e) {
            TestLog.info("Error printing IP event details: " + e.getMessage());
            e.printStackTrace();
        }
    }

    /**
     * Print Global Search error status
     * @param status Error status code
     */
    public static void printGlobalSearchErrorStatus(int status) {
        TestLog.info("========== Search Error Status: " + status + " ==========");
        
        switch (status) {
            case SearchStatus.FAILED:
                TestLog.info("Search FAILED");
                break;
            case SearchStatus.INTERRUPTED:
                TestLog.info("Search INTERRUPTED");
                break;
            case SearchStatus.TIMEDOUT:
                TestLog.info("Search TIMEDOUT");
                break;
            case SearchStatus.TIMEDOUT_STOP_FAILED:
                TestLog.info("Search TIMEDOUT_STOP_FAILED");
                break;
            case SearchStatus.DISPOSE_FAILED:
                TestLog.info("Search DISPOSE_FAILED");
                break;
            case SearchStatus.RETRIEVAL_FAILED:
                TestLog.info("Search RETRIEVAL_FAILED");
                break;
            case SearchStatus.RETRIEVAL_INSUFFICIENT:
                TestLog.info("Search RETRIEVAL_INSUFFICIENT");
                break;
            case SearchStatus.STOP_FAILED:
                TestLog.info("Search STOP_FAILED");
                break;
            case SearchStatus.EXPAND_RESULT_FAILED:
                TestLog.info("Search EXPAND_RESULT_FAILED");
                break;
            default:
                TestLog.info("Unknown error status");
                break;
        }
        TestLog.info("================================================");
    }

    /**
     * Check if source and result type match
     * @param sourceMask Source type from filter
     * @param resultType Content source type from result
     * @return true if they match
     */
    public static boolean isSourceAndResultSame(int sourceMask, int resultType) {
        // If source is ALL, any result is valid
        if (sourceMask == SourceType.ALL) {
            return true;
        }

        // Check specific source type matches
        switch (sourceMask) {
            case SourceType.BROADCAST:
                return (resultType == ContentSourceType.TYPE_BROADCAST);
            case SourceType.RECORDED:
                return (resultType == ContentSourceType.TYPE_RECORDED);
            case SourceType.VOD:
                return (resultType == ContentSourceType.TYPE_VOD);
            case SourceType.PDL:
                return (resultType == ContentSourceType.TYPE_PDL);
            case SourceType.RESTART_TV:
                return (resultType == ContentSourceType.TYPE_RESTART_TV);
            case SourceType.CATCHUP_TV:
                return (resultType == ContentSourceType.TYPE_CATCHUP_TV);
            case SourceType.DLNA:
                return (resultType == ContentSourceType.TYPE_DLNA);
            default:
                TestLog.info("Unknown source type: " + sourceMask);
                break;
        }
        return false;
    }

    /**
     * Compare source types using bitwise operation
     * @param resultSource Result source type
     * @param searchSource Search source type (may be a bitmask of allowed sources)
     * @return true if there is any overlap between result and search source bits
     */
    public static boolean compareSourceType(int resultSource, int searchSource) {
        // Check if any bit set in resultSource is also set in searchSource
        return ((resultSource & searchSource) != 0);
    }

    /**
     * Compare search strings (case-insensitive)
     * @param searchString Original search string
     * @param resultSearchString Result search string
     * @return true if strings match
     */
    public static boolean compareSearchString(String searchString, String resultSearchString) {
        if (searchString == null || resultSearchString == null) {
            return false;
        }
        
        String search = searchString.toLowerCase();
        String result = resultSearchString.toLowerCase();
        
        return result.indexOf(search) >= 0;
    }

    /**
     * Check if search string is valid for auto-suggestion
     * @param searchString String to check
     * @return true if valid for auto-suggestion
     */
    public static boolean isValidForAutoSuggestion(String searchString) {
        return (searchString != null && 
                searchString.length() >= GlobalSearchConstants.MIN_SEARCH_CHARS);
    }

    /**
     * Print Global Search status for debugging
     * @param status Search status code
     */
    public static void printGlobalSearchStatus(int status) {
        String statusString;
        
        switch (status) {
            case SearchStatus.INITIATED:
                statusString = "INITIATED";
                break;
            case SearchStatus.IN_PROGRESS:
                statusString = "IN_PROGRESS";
                break;
            case SearchStatus.COMPLETED:
                statusString = "COMPLETED";
                break;
            default:
                statusString = "UNKNOWN (" + status + ")";
                break;
        }
        
        TestLog.info("Global Search Status: " + statusString);
    }
}
