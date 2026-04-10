/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search History
 *  File Name           :  S24_T01_BasicSearchHistoryTest.java
 *  Description         :  L3 Test for verifying empty search history on first time launch
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearchHistory;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchHistoryList;


/**
 * Test Case S24_T01: Basic Search History Test
 * 
 * Test Steps:
 * 1) Initialize GlobalSearchManager
 * 2) Retrieve search history from the system
 * 3) Verify search history is empty on first time launch
 * 4) Pass the test case if search history count is 0 (empty)
 * 
 * Expected Result:
 * Search history should be empty (count = 0) on first time launch of search screen
 */
public class S24_T01_BasicSearchHistoryTest extends TestCase {

    private static final String SUITE_NAME = "S24_T01_BasicSearchHistoryTest";
    
    private GlobalSearchManager gsManager = null;
    
    private int searchTimeout;
    private int maxResults;
    private boolean testPassed = false;
    private String verificationReason = "";
    private int historyCount = -1;
    private DroidConfig droidConfig = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        
        try {
            // Read configuration from droid.cfg
            droidConfig = new DroidConfig();
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Failed to open droid.cfg");
                return false;
            }
            
            try {
                // Load configuration parameters for search history test
                searchTimeout = droidConfig.getInteger("SEARCH_HISTORY_DATA", "SEARCH_TIMEOUT");
                maxResults = droidConfig.getInteger("SEARCH_HISTORY_DATA", "SEARCH_MAX_RESULTS");
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + " Configuration error: " + e.getMessage());
                e.printStackTrace();
                return false;
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
                e.printStackTrace();
                return false;
            } finally {
                if (droidConfig != null) {
                    droidConfig.closeFile();
                }
            }

            TestLog.debug(SUITE_NAME + " Configuration loaded - Timeout: " + searchTimeout + 
                         ", MaxResults: " + maxResults);
            
            // Diagnostic logging for GSA initialization
            TestLog.debug(SUITE_NAME + " ========================================");
            TestLog.debug(SUITE_NAME + " Starting GSA initialization for search history retrieval");
            TestLog.debug(SUITE_NAME + " Timestamp: " + System.currentTimeMillis());
            
            // Get GlobalSearchManager instance
            TestLog.debug(SUITE_NAME + " [DIAG] Calling GlobalSearchManager.getInstance()...");
            long startTime = System.currentTimeMillis();
            
            gsManager = GlobalSearchManager.getInstance();
            
            long managerTime = System.currentTimeMillis() - startTime;
            TestLog.debug(SUITE_NAME + " [DIAG] GlobalSearchManager.getInstance() returned in " + managerTime + "ms");
            
            if (gsManager == null) {
                TestLog.debug(SUITE_NAME + " [DIAG] CRITICAL: GlobalSearchManager is null");
                TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchManager is null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " [DIAG] GlobalSearchManager instance obtained successfully");
            TestLog.debug(SUITE_NAME + " ========================================");
            
            // Wait for GSA context initialization
            TestLog.debug(SUITE_NAME + " [DIAG] Waiting for GSA task creation and context initialization...");
            
            long waitStart = System.currentTimeMillis();
            stall(5000); // Wait 5 seconds for GSA initialization
            long waitEnd = System.currentTimeMillis();
            
            TestLog.debug(SUITE_NAME + " [DIAG] Wait completed after " + (waitEnd - waitStart) + "ms");
            TestLog.debug(SUITE_NAME + " GSA initialization wait completed");
            
            // Verify GSA context is ready
            if (!verifyGSAContextInitialized()) {
                TestLog.debug(SUITE_NAME + " ========================================");
                TestLog.debug(SUITE_NAME + " CRITICAL: GSA Context not initialized after wait");
                TestLog.debug(SUITE_NAME + " g_gsa_context is still NULL after 5s wait + verification attempts");
                TestLog.debug(SUITE_NAME + " ========================================");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " GSA context verified and ready");
            TestLog.debug(SUITE_NAME + " init ends");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Verifies that GSA context is properly initialized by attempting to
     * retrieve search history. This ensures context is ready before proceeding.
     * 
     * @return true if context is initialized, false otherwise
     */
    private boolean verifyGSAContextInitialized() {
        TestLog.debug(SUITE_NAME + " [DIAG] ========================================");
        TestLog.debug(SUITE_NAME + " Starting GSA context verification (up to 10 attempts)...");
        TestLog.debug(SUITE_NAME + " [DIAG] Attempting to retrieve search history...");
        
        long verificationStart = System.currentTimeMillis();
        
        for (int attempt = 1; attempt <= GlobalSearchHistoryConstants.MAX_GSA_VERIFICATION_ATTEMPTS; attempt++) {
            try {
                SearchHistoryList historyList = gsManager.getSearchHistory();
                
                if (historyList != null) {
                    long verificationEnd = System.currentTimeMillis();
                    TestLog.debug(SUITE_NAME + "   [DIAG] Attempt " + attempt + ": SUCCESS");
                    TestLog.debug(SUITE_NAME + "   [DIAG] Search history retrieved successfully");
                    TestLog.debug(SUITE_NAME + "   [DIAG] Context verification completed in " + 
                                 (verificationEnd - verificationStart) + "ms");
                    TestLog.debug(SUITE_NAME + " [DIAG] ========================================");
                    return true;
                } else {
                    TestLog.debug(SUITE_NAME + "   [DIAG] Attempt " + attempt + ": historyList is null");
                }
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + "   [DIAG] Attempt " + attempt + ": Exception - " + e.getMessage());
            }
            
            // Wait 1 second before next attempt (except after last attempt)
            if (attempt < GlobalSearchHistoryConstants.MAX_GSA_VERIFICATION_ATTEMPTS) {
                stall(1000);
            }
        }
        
        long verificationEnd = System.currentTimeMillis();
        TestLog.debug(SUITE_NAME + "   [DIAG] All attempts failed after " + 
                     (verificationEnd - verificationStart) + "ms total");
        TestLog.debug(SUITE_NAME + "   FAILED: All 10 verification attempts failed");
        TestLog.debug(SUITE_NAME + "   GSA context initialization did not complete in time");
        TestLog.debug(SUITE_NAME + " [DIAG] ========================================");
        return false;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");
        
        try {
            // Retrieve search history from GlobalSearchManager
            TestLog.debug(SUITE_NAME + " ========================================");
            TestLog.debug(SUITE_NAME + " Retrieving search history from GlobalSearchManager...");
            
            SearchHistoryList searchHistoryList = gsManager.getSearchHistory();
            
            if (searchHistoryList != null) {
                historyCount = searchHistoryList.size();
                TestLog.debug(SUITE_NAME + " Search history retrieved successfully");
                TestLog.debug(SUITE_NAME + " Total search history items: " + historyCount);
                
                // Print summary statistics
                GlobalSearchHistoryHelper.printSearchHistorySummary(historyCount, maxResults, true);
                
                // Verify search history is empty on first launch
                if (GlobalSearchHistoryHelper.validateFirstLaunchHistory(historyCount)) {
                    TestLog.debug(SUITE_NAME + " ========================================");
                    TestLog.debug(SUITE_NAME + " VERIFICATION: Search history is EMPTY (count=0)");
                    TestLog.debug(SUITE_NAME + " EXPECTED: Empty search history on first time launch");
                    TestLog.debug(SUITE_NAME + " ACTUAL: Empty search history (count=0)");
                    TestLog.debug(SUITE_NAME + " TEST RESULT: PASS");
                    TestLog.debug(SUITE_NAME + " ========================================");
                    
                    verificationReason = "Search history is empty as expected on first time launch";
                    testPassed = true;
                    
                    TestLog.debug(SUITE_NAME + " PASSED: Search history verification successful");
                    setResult(PASS);
                } else {
                    // Search history is not empty (unexpected on first launch)
                    TestLog.debug(SUITE_NAME + " ========================================");
                    TestLog.debug(SUITE_NAME + " VERIFICATION: Search history is NOT EMPTY");
                    TestLog.debug(SUITE_NAME + " EXPECTED: Empty search history on first time launch (count=0)");
                    TestLog.debug(SUITE_NAME + " ACTUAL: " + historyCount + " items found in search history");
                    
                    // Log details of found history items (up to max to avoid spam)
                    int logLimit = Math.min(searchHistoryList.size(), GlobalSearchHistoryConstants.MAX_LOG_HISTORY_ITEMS);
                    for (int i = 0; i < logLimit; i++) {
                        try {
                            Object historyItem = searchHistoryList.elementAt(i);
                            if (historyItem != null) {
                                GlobalSearchHistoryHelper.printSearchHistoryItem(i, historyItem);
                            }
                        } catch (Exception e) {
                            TestLog.debug(SUITE_NAME + "   Item " + i + ": Error retrieving details - " + e.getMessage());
                        }
                    }
                    
                    if (searchHistoryList.size() > logLimit) {
                        TestLog.debug(SUITE_NAME + "   ... and " + (searchHistoryList.size() - logLimit) + 
                                     " more items");
                    }
                    
                    TestLog.debug(SUITE_NAME + " NOTE: Search history should be empty on first time launch");
                    TestLog.debug(SUITE_NAME + " Possible causes:");
                    TestLog.debug(SUITE_NAME + "   1) Device was previously used (history not cleared)");
                    TestLog.debug(SUITE_NAME + "   2) Factory reset did not clear search history");
                    TestLog.debug(SUITE_NAME + "   3) Test is being run on non-first-launch scenario");
                    TestLog.debug(SUITE_NAME + "   4) Search history database is not properly reset");
                    TestLog.debug(SUITE_NAME + " TEST RESULT: FAIL");
                    TestLog.debug(SUITE_NAME + " ========================================");
                    
                    verificationReason = "Search history is NOT empty (expected empty on first launch). " +
                                       "Found " + historyCount + " items instead of 0";
                    testPassed = false;
                    
                    GlobalSearchHistoryHelper.printSearchHistoryErrorStatus(
                        GlobalSearchHistoryConstants.ERROR_HISTORY_NOT_EMPTY);
                    
                    TestLog.debug(SUITE_NAME + " FAILED: Search history verification failed");
                    setResult(FAIL);
                }
            } else {
                // Cannot retrieve search history
                TestLog.debug(SUITE_NAME + " ERROR: Failed to retrieve search history from GlobalSearchManager");
                TestLog.debug(SUITE_NAME + " SearchHistoryList is null");
                
                verificationReason = "Failed to retrieve search history - SearchHistoryList is null";
                testPassed = false;
                
                GlobalSearchHistoryHelper.printSearchHistoryErrorStatus(
                    GlobalSearchHistoryConstants.ERROR_HISTORY_NULL);
                
                TestLog.debug(SUITE_NAME + " FAILED: Could not retrieve search history");
                setResult(FAIL);
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while retrieving search history:");
            TestLog.debug(SUITE_NAME + "   - Error code: " + e.getMessageId());
            TestLog.debug(SUITE_NAME + "   - Error message: " + e.getMessage());
            
            verificationReason = "GlobalSearchException while retrieving search history (error=" + 
                               e.getMessageId() + ")";
            testPassed = false;
            
            GlobalSearchHistoryHelper.printSearchHistoryErrorStatus(
                GlobalSearchHistoryConstants.ERROR_HISTORY_RETRIEVAL);
            
            TestLog.debug(SUITE_NAME + " FAILED: Exception during search history retrieval");
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception while retrieving search history:");
            TestLog.debug(SUITE_NAME + "   - Exception type: " + e.getClass().getName());
            TestLog.debug(SUITE_NAME + "   - Exception message: " + e.getMessage());
            
            verificationReason = "Exception during search history retrieval: " + e.getMessage();
            testPassed = false;
            
            TestLog.debug(SUITE_NAME + " FAILED: Exception during execution");
            setResult(FAIL);
        }
        
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        
        gsManager = null;
        droidConfig = null;
        
        TestLog.debug(SUITE_NAME + " Cleanup Summary:");
        TestLog.debug(SUITE_NAME + "   - Test passed: " + testPassed);
        TestLog.debug(SUITE_NAME + "   - History count: " + historyCount);
        TestLog.debug(SUITE_NAME + "   - Reason: " + verificationReason);
        
        TestLog.debug(SUITE_NAME + " unInit ends");
    }
}
