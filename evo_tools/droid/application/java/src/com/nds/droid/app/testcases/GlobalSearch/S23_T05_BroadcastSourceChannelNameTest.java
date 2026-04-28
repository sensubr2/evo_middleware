/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  S23_T05_BroadcastSourceChannelNameTest.java
 *  Description         :  L3 Test for Global Search by Channel name from BROADCAST source with result validation
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.droid.DroidConfig;

import java.io.IOException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;


/**
 * S23_T05_BroadcastSourceChannelNameTest
 * 
 * Test case for Global Search functionality with broadcast source filtering by channel name.
 * This test allows a 2-minute delay before starting the search to allow the system to stabilize.
 * Uses TimerManager to implement delayed search initiation via waitTimeComplete() callback.
 */
public class S23_T05_BroadcastSourceChannelNameTest extends TestCase implements GlobalSearchListener, TimerListener {
    
    private static final String SUITE_NAME = "S23_T05_BroadcastSourceChannelNameTest";
    
    // Search configuration constants
    private static final int SEARCH_START_DELAY = 2 * 60 * 1000;  // 2 minutes
    private static final int EXECUTION_BUFFER = 10 * 1000;         // 10 seconds buffer
    
    // Search parameters
    private String searchString = "";
    private int source = 0;
    private int searchTimeout = 0;
    private int maxResults = 0;
    private int pageSize = 0;
    
    // Global Search components
    private GlobalSearchManager gsManager = null;
    private GlobalSearchFilter gsFilter = null;
    private GlobalSearchProvider gsProvider = null;
    private SortCriteria sortCriteria = null;
    
    // Timer management
    private TimerManager timerManager = TimerManager.getInstace();
    
    // Test state tracking
    private boolean testPassed = false;
    private boolean retrievalInitiated = false;
    private boolean resultsValidated = false;
    private GlobalSearchResultList gsResultList = null;
	
	DroidConfig droidConfig = null;
    
    public S23_T05_BroadcastSourceChannelNameTest() {
        super();
    }
    
    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init - Global Search Broadcast Channel Name Test");
        
        try {
            // Load test configuration
            droidConfig = new DroidConfig();
            int status = droidConfig.openDroidCfgFile();			
            if (status != 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Failed to open droid.cfg");
                return false;
            }
            
            // Load parameters from configuration
            searchString = droidConfig.getString("GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME", "SEARCH_STRING");
            source = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME", "SEARCH_SOURCE");
            searchTimeout = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME", "SEARCH_TIMEOUT");
            maxResults = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME", "SEARCH_MAX_RESULTS");
            pageSize = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME", "SEARCH_PAGE_SIZE");
            
            TestLog.debug(SUITE_NAME + " Loaded configuration: searchString=" + searchString + ", source=" + source + ", timeout=" + searchTimeout);
            
            // Get GlobalSearchManager instance
            gsManager = GlobalSearchManager.getInstance();
            if (gsManager == null) {
                TestLog.debug(SUITE_NAME + " ERROR: Failed to get GlobalSearchManager");
                return false;
            }
            
            // Wait for manager initialization
            stall(GlobalSearchConstants.SEARCH_MANAGER_INITIALIZATION_WAIT);
            
            return true;
            
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in init: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute - setting up search");
        
        try {
            // Create and configure GlobalSearchFilter
            gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
            if (gsFilter == null) {
                TestLog.debug(SUITE_NAME + " ERROR: Unable to get GlobalSearchFilter on first attempt");
                setResult(FAIL);
                return;
            }

			} catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception getting GlobalSearchFilter: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return;
			}
		    
            gsFilter.setMaxResults(maxResults);
		    
            gsFilter.setSearchField(1);
		    
            gsFilter.setSearchLanguage(GlobalSearchConstants.SEARCH_LANGUAGE_ENGLISH);
		    
            gsFilter.setSource(source);
		    			
            gsFilter.setTimeLimit(searchTimeout);
		    			
            gsFilter.setSearchString(searchString);

		    				
            // Create and configure sort criteria
            sortCriteria = new SortCriteria();
            sortCriteria.setOrder(GlobalSearchConstants.SEARCH_SORT_ORDER_ASCENDING);
            sortCriteria.setType(GlobalSearchConstants.SEARCH_SORT_TYPE_TITLE);
            TestLog.debug(SUITE_NAME + " Sort criteria configured");
            
            // Small delay to ensure all filter settings are committed
            stall(GlobalSearchConstants.SEARCH_FILTER_CONFIG_COMMIT_WAIT);			
			
			try {

            // Get GlobalSearchProvider
            gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
            if (gsProvider == null) {
                TestLog.debug(SUITE_NAME + " ERROR: Unable to get GlobalSearchProvider");
                setResult(FAIL);
                return;
            }

            // Register with TimerManager for delayed search
            timerManager.registerTimerListener(this);
            timerManager.setWaitTime(SEARCH_START_DELAY);
			
            // Calculate total stall time: delay + search timeout + buffer
            int totalStallTime = SEARCH_START_DELAY + searchTimeout + EXECUTION_BUFFER;
            TestLog.debug(SUITE_NAME + " Configured search with " + SEARCH_START_DELAY + "ms delay, will wait total " + totalStallTime + "ms");
            stall(totalStallTime);
            
        } catch (NullPointerException e) {
            TestLog.debug(SUITE_NAME + " NullPointerException in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return;
        }

        // Evaluate test result after all callbacks and stalls complete
        if (resultsValidated && testPassed) {
            TestLog.debug(SUITE_NAME + " PASSED: Channel name broadcast search validated successfully");
            setResult(PASS);
        } else if (resultsValidated && !testPassed) {
            TestLog.debug(SUITE_NAME + " FAILED: Result validation failed - source mismatch or no results");
            setResult(FAIL);
        } else {
            TestLog.debug(SUITE_NAME + " FAILED: Results were not validated within the time limit");
            setResult(FAIL);
        }
    }

