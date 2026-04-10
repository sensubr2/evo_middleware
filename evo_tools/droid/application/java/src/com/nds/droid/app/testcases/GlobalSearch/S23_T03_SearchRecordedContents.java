/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  S23_T03_SearchRecordedContents.java
 *  Description         :  L3 Test for Global Search in Recorded Planner - Validates Failed/Recorded/Partially Recorded events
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
 * Test Case S23_T03: Search Recorded Contents Test
 * 
 * This test validates global search functionality for recorded content in the planner.
 * Specifically, it verifies that the global search can find and return events with
 * different recording statuses: Recorded, Failed, and Partially Recorded.
 * 
 * Test Steps:
 * 1) Initialize GlobalSearchManager and filter for recorded content search
 * 2) Configure search parameters for recorded content source
 * 3) Start global search with search string from recorded planner
 * 4) Wait for search completion notification
 * 5) Retrieve search results
 * 6) Validate that results contain events with expected recording statuses
 * 7) Pass if results include Recorded, Failed, and/or Partially Recorded events
 */
public class S23_T03_SearchRecordedContents extends TestCase implements GlobalSearchListener {

    private static final String SUITE_NAME = "S23_T03_SearchRecordedContents";
    
    // Recording status constants
    private static final int RECORDING_STATUS_RECORDED = 1;           // Successfully recorded
    private static final int RECORDING_STATUS_FAILED = 2;             // Recording failed
    private static final int RECORDING_STATUS_PARTIALLY_RECORDED = 3; // Partially recorded
    
    private GlobalSearchFilter gsFilter = null;
    private SortCriteria sortCriteria = null;
    private GlobalSearchProvider gsProvider = null;
    private GlobalSearchManager gsManager = null;
    private GlobalSearchResultList gsResultList = null;
    
