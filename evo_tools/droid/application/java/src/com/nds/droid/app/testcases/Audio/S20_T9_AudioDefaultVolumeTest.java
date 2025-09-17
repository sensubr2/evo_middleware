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
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Audio
 *  File Name           :  S20_T9_AudioDefaultVolumeTest.java
 *  Description         :  Test default audio output level using AudioControl API
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Audio;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.AudioControl;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.system.SystemManager;

public class S20_T9_AudioDefaultVolumeTest extends TestCase {

    private String testcaseName = "S20_T9_AudioDefaultVolumeTest ";
    private int channelNumber = -1;
    private ServiceSelector serviceSelector = null;
    private boolean exceptionOccurred = false;
    private int defaultVolume = -1;
    private AudioControl audioControl = null;
	private SystemManager systemManager = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        try {
            serviceSelector = new ServiceSelector();
            channelNumber = ParameterExtractor.getIntParamValue(param, "CHANNEL_NUMBER");
            serviceSelector.tuneToChannel(channelNumber);
            // Initialize audioControl with the correct implementation
            // Uncomment and use the correct implementation for your platform:
            // audioControl = new AudioControlImpl();
            // If AudioControl has a static getInstance() or similar, use that instead:
			systemManager = SystemManager.getInstance();
            audioControl = systemManager.getAudioControl();
			systemManager.setAudioControl(audioControl);
            // For demonstration, we'll check for null and fail if not set
            if (audioControl == null) {
                TestLog.debug(testcaseName + "audioControl is not initialized! Please initialize with the correct implementation.");
                setResult(FAIL);
                return false;
            }
            defaultVolume = audioControl.getDefaultAudioOutputLevel();
            stall(5000); // Wait for tune
        } catch (ServiceNotFoundException e) {
            TestLog.info(testcaseName + "[init] ServiceNotFoundException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (InvalidLocatorException e) {
            TestLog.info(testcaseName + "[init] InvalidLocatorException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (StreamException e) {
            TestLog.info(testcaseName + "[init] StreamException: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (Exception e) {
            TestLog.info(testcaseName + "[init] General Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        TestLog.debug(testcaseName + "init ends");
        return true;
    }

    public void execute() {
        TestLog.debug(testcaseName + "execute starts");
        try {
            if (audioControl == null) {
                TestLog.debug(testcaseName + "audioControl is not initialized!");
                setResult(FAIL);
                return;
            }
            // Step 2: Get the default volume
            defaultVolume = audioControl.getDefaultAudioOutputLevel();
            TestLog.debug(testcaseName + "Default audio output level: " + defaultVolume);

            // Step 3: Verify the default volume is within valid range
            if (defaultVolume < 0 || defaultVolume > 100) {
               TestLog.debug(testcaseName + "Default volume out of range: " + defaultVolume);
               setResult(FAIL);
               return;
            }
        } catch (Exception e) {
            exceptionOccurred = true;
            TestLog.debug(testcaseName + "Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + "execute ends");
    }

    public void unInit() {
        TestLog.debug(testcaseName + "unInit starts");
        TestLog.debug(testcaseName + "exceptionOccurred = " + exceptionOccurred);
        if (!exceptionOccurred && getResult() != FAIL) {
            setResult(PASS);
        }
        TestLog.debug(testcaseName + "unInit ends");
    }
}