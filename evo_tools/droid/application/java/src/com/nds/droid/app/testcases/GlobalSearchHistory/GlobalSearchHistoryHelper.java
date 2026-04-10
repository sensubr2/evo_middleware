/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search History
 *  File Name           :  GlobalSearchHistoryHelper.java
 *  Description         :  Helper methods for Global Search History test cases
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearchHistory;

import com.nds.droid.framework.util.TestLog;


/**
 * GlobalSearchHistoryHelper
 * 
 * Helper class providing utility methods for Global Search History test cases
 */
public class GlobalSearchHistoryHelper {

    private static final String SUITE_NAME = "GlobalSearchHistoryHelper";

    /**
     * Prints detailed information about a search history item
     * 
     * @param index The index of the item
     * @param historyItem The SearchHistory item to print
     */
    public static void printSearchHistoryItem(int index, Object historyItem) {
        if (historyItem == null) {
            TestLog.debug(SUITE_NAME + " History Item [" + index + "]: NULL");
            return;
        }
        
        try {
            TestLog.debug(SUITE_NAME + " ========================================");
            TestLog.debug(SUITE_NAME + " History Item [" + index + "]: " + historyItem.toString());
            TestLog.debug(SUITE_NAME + " ========================================");
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Error printing history item [" + index + "]: " + 
                         e.getMessage());
        }
    }

    /**
     * Logs error status with detailed description
     * 
     * @param errorCode The error code
     */
    public static void printSearchHistoryErrorStatus(int errorCode) {
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " Search History Error Status:");
        TestLog.debug(SUITE_NAME + "   - Error Code: " + errorCode);
        TestLog.debug(SUITE_NAME + "   - Error Description: " + 
                     GlobalSearchHistoryConstants.getErrorDescription(errorCode));
        TestLog.debug(SUITE_NAME + " Troubleshooting steps:");
        
        switch (errorCode) {
            case GlobalSearchHistoryConstants.ERROR_HISTORY_NULL:
                TestLog.debug(SUITE_NAME + "   1) Check GSA context initialization");
                TestLog.debug(SUITE_NAME + "   2) Verify GlobalSearchManager.getInstance() succeeded");
                TestLog.debug(SUITE_NAME + "   3) Ensure GSA_ComponentInit_Internal() was called");
                break;
            case GlobalSearchHistoryConstants.ERROR_HISTORY_RETRIEVAL:
                TestLog.debug(SUITE_NAME + "   1) Check GSA configuration files (gsa.cfg)");
                TestLog.debug(SUITE_NAME + "   2) Verify search history database is accessible");
                TestLog.debug(SUITE_NAME + "   3) Check system logs for GSA errors");
                break;
            case GlobalSearchHistoryConstants.ERROR_HISTORY_NOT_EMPTY:
                TestLog.debug(SUITE_NAME + "   1) This should be the first launch of search");
                TestLog.debug(SUITE_NAME + "   2) If not first launch, previous searches may be cached");
                TestLog.debug(SUITE_NAME + "   3) Consider running after factory reset");
                TestLog.debug(SUITE_NAME + "   4) Check if other search operations have run");
                break;
            default:
                TestLog.debug(SUITE_NAME + "   Unknown error code - check GSA implementation");
        }
        
        TestLog.debug(SUITE_NAME + " ========================================");
    }

    /**
     * Logs search history summary statistics
     * 
     * @param totalCount Total number of history items
     * @param maxResults Maximum results configured
     * @param isFirstLaunch Whether this is first launch
     */
    public static void printSearchHistorySummary(int totalCount, int maxResults, boolean isFirstLaunch) {
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " Search History Summary:");
        TestLog.debug(SUITE_NAME + "   - Total Items: " + totalCount);
        TestLog.debug(SUITE_NAME + "   - Max Results: " + maxResults);
        TestLog.debug(SUITE_NAME + "   - First Launch: " + isFirstLaunch);
        TestLog.debug(SUITE_NAME + "   - Empty History: " + (totalCount == 0));
        
        if (totalCount == 0) {
            TestLog.debug(SUITE_NAME + "   Status: EMPTY (Expected for first launch)");
        } else if (totalCount > 0 && totalCount <= maxResults) {
            TestLog.debug(SUITE_NAME + "   Status: PARTIAL (" + totalCount + " items)");
        } else if (totalCount > maxResults) {
            TestLog.debug(SUITE_NAME + "   Status: FULL (" + totalCount + " items, exceeds max)");
        } else {
            TestLog.debug(SUITE_NAME + "   Status: UNKNOWN (count=" + totalCount + ")");
        }
        
        TestLog.debug(SUITE_NAME + " ========================================");
    }

    /**
     * Validates search history count for first launch scenario
     * 
     * @param historyCount The actual history count
     * @return true if count is 0 (empty, as expected), false otherwise
     */
    public static boolean validateFirstLaunchHistory(int historyCount) {
        boolean isValid = GlobalSearchHistoryConstants.isHistoryEmpty(historyCount);
        
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " First Launch History Validation:");
        TestLog.debug(SUITE_NAME + "   - Expected: " + GlobalSearchHistoryConstants.EMPTY_HISTORY_COUNT + 
                     " (empty)");
        TestLog.debug(SUITE_NAME + "   - Actual: " + historyCount);
        TestLog.debug(SUITE_NAME + "   - Validation Result: " + (isValid ? "PASS" : "FAIL"));
        
        if (!isValid) {
            TestLog.debug(SUITE_NAME + "   Note: History should be empty on first launch");
            TestLog.debug(SUITE_NAME + "   This may indicate test is not running on first launch");
        }
        
        TestLog.debug(SUITE_NAME + " ========================================");
        
        return isValid;
    }
}
