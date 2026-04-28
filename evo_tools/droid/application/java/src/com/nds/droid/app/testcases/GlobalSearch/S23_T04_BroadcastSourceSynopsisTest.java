/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  S23_T04_BroadcastSourceSynopsisTest.java
 *  Description         :  L3 Test for Global Search by Synopsis from BROADCAST source with result validation
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearch;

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
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * Test Case S23_T04: Broadcast Source Synopsis Search Test
 * 
 * Test Steps:
 * 1) Set search filters for BROADCAST source with synopsis search
 * 2) Start global search with broadcast synopsis keyword search string
 * 3) Wait for search complete notification
 * 4) If search completed, retrieve first page of results
 * 5) Validate that all results are from BROADCAST source
 * 6) Pass if results match expected source type
 */
public class S23_T04_BroadcastSourceSynopsisTest extends TestCase implements GlobalSearchListener {

    private static final String SUITE_NAME = "S23_T04_BroadcastSourceSynopsisTest";
    
    private GlobalSearchFilter gsFilter = null;
    private SortCriteria sortCriteria = null;
    private GlobalSearchProvider gsProvider = null;
    private GlobalSearchManager gsManager = null;
    private GlobalSearchResultList gsResultList = null;
    
    private String searchString;
    private int source;
    private int searchTimeout;
    private int maxResults;
    private int pageSize;
    
    private boolean testPassed = false;
    private boolean retrievalInitiated = false;
    private boolean resultsValidated = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        
        try {
            // Read configuration from droid.cfg
            DroidConfig droidConfig = new DroidConfig();
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Failed to open droid.cfg");
                return false;
            }
            
            try {
                searchString = droidConfig.getString("GLOBAL_SEARCH_BROADCAST_SYNOPSIS", "SEARCH_STRING");
                source = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_SYNOPSIS", "SEARCH_SOURCE");
                searchTimeout = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_SYNOPSIS", "SEARCH_TIMEOUT");
                maxResults = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_SYNOPSIS", "SEARCH_MAX_RESULTS");
                pageSize = droidConfig.getInteger("GLOBAL_SEARCH_BROADCAST_SYNOPSIS", "SEARCH_PAGE_SIZE");
            } finally {
                droidConfig.closeFile();
            }
            
            TestLog.debug(SUITE_NAME + " Configuration loaded - SearchString: " + searchString + 
                         ", Source: " + source + ", Timeout: " + searchTimeout + 
                         ", MaxResults: " + maxResults + ", PageSize: " + pageSize);
            
            // Get GlobalSearchManager instance
            gsManager = GlobalSearchManager.getInstance();
            stall(GlobalSearchConstants.SEARCH_INITIALIZATION_WAIT); // Allow GSA context initialization
            TestLog.debug(SUITE_NAME + " GlobalSearchManager obtained, waiting for GSA initialization...");
            
            try {
                gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + " Exception while creating GlobalSearchFilter: " + e.getMessage());
                return false;
            }

            if (gsFilter == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: Failed to create GlobalSearchFilter");
                return false;
            }
            TestLog.debug(SUITE_NAME + " GlobalSearchFilter created successfully");
            
            // Set search filter parameters
            gsFilter.setMaxResults(maxResults);
            gsFilter.setSearchField(GlobalSearchConstants.SEARCH_FIELD_SYNOPSIS);
            gsFilter.setSearchLanguage(GlobalSearchConstants.SEARCH_LANGUAGE_ENGLISH);
            gsFilter.setSource(source);
            gsFilter.setTimeLimit(searchTimeout);
                       
            // Set search string - this is REQUIRED
            if (searchString == null || searchString.length() == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Search string is null or empty");
                return false;
            }
            
            try {
                gsFilter.setSearchString(searchString);
                TestLog.debug(SUITE_NAME + " Search string set successfully: " + searchString);
            } catch (IllegalArgumentException e) {
                TestLog.debug(SUITE_NAME + " ERROR: IllegalArgumentException while setSearchString(): " + e.getMessage());
                return false;
            }
            
            // Configure sort criteria
            sortCriteria = new SortCriteria();
            sortCriteria.setOrder(GlobalSearchConstants.SEARCH_SORT_ORDER_ASCENDING);
            sortCriteria.setType(GlobalSearchConstants.SEARCH_SORT_TYPE_TITLE);
            
            // Get GlobalSearchProvider
            gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
            
            if (gsProvider == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchProvider is null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " GlobalSearchProvider obtained successfully");
            TestLog.debug(SUITE_NAME + " Starting search for BROADCAST source with synopsis keyword: " + searchString);
            
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Configuration error: " + e.getMessage());
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
        
        // Start the search
        try {
            gsProvider.startSearch();
            TestLog.debug(SUITE_NAME + " Global Search started");
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while starting search: " + e.getMessageId());
            return false;
        }
        
        // Wait for search to complete and results to be retrieved
        stall(searchTimeout + GlobalSearchConstants.SEARCH_RETRIEVAL_BUFFER_STALL_TIME);
        
        TestLog.debug(SUITE_NAME + " init ends");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");
        
        if (resultsValidated && testPassed) {
            TestLog.debug(SUITE_NAME + " PASSED: Broadcast source synopsis search validated successfully");
            setResult(PASS);
        } else if (resultsValidated && !testPassed) {
            TestLog.debug(SUITE_NAME + " FAILED: Result validation failed - source mismatch detected");
            setResult(FAIL);
        } else {
            TestLog.debug(SUITE_NAME + " FAILED: Results were not validated");
            setResult(FAIL);
        }
        
        // Cleanup: dispose search session
        if (gsProvider != null) {
            try {
                gsProvider.dispose();
                stall(GlobalSearchConstants.SEARCH_CLEANUP_STALL_TIME);
                TestLog.debug(SUITE_NAME + " GlobalSearchProvider disposed");
            } catch (GlobalSearchException e) {
                TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing: " + e.getMessageId());
            }
        }
        
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        gsFilter = null;
        sortCriteria = null;
        gsProvider = null;
        gsManager = null;
        gsResultList = null;
        TestLog.debug(SUITE_NAME + " unInit ends");
    }

    // GlobalSearchListener callback methods
    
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
                // COMPLETED can be notified more than once; guard to avoid duplicate retrievePage requests.
                if (!retrievalInitiated) {
                    retrieveFirstPage(globalSearchProvider);
                }
                break;
            default:
                TestLog.debug(SUITE_NAME + " Unknown search status: " + status);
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
                // Final "no results" handling is done in onGlobalSearchRetrieval callback.
                TestLog.debug(SUITE_NAME + " No results currently reported by provider; waiting for completion callbacks");
                stall(0);
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while retrieving page: " + e.getMessageId());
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
                    }
                }
                
                resultsValidated = true;
                TestLog.debug(SUITE_NAME + " Result validation completed - Passed: " + testPassed);
            } else {
                TestLog.debug(SUITE_NAME + " No results in result list");
                // Retrieval callback was received, so validation completed with a FAIL outcome.
                resultsValidated = true;
                testPassed = false;
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while getting results: " + e.getMessageId());
            resultsValidated = false;
            testPassed = false;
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
        stall(0);
    }

    public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchExpand callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStop callback - status: " + status);
    }
}
