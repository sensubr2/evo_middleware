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
 *  Task/Module Name    :  com.nds.droid.app.testcases.Iris.TuneBaseline208
 *  File Name           :  TuneBaseline208.java
 *  Author              :  IRIS SDK Testing
 *
 *  Description         :  IRIS Baseline Service (208) Tuning Test Case
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Iris;

import com.nds.core.FeatureNotSupportedException;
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
 * The Class TuneBaseline208.
 * Tests tuning to baseline service and AV acquisition.
 * 
 * This test case performs the following:
 * 1. Gets baseline service from configuration (ACT_TS_SD_CLR_SERVICE from droid.cfg)
 * 2. Tunes to the baseline service
 * 3. Waits for AV acquisition
 * 4. Verifies stream is acquired with STREAM_STARTED event
 * 
 * Service number is configured in droid.cfg [SERVICE_NUMBER] section to support
 * multiple projects with different baseline services.
 * 
 * @author IRIS SDK Testing
 */
public class TuneBaseline208 extends TestCase {

    private TestCaseParam tcp = null;
    private int baselineService = 0;
    private ServiceSelector serviceSelector = null;
    private StreamManager streamManager = null;
    private SIManager siManager = null;
    private Listener listener = null;
    private ServiceList serviceList = null;
    boolean status = false;

    /**
     * Initializes the TuneBaseline208 test case.
     * 
     * @param sequenceId the sequence identifier
     * @param param the test case parameters
     * @return true if initialization successful
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside TuneBaseline208.init");
        
        tcp = param;
        
        // Get middleware instances
        siManager = SIManager.getInstance();
        streamManager = StreamManager.getInstance();
        serviceSelector = new ServiceSelector();
        listener = new Listener();
        
        // Read baseline service from droid.cfg
        DroidConfig droidCfg = null;
        try {
            droidCfg = new DroidConfig();
            int cfgStatus = droidCfg.openDroidCfgFile();
            
            if (cfgStatus == JNI.OK) {
                baselineService = droidCfg.getInteger("SERVICE_NUMBER", "ACT_TS_SD_CLR_SERVICE");
                TestLog.debug("ACT_TS_SD_CLR_SERVICE (baseline) from droid.cfg: " + baselineService);
            } else {
                TestLog.debug("Failed to open droid.cfg - cannot proceed without config");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug("Exception reading config from droid.cfg: " + e.getMessage());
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
        
        return true;
    }

    /**
     * Executes the TuneBaseline208 test.
     * Tunes to baseline service and verifies AV acquisition.
     */
    public void execute() {
        int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        
        try {
            TestLog.debug("TuneBaseline208.execute - Testing baseline service AV acquisition");
            
            // Create service list
            TestLog.debug("Creating service list with filter");
            serviceList = serviceSelector.createServiceList(serviceFilter);
            
            streamManager = StreamManager.getInstance();
            
            // Register listener BEFORE tuning
            TestLog.debug("Registering stream state listener");
            streamManager.registerListener(
                StreamListener.STREAM_STATE_LISTENER, listener);
            
            // Tune to baseline service
            TestLog.debug("Tuning to baseline service: " + baselineService);
            serviceSelector.tuneToChannel(baselineService);
            TestLog.debug("Tune command sent to baseline service: " + baselineService);
            
            // Wait for AV acquisition
            TestLog.debug("Waiting 10000ms for AV acquisition on baseline");
            stall(10000);
            TestLog.debug("AV acquisition wait complete");
            
            status = true;
            
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException: " + e.getMessage());
            e.printStackTrace();
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException: " + e.getMessage());
            e.printStackTrace();
        } catch (FeatureNotSupportedException e) {
            TestLog.debug("FeatureNotSupportedException: " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException: " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException: " + e.getMessage());
            e.printStackTrace();
        } catch (StreamException e) {
            TestLog.debug("StreamException: " + e.getMessage());
            e.printStackTrace();
        }
        
        if (!status) {
            setResult(FAIL);
        }
        
        TestLog.debug("TuneBaseline208.execute - Completed");
    }

    /**
     * Listener for stream state changes.
     * Sets test result based on stream state.
     */
    public class Listener implements StreamStateListener {

        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Stream state changed - Type: " + streamType + ", State: " + newState);
            
            // Check if this is the LIVE stream and it has started
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                TestLog.debug("✓ LIVE Stream STARTED - AV acquired on baseline service: " + baselineService);
                setResult(PASS);
            } else if (newState == STREAM_STOPPED) {
                TestLog.debug("Stream stopped on baseline service");
            }
        }
    }

    /**
     * Uninitializes the test case.
     * Cleans up middleware resources and listeners.
     */
    public void unInit() {
        TestLog.debug("Inside TuneBaseline208.unInit");
        
        try {
            // Clean up stream listener
            if (streamManager != null && listener != null) {
                try {
                    streamManager.deRegisterListener(
                        StreamListener.STREAM_STATE_LISTENER, listener);
                    TestLog.debug("Deregistered stream state listener");
                } catch (Exception e) {
                    TestLog.debug("Error deregistering listener: " + e.getMessage());
                }
            }
            
        } catch (Exception e) {
            TestLog.debug("Exception during cleanup: " + e.getMessage());
        }
        
        // Clear references
        streamManager = null;
        serviceSelector = null;
        serviceList = null;
        listener = null;
        
        showMessage("TuneBaseline208 test - Cleanup completed");
        TestLog.debug("TuneBaseline208.unInit - Completed");
    }
}
