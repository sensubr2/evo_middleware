/* ***************************************************************************
 *  Copyright (c) 2026  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.testcases.Iris.LiveAdsSubstitution
 *  File Name           :  LiveAdsSubstitution.java
 *  Author              :  IRIS SDK Testing
 *
 *  Description         :  IRIS Live Ads Substitution Test Case
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Iris;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.adssubst.AdsSubstManager;
import com.nds.core.adssubst.AdsSubstStatusListener;
import com.nds.core.adssubst.AdsSubstStatusEvent;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;


/**
 * The Class LiveAdsSubstitution.
 * Tests IRIS ad substitution on live channels.
 * 
 * This test case performs the following:
 * 1. Gets IRIS enabled service from configuration (droid.cfg [IRIS] section)
 * 2. Tunes to the IRIS service
 * 3. Verifies stream acquisition (STREAM_STARTED event)
 * 4. Verifies ad substitution two-phase cycle:
 *    - Phase 1: Wait for ads to start (LIVE->SUBST transition)
 *    - Phase 2: Wait for ads to finish (SUBST->LIVE transition)
 * 
 * Service numbers are configured in droid.cfg to support multiple projects
 * with different IRIS-enabled services.
 * 
 * @author IRIS SDK Testing
 */
public class LiveAdsSubstitution extends TestCase {

    private TestCaseParam tcp = null;
    private int irisService = 0;            // IRIS_ENABLED_SERVICE from droid.cfg
    private ServiceSelector serviceSelector = null;
    private StreamManager streamManager = null;
    private SIManager siManager = null;
    private Listener streamListener = null;
    private AdsSubstListener adsSubstListener = null;
    private AdsSubstManager adsSubstManager = null;
    private ServiceList serviceList = null;
    boolean status = false;
    
    // Event tracking flags - verified in unInit() to determine PASS/FAIL
    private volatile boolean streamStarted = false;         // STREAM_STARTED event received
    private volatile boolean liveToSubstReceived = false;   // LIVE->SUBST transition received
    private volatile boolean substToLiveReceived = false;   // SUBST->LIVE transition received