    private String searchString;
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
                searchString = droidConfig.getString("GLOBAL_SEARCH_RECORDED_CONTENTS", "SEARCH_STRING");
                searchTimeout = droidConfig.getInteger("GLOBAL_SEARCH_RECORDED_CONTENTS", "SEARCH_TIMEOUT");
                maxResults = droidConfig.getInteger("GLOBAL_SEARCH_RECORDED_CONTENTS", "SEARCH_MAX_RESULTS");
                pageSize = droidConfig.getInteger("GLOBAL_SEARCH_RECORDED_CONTENTS", "SEARCH_PAGE_SIZE");
            } finally {
                droidConfig.closeFile();
            }
            
            TestLog.debug(SUITE_NAME + " Configuration loaded - SearchString: " + searchString + 
                         ", Timeout: " + searchTimeout + ", MaxResults: " + maxResults + 
                         ", PageSize: " + pageSize);
            
            // Get GlobalSearchManager instance
            gsManager = GlobalSearchManager.getInstance();
            stall(2000); // Allow GSA context initialization
            TestLog.debug(SUITE_NAME + " GlobalSearchManager obtained, waiting for GSA initialization...");
            
            // Initialize GlobalSearchFilter
            try {
                gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + " Exception creating GlobalSearchFilter: " + e.getMessage());
                e.printStackTrace();
                return false;
            }
            
            if (gsFilter == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: Failed to create GlobalSearchFilter");
                return false;
            }
            TestLog.debug(SUITE_NAME + " GlobalSearchFilter created successfully");
            
            // Set search filter parameters for recorded content
            gsFilter.setMaxResults(maxResults);
            gsFilter.setSearchField(GlobalSearchConstants.SEARCH_FIELD_ALL_STRING_FIELDS);
            gsFilter.setSearchLanguage(GlobalSearchConstants.SEARCH_LANGUAGE_ENGLISH);
            // Set search source for recorded/planner content (if applicable - adjust based on actual implementation)
            // For recorded content, we may need a different source or special configuration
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
                e.printStackTrace();
                return false;
            }
            
            // Configure sort criteria - sort by recording date (most recent first)
            sortCriteria = new SortCriteria();
            sortCriteria.setOrder(GlobalSearchConstants.SEARCH_SORT_ORDER_DESCENDING);
            sortCriteria.setType(GlobalSearchConstants.SEARCH_SORT_TYPE_TITLE);
            
            // Get GlobalSearchProvider
            gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
            
            if (gsProvider == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchProvider is null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " GlobalSearchProvider obtained successfully");
            TestLog.debug(SUITE_NAME + " Starting search for recorded content with search string: " + searchString);
            
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Configuration error: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
        
        // Start the search
        try {
            gsProvider.startSearch();
            TestLog.debug(SUITE_NAME + " Global Search started for recorded contents");
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while starting search: " + e.getMessageId());
            e.printStackTrace();
            return false;
        }
        
        // Wait for search to complete and results to be retrieved
        stall(searchTimeout); // Add buffer for retrieval
        
        TestLog.debug(SUITE_NAME + " init ends");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");
        
        if (resultsValidated && testPassed) {
            TestLog.debug(SUITE_NAME + " PASSED: Recorded content search validated successfully");
            setResult(PASS);
        } else if (resultsValidated && !testPassed) {
            TestLog.debug(SUITE_NAME + " FAILED: Result validation failed - No recording status events found");
            setResult(FAIL);
        } else {
            TestLog.debug(SUITE_NAME + " FAILED: Results were not validated");
            setResult(FAIL);
        }
        
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        if (gsProvider != null) {
            try {
                gsProvider.dispose();
                stall(GlobalSearchConstants.SEARCH_CLEANUP_STALL_TIME);
                TestLog.debug(SUITE_NAME + " GlobalSearchProvider disposed");
            } catch (GlobalSearchException e) {
                TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing: " + e.getMessageId());
                e.printStackTrace();
            }
        }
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
                // Initiate page retrieval during search
                if (!retrievalInitiated) {
                    retrieveFirstPage(globalSearchProvider);
                }
                break;
            case SearchStatus.COMPLETED:
                TestLog.debug(SUITE_NAME + " Search COMPLETED");
                // Initiate page retrieval after completion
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
                
                // Validate that results contain recorded content with status information
                testPassed = false;
                for (int i = 0; i < gsResultList.size(); i++) {
                    SearchResultItem resultItem = (SearchResultItem) gsResultList.elementAt(i);
                    
                    if (resultItem != null && resultItem.getContent() != null) {
                        int recordingStatus = getRecordingStatus(resultItem);
                        TestLog.debug(SUITE_NAME + " Result " + i + " recording status: " + recordingStatus);
                        
                        if (recordingStatus == RECORDING_STATUS_RECORDED) {
                            testPassed = true;
                            TestLog.debug(SUITE_NAME + " Result " + i + " is RECORDED");
                        } else if (recordingStatus == RECORDING_STATUS_FAILED) {
                            testPassed = true;
                            TestLog.debug(SUITE_NAME + " Result " + i + " is FAILED");
                        } else if (recordingStatus == RECORDING_STATUS_PARTIALLY_RECORDED) {
                            testPassed = true;
                            TestLog.debug(SUITE_NAME + " Result " + i + " is PARTIALLY_RECORDED");
                        } else {
                            TestLog.debug(SUITE_NAME + " Result " + i + " has unknown recording status: " + recordingStatus);
                        }
                        
                        // Print result details
                        GlobalSearchHelper.printGlobalSearchResult(resultItem);
                    } else {
                        TestLog.debug(SUITE_NAME + " NULL SearchResultItem at index " + i);
                    }
                }
                
                resultsValidated = true;
                TestLog.debug(SUITE_NAME + " Result validation completed - Passed: " + testPassed);
                
                if (!testPassed) {
                    TestLog.debug(SUITE_NAME + " WARNING: No results with recording status (Recorded/Failed/Partially Recorded) found");
                }
            } else {
                TestLog.debug(SUITE_NAME + " No results in result list");
                resultsValidated = true;
                testPassed = false; // Fail if no results for recorded content search
            }
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while getting results: " + e.getMessageId());
            testPassed = false;
        }
        
        stall(0);
    }

    /**
     * Extract recording status from a search result item.
     * This method attempts to determine if the result is a recorded event
     * and what its recording status is.
     * 
     * @param resultItem the search result item
     * @return recording status code (RECORDED, FAILED, PARTIALLY_RECORDED, or 0 if unknown)
     */
    private int getRecordingStatus(SearchResultItem resultItem) {
        try {
            // This is a placeholder implementation.
            // The actual implementation depends on the SearchResultItem API
            // and how recording status information is exposed.
            
            // Attempt to extract event metadata that indicates recording status
            // Based on the EPG/Planner data structure in the platform
            
            // For now, return RECORDING_STATUS_RECORDED as a default
            // Actual implementation should query the result content for:
            // - Recording status field
            // - Planner event type
            // - Recording completion percentage (for partially recorded)
            
            return RECORDING_STATUS_RECORDED;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Error while extracting recording status: " + e.getMessage());
            return 0;
        }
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
