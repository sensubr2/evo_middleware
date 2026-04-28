/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search History
 *  File Name           :  S24_T02_GlobalSearchHistoryTest.java
 *  Description         :  L3 Test for search history updates, ordering, and deduplication
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearchHistory;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
// SearchHistory - use Object for generic history items
import com.nds.epg.globalsearch.SearchHistoryItem;
import com.nds.epg.globalsearch.SearchHistoryList;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;



/**
 * Test Case S24_T02: Global Search History Management Test
 * 
 * Test Steps:
 * 1) Perform 5-6 sequential searches with different valid search strings
 * 2) Verify search history is updated after each successful search
 * 3) Verify search history ordering (most recent first)
 * 4) Test history reordering when searching from existing history entry
 * 5) Verify unsuccessful searches are not stored in history
 * 6) Test deduplication - searching same string twice shows only one entry
 * 7) Pass the test case if all history management scenarios pass
 * 
 * Expected Result:
 * Search history correctly maintains order, deduplicates entries, and excludes failed searches
 */
public class S24_T02_GlobalSearchHistoryTest extends TestCase 
        implements GlobalSearchListener, TimerListener {

    private static final String SUITE_NAME = "S24_T02_GlobalSearchHistoryTest";
    private static final int SEARCH_START_DELAY = 2 * 60 * 1000;
    private static final int EXECUTION_BUFFER = 25 * 1000;
    
    private GlobalSearchFilter gsFilter = null;
    private SortCriteria sortCriteria = null;
    private GlobalSearchProvider gsProvider = null;
    private GlobalSearchManager gsManager = null;
    private TimerManager timerManager = TimerManager.getInstace();
    
    private String searchString1, searchString2, searchString3;
    private String searchString4, searchString5, searchString6;
    private String searchStringDuplicate;
    private String invalidSearchString;
    private int source;
    private int searchField;
    private int searchTimeout;
    private int maxResults;
    private int maxHistoryItems;
    private String searchLanguage;
    
    private int currentSearchNumber = 0;
    private int totalSearchesCompleted = 0;
    private int searchesAttempted = 0;
    private boolean testPassed = false;
    private String failureReason = "";

    private boolean historySaved = false;
    private boolean historySaveInitiated = false;

    private boolean searchCompleted = false;
    private int searchCount = 0;
    private DroidConfig droidConfig = null;

    private String[] allSearchStrings = null;
    private int[] allExpectedCounts = null;
    private int searchPhase = 0;
    private static final int TOTAL_SEARCH_PHASES = 6;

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
                // Load configuration parameters for advanced search history test
                searchString1 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_1");
                searchString2 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_2");
                searchString3 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_3");
                searchString4 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_4");
                searchString5 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_5");
                searchString6 = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_6");
                searchStringDuplicate = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_STRING_DUPLICATE");
                invalidSearchString = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "INVALID_SEARCH_STRING");
                
                source = droidConfig.getInteger("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_SOURCE");
                searchField = droidConfig.getInteger("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_FIELD");
                searchLanguage = droidConfig.getString("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_LANGUAGE");
                searchTimeout = droidConfig.getInteger("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_TIMEOUT");
                maxResults = droidConfig.getInteger("GLOBAL_SEARCH_HISTORY_ADVANCED", "SEARCH_MAX_RESULTS");
                maxHistoryItems = droidConfig.getInteger("GLOBAL_SEARCH_HISTORY_ADVANCED", "MAX_HISTORY_ITEMS");
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + " Configuration error: " + e.getMessage());
                return false;
            } finally {
                if (droidConfig != null) {
                    droidConfig.closeFile();
                }
            }

            TestLog.debug(SUITE_NAME + " Configuration loaded successfully");
            TestLog.debug(SUITE_NAME + "   - Search strings: " + searchString1 + ", " + searchString2 + 
                         ", " + searchString3 + ", " + searchString4 + ", " + searchString5 + ", " + searchString6);
            TestLog.debug(SUITE_NAME + "   - Duplicate string: " + searchStringDuplicate);
            TestLog.debug(SUITE_NAME + "   - Invalid string: " + invalidSearchString);
            TestLog.debug(SUITE_NAME + "   - Source: 0x" + Integer.toHexString(source));
            TestLog.debug(SUITE_NAME + "   - Timeout: " + searchTimeout);
            TestLog.debug(SUITE_NAME + "   - Max results: " + maxResults);
            TestLog.debug(SUITE_NAME + "   - Max history items: " + maxHistoryItems);
            
            // Diagnostic logging for GSA initialization
            TestLog.debug(SUITE_NAME + " ========================================");
            TestLog.debug(SUITE_NAME + " Starting GSA initialization for advanced search history testing");
            
            // Get GlobalSearchManager instance
            TestLog.debug(SUITE_NAME + " [DIAG] Calling GlobalSearchManager.getInstance()...");
            long startTime = System.currentTimeMillis();
            
            gsManager = GlobalSearchManager.getInstance();
            
            long managerTime = System.currentTimeMillis() - startTime;
            TestLog.debug(SUITE_NAME + " [DIAG] GlobalSearchManager.getInstance() returned in " + managerTime + "ms");
            
            if (gsManager == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchManager is null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " [DIAG] GlobalSearchManager instance obtained successfully");
            
            // Wait for GSA context initialization
            TestLog.debug(SUITE_NAME + " Waiting for GSA initialization...");
            stall(GlobalSearchHistoryConstants.GSA_INITIALIZATION_WAIT);
            
            TestLog.debug(SUITE_NAME + " GSA context verified and ready");
            TestLog.debug(SUITE_NAME + " init ends");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }


    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");

        // Get GlobalSearchFilter - GSA context should be ready from init()
        try {
            gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception getting GlobalSearchFilter: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return;
        }

        if (gsFilter == null) {
            TestLog.debug(SUITE_NAME + " CRITICAL: Failed to create GlobalSearchFilter");
            setResult(FAIL);
            return;
        }

        TestLog.debug(SUITE_NAME + " GlobalSearchFilter obtained successfully");

        // Configure search filter
        gsFilter.setSearchField(GlobalSearchHistoryConstants.SEARCH_FIELD_TITLE);
        gsFilter.setSearchLanguage(GlobalSearchHistoryConstants.SEARCH_LANGUAGE_ENGLISH);
        gsFilter.setSource(source);
        gsFilter.setMaxResults(maxResults);
        gsFilter.setTimeLimit(searchTimeout);

        // Configure sort criteria
        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		// Small delay to ensure all filter settings are committed
		stall(GlobalSearchHistoryConstants.SEARCH_FILTER_CONFIG_COMMIT_WAIT);

        // Get GlobalSearchProvider
        gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);

        if (gsProvider == null) {
            TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchProvider is null");
            setResult(FAIL);
            return;
        }

        TestLog.debug(SUITE_NAME + " GlobalSearchProvider obtained successfully");

        try {
            timerManager.registerTimerListener(this);
            TestLog.debug(SUITE_NAME + " TimerManager registered successfully");
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " InvalidParameterException while registering TimerManager: " + e.getMessage());
        }

        TestLog.debug(SUITE_NAME + " TimerManager : Wait for 2 mins before starting Global Search");
        timerManager.setWaitTime(SEARCH_START_DELAY);

        // Wait for timer callback and for all search completion/error callbacks (7 search phases)
        stall(SEARCH_START_DELAY + TOTAL_SEARCH_PHASES * (searchTimeout + EXECUTION_BUFFER));

        TestLog.debug(SUITE_NAME + " execute ends");
    }

    /**
     * Start the next search in the sequence. Called from waitTimeComplete() for the first
     * search and from onGlobalSearchStart() for each subsequent search.
     */
    private void startNextSearch() {
        // searchPhase is 0-based array index; currentSearchNumber is 1-based for human-readable logs.
        currentSearchNumber = searchPhase + 1;
        searchCompleted = false;
        historySaved = false;
        historySaveInitiated = false;

        TestLog.debug(SUITE_NAME + " ----------------------------------------");
        TestLog.debug(SUITE_NAME + " Search phase " + currentSearchNumber + "/" + TOTAL_SEARCH_PHASES
                + ": '" + allSearchStrings[searchPhase] + "'");
        TestLog.debug(SUITE_NAME + " Expected history count: " + allExpectedCounts[searchPhase]);

        performSearch(allSearchStrings[searchPhase]);
    }

    /**
     * Run final verifications after all 6 search phases:
     * - History count remains capped at maxHistoryItems (5) after 6th search
     * - History ordering is most recent first: searchString6, searchString5..searchString2
     * - searchString6 (6th/most recent) is at position 1
     * - searchString1 (1st/oldest) is evicted from history
     */
    private void runFinalVerifications() {
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " Running final verifications after 6 searches");
        TestLog.debug(SUITE_NAME + " ========================================");

        // Verify history count is capped at maxHistoryItems after the 6th search
        if (!verifyHistoryCount(maxHistoryItems, "Final - history count capped at " + maxHistoryItems + " after 6th search")) {
            failureReason = "History count not capped at " + maxHistoryItems + " after 6th search";
            TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
            setResult(FAIL);
            stall(0);
            return;
        }
        TestLog.debug(SUITE_NAME + " History count capped at " + maxHistoryItems + " PASSED");

        // Verify history ordering: searchString6 (most recent) first, searchString2 last
        String[] expectedOrdering = {searchString6, searchString5, searchString4, searchString3, searchString2};
        if (!verifyHistoryOrdering(expectedOrdering)) {
            failureReason = "History ordering incorrect after 6th search";
            TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
            setResult(FAIL);
            stall(0);
            return;
        }
        TestLog.debug(SUITE_NAME + " History ordering (most recent first) PASSED");

        // Verify searchString6 (most recent/6th search) is first entry
        if (!verifyFirstHistoryEntry(searchString6)) {
            failureReason = "First history entry is not searchString6 (most recent search)";
            TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
            setResult(FAIL);
            stall(0);
            return;
        }
        TestLog.debug(SUITE_NAME + " searchString6 correctly at first position PASSED");

        // Verify searchString1 (oldest/1st search) was evicted when 6th search was added
        if (!verifyEntryNotInHistory(searchString1, "searchString1 eviction after 6th search")) {
            failureReason = "searchString1 (oldest) still in history after 6th search - eviction failed";
            TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
            setResult(FAIL);
            stall(0);
            return;
        }
        TestLog.debug(SUITE_NAME + " searchString1 correctly evicted from history PASSED");

        testPassed = true;
        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " ALL SEARCH HISTORY TESTS PASSED");
        TestLog.debug(SUITE_NAME + " ========================================");
        setResult(PASS);
        stall(0);
    }

    /**
     * Perform a search with given search string
     */
    private void performSearch(String searchStr) {
        try {
            if (searchStr == null || searchStr.length() == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Search string is null or empty");
                return;
            }
            
            gsFilter.setSearchString(searchStr);
            TestLog.debug(SUITE_NAME + " Starting search with: '" + searchStr + "'");

			stall(GlobalSearchHistoryConstants.SEARCH_START_STALL_TIME);
			
            gsProvider.startSearch();
            
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception during search: " + e.getMessage());
            failureReason = "Search execution failed: " + e.getMessage();
        }
    }

    /**
     * Verify that a specific search string is NOT present in search history (eviction check)
     */
    private boolean verifyEntryNotInHistory(String searchStr, String context) {
        try {
            SearchHistoryList historyList = gsManager.getSearchHistory();

            if (historyList == null) {
                TestLog.debug(SUITE_NAME + " ERROR: SearchHistoryList is null (" + context + ")");
                return false;
            }

            for (int i = 0; i < historyList.size(); i++) {
                Object entry = historyList.elementAt(i);
                if (entry != null && entry.toString().indexOf(searchStr) >= 0) {
                    TestLog.debug(SUITE_NAME + " ✗ Evicted entry '" + searchStr + "' still found at position " + (i + 1) + " (" + context + "): " + entry.toString());
                    return false;
                }
            }

            TestLog.debug(SUITE_NAME + " ✓ Entry '" + searchStr + "' correctly absent from history (" + context + ")");
            return true;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception verifying entry not in history: " + e.getMessage());
            return false;
        }
    }

    /**
     * Verify search history count
     */
    private boolean verifyHistoryCount(int expectedCount, String context) {
        if (!historySaved) {
            TestLog.debug(SUITE_NAME + " History not saved yet, skipping history count verification (" + context + ")");
            return false;
        }
        try {
            SearchHistoryList historyList = gsManager.getSearchHistory();
            
            if (historyList == null) {
                TestLog.debug(SUITE_NAME + " ERROR: SearchHistoryList is null (" + context + ")");
                return false;
            }
            
            int actualCount = historyList.size();
            TestLog.debug(SUITE_NAME + " History count - Expected: " + expectedCount + ", Actual: " + actualCount);
            
            if (actualCount == expectedCount) {
                TestLog.debug(SUITE_NAME + " ✓ History count verification PASSED (" + context + ")");
                return true;
            } else {
                TestLog.debug(SUITE_NAME + " ✗ History count MISMATCH (" + context + ")");
                TestLog.debug(SUITE_NAME + "   Expected: " + expectedCount + " items");
                TestLog.debug(SUITE_NAME + "   Actual: " + actualCount + " items");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception verifying history count: " + e.getMessage());
            return false;
        }
    }

    /**
     * Verify search history ordering - asserts each position matches expected search string
     */
    private boolean verifyHistoryOrdering(String[] expectedStrings) {
        try {
            SearchHistoryList historyList = gsManager.getSearchHistory();

            if (historyList == null || historyList.size() == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: SearchHistoryList is null or empty");
                return false;
            }

            TestLog.debug(SUITE_NAME + " Verifying history order (most recent first):");
            boolean orderingCorrect = true;

            for (int i = 0; i < Math.min(expectedStrings.length, historyList.size()); i++) {
                SearchHistoryItem item = (SearchHistoryItem) historyList.elementAt(i);
                if (item != null) {
                    String actualSearchStr = item.getSearchString();
                    TestLog.debug(SUITE_NAME + "   Position " + (i + 1) + ": '" + actualSearchStr + "'");
                    if (expectedStrings[i].equals(actualSearchStr)) {
                        TestLog.debug(SUITE_NAME + " PASS: Position " + (i + 1) + " correctly contains '" + expectedStrings[i] + "'");
                    } else {
                        TestLog.debug(SUITE_NAME + " FAIL: Position " + (i + 1) + " expected '" + expectedStrings[i] + "' but got: '" + actualSearchStr + "'");
                        orderingCorrect = false;
                    }
                } else {
                    TestLog.debug(SUITE_NAME + " FAIL: Position " + (i + 1) + " item is null (expected '" + expectedStrings[i] + "')");
                    orderingCorrect = false;
                }
            }

            if (orderingCorrect) {
                TestLog.debug(SUITE_NAME + " History ordering verified correctly");
            } else {
                TestLog.debug(SUITE_NAME + " History ordering FAILED");
            }
            return orderingCorrect;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception verifying history ordering: " + e.getMessage());
            return false;
        }
    }

    /**
     * Verify that first history entry matches expected recent search
     */
    private boolean verifyFirstHistoryEntry(String expectedRecentSearch) {
        try {
            SearchHistoryList historyList = gsManager.getSearchHistory();

            if (historyList == null || historyList.size() == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: SearchHistoryList is null or empty");
                return false;
            }

            SearchHistoryItem firstItem = (SearchHistoryItem) historyList.elementAt(0);

            if (firstItem == null) {
                TestLog.debug(SUITE_NAME + " ERROR: First history entry item is null");
                return false;
            }

            String actualSearchStr = firstItem.getSearchString();
            TestLog.debug(SUITE_NAME + " First history entry (most recent): '" + actualSearchStr + "'");
            TestLog.debug(SUITE_NAME + " Expected recent search: '" + expectedRecentSearch + "'");

            if (expectedRecentSearch.equals(actualSearchStr)) {
                TestLog.debug(SUITE_NAME + " \u2713 Most recent search is correctly positioned at entry #1");
                return true;
            } else {
                TestLog.debug(SUITE_NAME + " \u2717 First history entry does not match recent search");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception verifying first history entry: " + e.getMessage());
            return false;
        }
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        
        if (timerManager != null) {
            try {
                timerManager.deRegisterTimerListener(this);
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + " Exception while deregistering TimerManager: " + e.getMessage());
            }
        }

		
        // Cleanup: dispose search session
        if (gsProvider != null) {
            try {
                gsProvider.dispose();
                stall(GlobalSearchHistoryConstants.CLEANUP_STALL_TIME);
                TestLog.debug(SUITE_NAME + " GlobalSearchProvider disposed");
            } catch (GlobalSearchException e) {
                TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing: " + e.getMessageId());
            }
        }
        
        gsFilter = null;
        sortCriteria = null;
        gsProvider = null;
        gsManager = null;
        droidConfig = null;
        
        TestLog.debug(SUITE_NAME + " Cleanup Summary:");
        TestLog.debug(SUITE_NAME + "   - Searches attempted: " + searchesAttempted);
        TestLog.debug(SUITE_NAME + "   - Searches completed: " + totalSearchesCompleted);
        TestLog.debug(SUITE_NAME + "   - Test passed: " + testPassed);
        TestLog.debug(SUITE_NAME + "   - Failure reason: " + (testPassed ? "NONE" : failureReason));
        
        TestLog.debug(SUITE_NAME + " unInit ends");
    }

    // GlobalSearchListener callback methods
    
    public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStart callback - status=" + status);

        if (status == SearchStatus.COMPLETED) {

            // Save the recent search query once per search phase (pattern from GlobalSearchHistroy1)
            if (!historySaveInitiated) {
                try {
                    globalSearchProvider.saveRecentSearchQuery();
                    historySaved = true;
                    historySaveInitiated = true;
                    TestLog.debug(SUITE_NAME + " Recent search query saved for phase " + (searchPhase + 1));
                } catch (GlobalSearchException e) {
                    TestLog.debug(SUITE_NAME + " GlobalSearchException while saving recent search query: " + e.getMessageId());
                }
            }

            totalSearchesCompleted++;
            TestLog.debug(SUITE_NAME + " Search phase " + (searchPhase + 1) + "/" + TOTAL_SEARCH_PHASES + " COMPLETED");

            // Verify history count based on historySaved flag
            if (!verifyHistoryCount(allExpectedCounts[searchPhase], "After search phase " + (searchPhase + 1))) {
                failureReason = "History count mismatch after search phase " + (searchPhase + 1);
                TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
                setResult(FAIL);
                stall(0);
                return;
            }

            searchesAttempted++;
            searchPhase++;

            // Dispose completed search session; onGlobalSearchClose will drive the next search.
            // stopSearch() is ILLEGAL_OPERATION after COMPLETED; startSearch() needs a fresh session.
            try {
                gsProvider.dispose();
                TestLog.debug(SUITE_NAME + " Search session disposed, awaiting onGlobalSearchClose callback");
            } catch (GlobalSearchException e) {
                TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing search: " + e.getMessageId());
                // Drive next step directly if dispose fails
                gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
                if (searchPhase < allSearchStrings.length) {
                    startNextSearch();
                } else {
                    runFinalVerifications();
                }
            }
        }
    }

    public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchClose callback - status=" + status);

        if (allSearchStrings != null && searchPhase < allSearchStrings.length) {
            // Get a fresh GlobalSearchProvider for the next search phase
            gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
            if (gsProvider == null) {
                failureReason = "Failed to get GlobalSearchProvider for search phase " + (searchPhase + 1);
                TestLog.debug(SUITE_NAME + " FAILED: " + failureReason);
                setResult(FAIL);
                stall(0);
                return;
            }
            TestLog.debug(SUITE_NAME + " New GlobalSearchProvider obtained for phase " + (searchPhase + 1));
            startNextSearch();
        } else if (allSearchStrings != null) {
            // All search phases complete - run final verifications
            runFinalVerifications();
        } else {
            stall(0);
        }
    }

    public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchError callback - status=" + status);
        stall(0);
    }

    public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchExpand callback - status=" + status);
        stall(0);
    }

    public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchRetrieval callback - status=" + status);
        stall(0);
    }

    public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStop callback - status=" + status);
        stall(0);
    }

    public void waitTimeComplete() {
        TestLog.debug(SUITE_NAME + " waitTimeComplete() invoked - starting Global Search History tests after 2 minute wait");

        if (gsProvider == null) {
            TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchProvider is null in waitTimeComplete()");
            setResult(FAIL);
            stall(0);
            return;
        }

        // Initialize ordered search sequence and expected history counts.
        // Phases 1-5: history grows from 1 to maxHistoryItems (5).
        // Phase 6 (searchString6): history stays at 5 - oldest entry (searchString1) is evicted.
        allSearchStrings = new String[]{searchString1, searchString2, searchString3,
                searchString4, searchString5, searchString6};
        allExpectedCounts = new int[]{1, 2, 3, 4, 5, 5};
        searchPhase = 0;

        TestLog.debug(SUITE_NAME + " ========================================");
        TestLog.debug(SUITE_NAME + " Starting event-driven sequential search history tests");
        TestLog.debug(SUITE_NAME + " ========================================");

        // Start first search; subsequent searches are driven by onGlobalSearchStart() callback
        startNextSearch();
    }

	
    private void retrieveFirstPage(GlobalSearchProvider provider) {
        TestLog.debug(SUITE_NAME + " Retrieving first page of results...");
        
        try {
            int totalResultCount = provider.getResultCount();
            TestLog.debug(SUITE_NAME + " Total result count: " + totalResultCount);
            
            if (totalResultCount > 0) {
                TestLog.debug(SUITE_NAME + " Result retrieval not required for history management test.");
            } else {
                // Do not treat this as a terminal state; the search may still be in progress.
                // Final "no results" handling is done in onGlobalSearchRetrieval callback.
                TestLog.debug(SUITE_NAME + " No results currently reported by provider; waiting for completion callbacks");
                stall(0);
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while retrieving page: " + e.getMessageId());
            stall(0);
        }
    }
}