    /**
     * Initializes the LiveAdsSubstitution test case.
     * Reads IRIS service configuration from droid.cfg [IRIS] section.
     * 
     * @param sequenceId the sequence identifier
     * @param param the test case parameters
     * @return true if initialization successful
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside LiveAdsSubstitution.init");
        
        tcp = param;
        
        // RESET STATE - Critical for multiple test runs
        streamStarted = false;        // Reset stream event flag
        liveToSubstReceived = false;  // Reset LIVE->SUBST flag
        substToLiveReceived = false;  // Reset SUBST->LIVE flag
        status = false;
        TestLog.debug("State reset: all event flags cleared");
        
        // Get middleware instances
        siManager = SIManager.getInstance();
        streamManager = StreamManager.getInstance();
        adsSubstManager = AdsSubstManager.getInstance();
        serviceSelector = new ServiceSelector();
        streamListener = new Listener();
        adsSubstListener = new AdsSubstListener();
        
        // Read service numbers from droid.cfg - NO HARDCODING
        DroidConfig droidCfg = null;
        try {
            droidCfg = new DroidConfig();
            int cfgStatus = droidCfg.openDroidCfgFile();
            
            if (cfgStatus == JNI.OK) {
                // Read IRIS service (IRIS_ENABLED_SERVICE) from [IRIS] section
                irisService = droidCfg.getInteger("IRIS", "IRIS_ENABLED_SERVICE");
                TestLog.debug("IRIS_ENABLED_SERVICE from droid.cfg: " + irisService);
            } else {
                TestLog.debug("Failed to open droid.cfg - cannot proceed without config");
                TestLog.debug("FAIL: IRIS_ENABLED_SERVICE must be read from droid.cfg [IRIS] section");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug("Exception reading config from droid.cfg: " + e.getMessage());
            TestLog.debug("FAIL: Cannot read service numbers from config");
            return false;
        } finally {
            if (droidCfg != null) {
                try {
                    droidCfg.closeFile();
                    TestLog.debug("Closed droid.cfg file");
                } catch (Exception e) {
                    TestLog.debug("Exception closing droid.cfg: " + e.getMessage());
                }
            }
        }
        
        TestLog.debug("LiveAdsSubstitution.init - IRIS Service: " + irisService);
        return true;
    }

    /**
     * Executes the LiveAdsSubstitution test.
     * Clean state machine:
     * 1. Tune to IRIS service 625
     * 2. stall(20 secs) for stream callback
     * 3. streamStateChanged() fires → streamReady=true
     * 4. streamStateChanged() stalls(30 mins) for LIVE->SUBST callback
     * 5. AdsSubstListener fires with status=1 (LIVE->SUBST)
     * 6. AdsSubstListener stalls(5 mins) for SUBST->LIVE callback
     * 7. AdsSubstListener fires with status=2 (SUBST->LIVE) → TEST PASS
     */
    public void execute() {
        int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        
        try {
            TestLog.debug("Inside LiveAdsSubstitution.execute");
            
            // Create service list
            TestLog.debug("Creating service list with filter");
            serviceList = serviceSelector.createServiceList(serviceFilter);
            
            streamManager = StreamManager.getInstance();
            
            // Register BOTH listeners BEFORE tuning to IRIS
            TestLog.debug("Registering stream state listener for stream acquisition");
            streamManager.registerListener(
                StreamListener.STREAM_STATE_LISTENER, streamListener);
            TestLog.debug("Stream state listener registered");
            
            TestLog.debug("Registering AdsSubstStatusListener for ad substitution monitoring");
            adsSubstManager.addAdsSubstStatusListener(adsSubstListener);
            TestLog.debug("AdsSubstStatusListener registered");
            
            // Tune to IRIS service
            TestLog.debug("Tuning to IRIS service: " + irisService);
            serviceSelector.tuneToChannel(irisService);
            TestLog.debug("Tune command sent to IRIS service: " + irisService);
            if (!streamStarted) {
            // Phase 0: Wait for stream callback (streamStateChanged will fire within ~15-20 secs)
            TestLog.debug("Phase 0: Waiting 20 seconds for stream to initialize and fire STREAM_STARTED callback...");
            stall(20000);
            TestLog.debug("Phase 0 stall completed - callbacks will handle Phase 1 and Phase 2");
            	}
            
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (FeatureNotSupportedException e) {
            TestLog.debug("FeatureNotSupportedException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (StreamException e) {
            TestLog.debug("StreamException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
    }


    /**
     * Stream state listener for stream acquisition.
     * When STREAM_STARTED fires, begins Phase 1 wait for LIVE->SUBST transition.
     */
    public class Listener implements StreamStateListener {

        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Stream state changed - Type: " + streamType + ", State: " + newState);
            
            // Check if this is the LIVE stream and it has started
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                TestLog.debug("✓ PHASE 0 EVENT: LIVE Stream STARTED on IRIS service: " + irisService);
                
                // Only process first occurrence of STREAM_STARTED
                if (!streamStarted) {
                    streamStarted = true;
                    TestLog.debug("✓ PHASE 1 START: Stalling 15 minutes for LIVE->SUBST callback (ads download)");
                    stall(15 * 60 * 1000);  // 15-minute stall
                    TestLog.debug("Phase 1 stall completed - waiting for AdsSubstListener callback");
                } else {
                    TestLog.debug("  STREAM_STARTED event already processed, ignoring duplicate");
                }
            } 
            else if (newState == STREAM_STOPPED) {
                TestLog.debug("Stream stopped on IRIS service");
            }
        }
    }

    /**
     * Ad substitution listener for ads lifecycle tracking.
     * Phase 1: Receives LIVE->SUBST (status=1) - ads started
     * Phase 2: Receives SUBST->LIVE (status=2) - ads finished, test PASS
     */
    public class AdsSubstListener implements AdsSubstStatusListener {

        public void notifyAdsSubstStatus(AdsSubstStatusEvent event) {
            int status = event.getAdsSubstStatus();
            
            TestLog.debug("Ad Substitution Status Callback RECEIVED: status=" + status);
            
            if (status == 1) {  // ADS_SUBST_LIVE_TO_SUBST_TRANSITION
                TestLog.debug("✓ PHASE 1 EVENT: LIVE->SUBST transition - Ads started successfully");
                
                // Only process first occurrence of LIVE->SUBST
                if (!liveToSubstReceived) {
                    liveToSubstReceived = true;
                    TestLog.debug("  Ad campaign downloaded and substitution began");
                    TestLog.debug("✓ PHASE 2 START: Stalling 2 minutes for SUBST->LIVE callback (ad playback)");
                    stall(2 * 60 * 1000);  // 2-minute stall
                    TestLog.debug("Phase 2 stall completed - waiting for SUBST->LIVE callback");
                } else {
                    TestLog.debug("  LIVE->SUBST event already processed, ignoring duplicate");
                }
            } 
            else if (status == 2) {  // ADS_SUBST_SUBST_TO_LIVE_TRANSITION
                TestLog.debug("✓ PHASE 2 EVENT: SUBST->LIVE transition - Ads finished, back to live content");
                
                // Only process first occurrence of SUBST->LIVE
                if (!substToLiveReceived) {
                    substToLiveReceived = true;
                    TestLog.debug("  Complete ad substitution cycle received");
                    TestLog.debug("  Result will be verified in unInit() based on all event flags");
			stall(0);  // Reset stall
                } else {
                    TestLog.debug("  SUBST->LIVE event already processed, ignoring duplicate");
                }
            }
            else {
                TestLog.debug("Ad Substitution Status: " + status + " (unknown status code)");
            }
        }
    }

    /**
     * Uninitializes the test case.
     * Verifies all expected events occurred, then cleans up resources.
     * Sets final test result based on event flags.
     */
    public void unInit() {
        TestLog.debug("Inside LiveAdsSubstitution.unInit");
        
        // Verify all expected events occurred and set final result
        TestLog.debug("Verifying event flags:");
        TestLog.debug("  streamStarted = " + streamStarted);
        TestLog.debug("  liveToSubstReceived = " + liveToSubstReceived);
        TestLog.debug("  substToLiveReceived = " + substToLiveReceived);
        
        if (streamStarted && liveToSubstReceived && substToLiveReceived) {
            TestLog.debug("✓ ALL EVENTS RECEIVED - TEST PASSED");
            setResult(PASS);
        } else {
            TestLog.debug("✗ MISSING EVENTS - TEST FAILED");
            if (!streamStarted) {
                TestLog.debug("  Missing: STREAM_STARTED event");
            }
            if (!liveToSubstReceived) {
                TestLog.debug("  Missing: LIVE->SUBST transition");
            }
            if (!substToLiveReceived) {
                TestLog.debug("  Missing: SUBST->LIVE transition");
            }
            setResult(FAIL);
        }
        
        try {
            // Deregister stream state listener
            if (streamManager != null && streamListener != null) {
                try {
                    streamManager.deRegisterListener(
                        StreamListener.STREAM_STATE_LISTENER, streamListener);
                    TestLog.debug("Deregistered stream state listener");
                } catch (Exception e) {
                    TestLog.debug("Error deregistering stream listener: " + e.getMessage());
                }
            }
            
            // Deregister ads substitution listener
            if (adsSubstManager != null && adsSubstListener != null) {
                try {
                    adsSubstManager.removeAdsSubstStatusListener(adsSubstListener);
                    TestLog.debug("Deregistered AdsSubstStatusListener");
                } catch (Exception e) {
                    TestLog.debug("Error deregistering ads subst listener: " + e.getMessage());
                }
            }
            
        } catch (Exception e) {
            TestLog.debug("Exception during cleanup: " + e.getMessage());
        }
        
        // Clear references
        streamManager = null;
        serviceSelector = null;
        serviceList = null;
        streamListener = null;
        adsSubstListener = null;
        adsSubstManager = null;
        
        showMessage("IRIS Ad Substitution test - Cleanup completed");
        TestLog.debug("LiveAdsSubstitution.unInit - Completed");
    }
}