    public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStart callback - status: " + status);

        switch (status) {
            case SearchStatus.INITIATED:
                TestLog.debug(SUITE_NAME + " Search INITIATED");
                break;
            case SearchStatus.IN_PROGRESS:
                TestLog.debug(SUITE_NAME + " Search IN_PROGRESS");
                break;
            case SearchStatus.COMPLETED:
                TestLog.debug(SUITE_NAME + " Search COMPLETED");
                if (!retrievalInitiated) {
                    retrieveFirstPage(globalSearchProvider);
                }
                break;
            default:
                TestLog.debug(SUITE_NAME + " Search status: " + status);
                break;
        }
    }

    private void retrieveFirstPage(GlobalSearchProvider provider) {
        TestLog.debug(SUITE_NAME + " Retrieving first page of results...");

        try {
            int totalResultCount = provider.getResultCount();
            TestLog.debug(SUITE_NAME + " Total result count: " + totalResultCount);

            if (totalResultCount > 0) {
                RetrievalConfig retrievalConfig = new RetrievalConfig();
                retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
                retrievalConfig.setSize(pageSize);

                provider.retrievePage(retrievalConfig);
                retrievalInitiated = true;
                TestLog.debug(SUITE_NAME + " Page retrieval initiated");
                stall(GlobalSearchConstants.SEARCH_PAGE_RETRIEVE_STALL_TIME);
            } else {
                // Do not treat this as a terminal state; the search may still be in progress.
                TestLog.debug(SUITE_NAME + " No results currently reported by provider; waiting for completion callbacks");
                stall(0);
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while retrieving page: " + e.getMessageId());
            e.printStackTrace();
            stall(0);
        }
    }

    public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchRetrieval callback - status: " + status);

        try {
            gsResultList = globalSearchProvider.getSearchResultList();

            if (gsResultList != null && gsResultList.size() > 0) {
                TestLog.debug(SUITE_NAME + " Retrieved " + gsResultList.size() + " results");

                // Validate that all results are from BROADCAST source
                testPassed = true;
                for (int i = 0; i < gsResultList.size(); i++) {
                    SearchResultItem resultItem = (SearchResultItem) gsResultList.elementAt(i);

                    if (resultItem != null && resultItem.getContent() != null) {
                        int resultSource = resultItem.getContent().getSource();
                        TestLog.debug(SUITE_NAME + " Result " + i + " source: " + resultSource);

                        if (!GlobalSearchHelper.isSourceAndResultSame(source, resultSource)) {
                            TestLog.debug(SUITE_NAME + " Source mismatch at result " + i +
                                         " - Expected: " + source + ", Got: " + resultSource);
                            testPassed = false;
                            break;
                        }

                        // Print result details
                        GlobalSearchHelper.printGlobalSearchResult(resultItem);
                    } else {
                        TestLog.debug(SUITE_NAME + " NULL SearchResultItem at index " + i);
                        testPassed = false;
                        break;
                    }
                }

                resultsValidated = true;
                TestLog.debug(SUITE_NAME + " Result validation completed - Passed: " + testPassed);
            } else {
                TestLog.debug(SUITE_NAME + " No results in result list");
                // Retrieval callback was received, so validation completed with a FAIL outcome.
                resultsValidated = true;
                testPassed = false; // No results is a failure for channel name search
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while getting results: " + e.getMessageId());
            e.printStackTrace();
            resultsValidated = false;
            testPassed = false;
        }

        stall(0);
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit - cleanup");
        
        if (timerManager != null) {
            timerManager.deRegisterTimerListener(this);
        }
        
        try {
            if (gsProvider != null) {
                gsProvider.dispose();
                stall(GlobalSearchConstants.SEARCH_CLEANUP_STALL_TIME);
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception during cleanup: " + e.getMessage());
            e.printStackTrace();
        }
        
        gsProvider = null;
        gsFilter = null;
        gsManager = null;
        gsResultList = null;
        sortCriteria = null;
    }

    public void waitTimeComplete() {
        TestLog.debug(SUITE_NAME + " waitTimeComplete callback - starting search after delay");
        
        if (gsProvider != null) {
            TestLog.debug(SUITE_NAME + " Starting search with searchString: " + searchString 
                + ", searchField: CHANNEL_NAME, language: eng, maxResults: " + maxResults);
            try {
                gsProvider.startSearch();
            } catch (GlobalSearchException e) {
                TestLog.debug(SUITE_NAME + " GlobalSearchException in waitTimeComplete: " + e.getMessageId());
                e.printStackTrace();
                setResult(FAIL);
            }
        } else {
            TestLog.debug(SUITE_NAME + " ERROR: gsProvider is null in waitTimeComplete");
            setResult(FAIL);
        }
        
        stall(0);
    }

    public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchClose callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchError callback - status: " + status);
        GlobalSearchHelper.printGlobalSearchErrorStatus(status);
        TestLog.debug(SUITE_NAME + " FAILED: Search error occurred");
        testPassed = false;
        setResult(FAIL);
        stall(0);
    }

    public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchExpand callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStop callback - status: " + status);
        
        try {
            globalSearchProvider.dispose();
            stall(GlobalSearchConstants.SEARCH_CLEANUP_STALL_TIME);
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing in onStop: " + e.getMessageId());
            e.printStackTrace();
        }
    }
}
