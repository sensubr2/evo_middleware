/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Global Search
 *  File Name           :  S23_T01_BasicSearchTest.java
 *  Description         :  L3 Test for basic Global Search functionality with valid filters
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import java.io.IOException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentType;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;



/**
 * Test Case S23_T01: Basic Global Search Test
 * 
 * Test Steps:
 * 1) Set search filters: SearchField, source, search language, max results, time limit, SortCriteria
 * 2) Start Global Search with valid search string and wait for notification
 * 3) Check for search complete notification received
 * 4) Pass the test case if Search Notification is SearchStatus.COMPLETED
 */
public class S23_T01_BasicSearchTest extends TestCase implements GlobalSearchListener, TimerListener {

    private static final String SUITE_NAME = "S23_T01_BasicSearchTest";
    private static final int SEARCH_START_DELAY = 2 * 60 * 1000;
    private static final int EXECUTION_BUFFER = 10 * 1000;
    
    private GlobalSearchFilter gsFilter = null;
    private SortCriteria sortCriteria = null;
    private GlobalSearchProvider gsProvider = null;
    private GlobalSearchManager gsManager = null;
    private TimerManager timerManager = TimerManager.getInstace();
    
    private String searchString;
    private int source;
    private int searchTimeout;
    private int maxResults;
    private int searchType;
    private boolean searchCompleted = false;
    private boolean testPassed = false;
	DroidConfig droidConfig = null;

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
        
			
                searchString = droidConfig.getString("GLOBAL_SEARCH_BASIC", "SEARCH_STRING");
                source = droidConfig.getInteger("GLOBAL_SEARCH_BASIC", "SEARCH_SOURCE");
                searchTimeout = droidConfig.getInteger("GLOBAL_SEARCH_BASIC", "SEARCH_TIMEOUT");
                maxResults = droidConfig.getInteger("GLOBAL_SEARCH_BASIC", "SEARCH_MAX_RESULTS");
                searchType = droidConfig.getInteger("GLOBAL_SEARCH_BASIC", "SEARCH_TYPE");
            }
			catch (InvalidParameterException e) {
	            TestLog.debug(SUITE_NAME + " Configuration error: " + e.getMessage());
	            e.printStackTrace();
	            return false;
	        } catch (Exception e) {
	            TestLog.debug(SUITE_NAME + " Exception in init(): " + e.getMessage());
	            e.printStackTrace();
	            return false;
	        } finally {
				if (droidConfig != null) {
					try {
						droidConfig.closeFile();
					} catch (Exception e) {
						TestLog.debug(SUITE_NAME + " ERROR:Exception Failed to close config file");
						e.printStackTrace();
					}
				}
            }

            // Validate search string immediately after reading config
            if (searchString == null || searchString.length() == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: Search string is null or empty in config");
                return false;
            }

            TestLog.debug(SUITE_NAME + " Configuration loaded - SearchString: " + searchString + 
                         ", Source: " + source + ", Timeout: " + searchTimeout + 
                         ", MaxResults: " + maxResults + ", SearchType: " + searchType);
            
            // Add diagnostic logging for GSA initialization tracking
            TestLog.debug(SUITE_NAME + " ========================================");
            TestLog.debug(SUITE_NAME + " Starting GSA initialization with diagnostic logging");
            TestLog.debug(SUITE_NAME + " Timestamp: " + System.currentTimeMillis());
            
            // Get GlobalSearchManager instance
            TestLog.debug(SUITE_NAME + " [DIAG] Calling GlobalSearchManager.getInstance()...");
            TestLog.debug(SUITE_NAME + " [DIAG] This triggers GSA_ComponentInit_Internal() in C layer");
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
            
            // Wait longer for GSA context initialization to complete
            // This ensures g_gsa_context is properly initialized before creating parameter bags
            TestLog.debug(SUITE_NAME + " [DIAG] Waiting for GSA task creation...");
            TestLog.debug(SUITE_NAME + " [DIAG] C layer should be executing:");
            TestLog.debug(SUITE_NAME + " [DIAG]   - GSA_INT_Create_GSA_Task()");
            TestLog.debug(SUITE_NAME + " [DIAG]   - SYSTEMUTIL_CTX_ContextCreate()");
            TestLog.debug(SUITE_NAME + " [DIAG]   - Creating g_gsa_context");
            TestLog.debug(SUITE_NAME + " Waiting for GSA initialization to complete...");
            
            long waitStart = System.currentTimeMillis();
            stall(5000); // Increased to 5 seconds for better reliability
            long waitEnd = System.currentTimeMillis();
            
            TestLog.debug(SUITE_NAME + " [DIAG] Wait completed after " + (waitEnd - waitStart) + "ms");
            TestLog.debug(SUITE_NAME + " GSA initialization wait completed");
            
            // Verify GSA context is actually initialized and ready
            TestLog.debug(SUITE_NAME + " Verifying GSA context initialization...");
            if (!verifyGSAContextInitialized()) {
                TestLog.debug(SUITE_NAME + " ========================================");
                TestLog.debug(SUITE_NAME + " CRITICAL: GSA Context not initialized after wait");
                TestLog.debug(SUITE_NAME + " g_gsa_context is still NULL after 5s wait + verification attempts");
                TestLog.debug(SUITE_NAME + " Possible reasons:");
                TestLog.debug(SUITE_NAME + "   1) GSA_ComponentInit_Internal() not called or failed");
                TestLog.debug(SUITE_NAME + "   2) GSA_INT_Create_GSA_Task() failed to create task");
                TestLog.debug(SUITE_NAME + "   3) SYSTEMUTIL_CTX_ContextCreate() failed (memory issue)");
                TestLog.debug(SUITE_NAME + "   4) gsa.cfg file missing or invalid");
                TestLog.debug(SUITE_NAME + "   5) System resources exhausted");
                TestLog.debug(SUITE_NAME + " Check system logs for GSA initialization errors");
                TestLog.debug(SUITE_NAME + " ========================================");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " GSA context verified and ready");
        
        TestLog.debug(SUITE_NAME + " init ends");
        return true;
    }
    
    /**
     * Verifies that GSA context is properly initialized by attempting to create a GlobalSearchFilter.
     * 
     * @return true if context is initialized, false otherwise
     */
    private boolean verifyGSAContextInitialized() {
        TestLog.debug(SUITE_NAME + " Verifying GSA context initialization...");
        try {
            GlobalSearchFilter testFilter = GlobalSearchFilter.getGlobalSearchFilter();
            if (testFilter != null) {
                TestLog.debug(SUITE_NAME + " GSA context verified - GlobalSearchFilter created successfully");
                return true;
            }
            TestLog.debug(SUITE_NAME + " WARNING: GSA context not ready - GlobalSearchFilter is null");
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception during GSA context verification: " + e.getMessage());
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
            /* CRITICAL: Failed to create GlobalSearchFilter.
             * Possible causes:
             *   1) GSA context became invalid between init() and execute()
             *   2) Race condition in GSA state management
             *   3) Memory corruption or resource exhaustion
             * Check system logs for GSA state changes. */
            TestLog.debug(SUITE_NAME + " CRITICAL: Failed to create GlobalSearchFilter");
            setResult(FAIL);
            return;
        }

        TestLog.debug(SUITE_NAME + " GlobalSearchFilter obtained successfully");
            
            // Set search filter parameters in the correct order
            // Order matters for proper parameter bag creation
            TestLog.debug(SUITE_NAME + " Setting search filter parameters...");
            
            // Set language first
            gsFilter.setSearchLanguage(GlobalSearchConstants.SEARCH_LANGUAGE_ENGLISH);
            TestLog.debug(SUITE_NAME + "   - Language: English");
            
            // Set search field
            gsFilter.setSearchField(GlobalSearchConstants.SEARCH_FIELD_ALL_STRING_FIELDS);
            TestLog.debug(SUITE_NAME + "   - SearchField: ALL_STRING_FIELDS");
            
            // Set source
            gsFilter.setSource(source);
            TestLog.debug(SUITE_NAME + "   - Source: 0x" + Integer.toHexString(source));
            
            // Set max results
            gsFilter.setMaxResults(maxResults);
            TestLog.debug(SUITE_NAME + "   - MaxResults: " + maxResults);
            
            // Set time limit
            gsFilter.setTimeLimit(searchTimeout);
            TestLog.debug(SUITE_NAME + "   - TimeLimit: " + searchTimeout);

			gsFilter.setContentType(ContentType.ALL);
           
            try {
                gsFilter.setSearchString(searchString);
                TestLog.debug(SUITE_NAME + "   - SearchString: '" + searchString + "' (set successfully)");
            } catch (IllegalArgumentException e) {
                TestLog.debug(SUITE_NAME + " ERROR: IllegalArgumentException while setSearchString(): " + e.getMessage());
                TestLog.debug(SUITE_NAME + " Search string validation failed, cannot proceed");
                e.printStackTrace();
                setResult(FAIL);
                return;
            }
            
            TestLog.debug(SUITE_NAME + " All filter parameters set successfully");
            
            // Configure sort criteria
            sortCriteria = new SortCriteria();
            sortCriteria.setOrder(GlobalSearchConstants.SEARCH_SORT_ORDER_ASCENDING);
            sortCriteria.setType(GlobalSearchConstants.SEARCH_SORT_TYPE_TITLE);
            TestLog.debug(SUITE_NAME + " Sort criteria configured");
            
            // Small delay to ensure all filter settings are committed
            stall(500);
            
            // Get GlobalSearchProvider with fully configured filter
            TestLog.debug(SUITE_NAME + " Getting GlobalSearchProvider with configured filter...");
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
                e.printStackTrace();
            }

            TestLog.debug(SUITE_NAME + " TimerManager : Wait for 2 mins before starting Global Search");
            timerManager.setWaitTime(SEARCH_START_DELAY);

        // Wait for timer callback and for search completion/error callbacks
        stall(SEARCH_START_DELAY + searchTimeout + EXECUTION_BUFFER);
   
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        if (timerManager != null) {
            timerManager.deRegisterTimerListener(this);
        }

        // Cleanup: dispose search sessions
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
        TestLog.debug(SUITE_NAME + " unInit ends");
    }

    public void waitTimeComplete() {
        TestLog.debug(SUITE_NAME + " waitTimeComplete() invoked - starting Global Search after 2 minute wait");

        if (gsProvider == null) {
            TestLog.debug(SUITE_NAME + " CRITICAL: GlobalSearchProvider is null in waitTimeComplete()");
            setResult(FAIL);
            stall(0); // Release the blocking stall in execute() so the test can complete
            return;
        }

        try {
            TestLog.debug(SUITE_NAME + " Starting search with:");
            TestLog.debug(SUITE_NAME + "   - SearchString: '" + searchString + "'");
            TestLog.debug(SUITE_NAME + "   - Source: 0x" + Integer.toHexString(source));
            TestLog.debug(SUITE_NAME + "   - MaxResults: " + maxResults);
            TestLog.debug(SUITE_NAME + "   - Timeout: " + searchTimeout);
            TestLog.debug(SUITE_NAME + "   - SearchType: " + searchType);
            TestLog.debug(SUITE_NAME + "   - SearchField: ALL_STRING_FIELDS");
            TestLog.debug(SUITE_NAME + "   - Language: English");

            gsProvider.startSearch();
            TestLog.debug(SUITE_NAME + " Global Search started successfully after timer elapsed");
        } catch (GlobalSearchException e) {
            /* Possible reasons for startSearch() failure:
             *   1) Filter parameters not properly set
             *   2) Search string validation failed
             *   3) GSA parameter bag creation failed
             *   4) Required GSA configuration missing */
            TestLog.debug(SUITE_NAME + " GlobalSearchException while starting search - error code: " + e.getMessageId());
            setResult(FAIL);
            stall(0); // Release the blocking stall in execute() so the test can complete
        }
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
                searchCompleted = true;
                TestLog.debug(SUITE_NAME + " Search COMPLETED");
				TestLog.debug(SUITE_NAME + " PASSED: Search completed successfully");
				testPassed = true;
				setResult(PASS);				
                stall(0); // Clear timer
                break;
            default:
                TestLog.debug(SUITE_NAME + " Unknown search status: " + status);
                break;
        }
    }

    public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchClose callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchError callback - status: " + status);
        GlobalSearchHelper.printGlobalSearchErrorStatus(status);
		TestLog.debug(SUITE_NAME + " FAILED: Search did not complete");
		testPassed = false;
		setResult(FAIL);
        stall(0);
    }

    public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchExpand callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchRetrieval callback - status: " + status);
        stall(0);
    }

    public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
        TestLog.debug(SUITE_NAME + " onGlobalSearchStop callback - status: " + status);
        
        // Cleanup: dispose search session
        try {
            globalSearchProvider.dispose();
            stall(GlobalSearchConstants.SEARCH_CLEANUP_STALL_TIME);
        } catch (GlobalSearchException e) {
            TestLog.debug(SUITE_NAME + " GlobalSearchException while disposing in onStop: " + e.getMessageId());
            e.printStackTrace();
        }
    }
}
