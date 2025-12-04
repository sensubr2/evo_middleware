 /* ***************************************************************************
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Core-Droid Audio testsuite
 *  Task/Module Name    :  Audio
 *  File Name           :  S20_T1_Audio_ValidScenario.java
 *  Description         :  Combined test for AUDIO_TESTCASE_152, 155, 158
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Audio;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.droid.DroidConfig;

public class S20_T1_Audio_ValidScenario extends TestCase {

    private String sequenceId = null;
    private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();
    private TestCaseParam tcp = null;
    private ServiceSelector serviceSelector = null;
    private int channel_number = -1;
    private int testcase_id = 0;

    public boolean init(String sequenceId, TestCaseParam param) {
        this.sequenceId = sequenceId;
        this.tcp = param;
        TestLog.debug("INSIDE init()");
        
        DroidConfig droidConfig = new DroidConfig();
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug("openDroidCfgFile status: " + status);
            
            serviceSelector = new ServiceSelector();
            
            // Read common channel number for all audio test cases
            channel_number = droidConfig.getInteger("AUDIO_SCENARIO_CONFIG", "SD_SCR_MULTI_AUDIO_SERVICE");
            
            // Determine which test case ID to use based on sequenceId
            String testcaseKey = "";
            if (sequenceId.startsWith("AUDIO_TESTCASE_152")) {
                testcaseKey = "AUDIO_TESTCASE_152_ID";
            } else if (sequenceId.startsWith("AUDIO_TESTCASE_155")) {
                testcaseKey = "AUDIO_TESTCASE_155_ID";
            } else if (sequenceId.startsWith("AUDIO_TESTCASE_158")) {
                testcaseKey = "AUDIO_TESTCASE_158_ID";
            } else {
                TestLog.info("[init] - ERROR: Unknown sequenceId " + sequenceId);
                setResult(FAIL);
                droidConfig.closeFile();
                return false;
            }
            
            testcase_id = droidConfig.getInteger("AUDIO_SCENARIO_CONFIG", testcaseKey);
            
            TestLog.debug("Test ID: " + testcase_id + ", Channel: " + channel_number);
            
            droidConfig.closeFile();
            
            serviceSelector.tuneToChannel(channel_number);
            stall(10000);
        } catch (ServiceNotFoundException e) {
            TestLog.info("[init] - ServiceNotFoundException:" + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (InvalidLocatorException e) {
            TestLog.info("[init] - InvalidLocatorException:" + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (StreamException e) {
            TestLog.info("[init] - StreamException:" + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.info("[init] - IllegalArgumentException:" + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (Exception e) {
            TestLog.info("[init] - Exception:" + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } finally {
            try {
                droidConfig.closeFile();
            } catch (Exception e) {
                TestLog.debug("Error closing droidConfig: " + e.getMessage());
            }
        }
        return true;
    }

    public void execute() {
        if (sequenceId != null) {
            if (sequenceId.startsWith("AUDIO_TESTCASE_152") ||
                sequenceId.startsWith("AUDIO_TESTCASE_155") ||
                sequenceId.startsWith("AUDIO_TESTCASE_158")) {
                TestLog.debug("INSIDE execute()");
                int retValue;
                try {
                    retValue = droidTestExecutor.executeNativeTestCase(testcase_id);
                    if (retValue == PASS) {
                        setResult(PASS);
                        TestLog.debug("[execute] - TestCase Passed");
                    } else if (retValue == FAIL) {
                        setResult(FAIL);
                        TestLog.debug("[execute] - TestCase Failed");
                    } else {
                        stall(retValue);
                        TestLog.debug("[execute] - Wait for : XXX");
                    }
                } catch (Exception e) {
                    TestLog.debug("[execute] - ERR: General Exception" + e.getMessage());
                    e.printStackTrace();
                    setResult(FAIL);
                }
            } else {
                // Error: Unknown sequenceId
                setResult(FAIL);
                TestLog.info("[execute] - ERROR: Unknown sequenceId " + sequenceId);
            }
        } else {
            // Error: sequenceId is null
            setResult(FAIL);
            TestLog.info("[execute] - ERROR: sequenceId is null");
        }
    }

    public void unInit() {
        TestLog.debug("INSIDE unInit()");
        droidTestExecutor = null;
        serviceSelector = null;
        tcp = null;
    }
}