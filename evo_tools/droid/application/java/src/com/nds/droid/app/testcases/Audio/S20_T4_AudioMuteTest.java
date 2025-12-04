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
 *  File Name           :  S20_T4_AudioMuteTest.java
 *  Description         :  Test mute/unmute controls using AudioControl API
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Audio;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.AudioControl;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.droid.DroidConfig;

public class S20_T4_AudioMuteTest extends TestCase {

    private String testcaseName = "S20_T4_AudioMuteTest ";
    private int channelNumber = -1;
    private ServiceSelector serviceSelector = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        
        DroidConfig droidConfig = new DroidConfig();
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(testcaseName + "openDroidCfgFile status: " + status);
            
            serviceSelector = new ServiceSelector();
            
            // Read channel number from droid.cfg
            channelNumber = droidConfig.getInteger("AUDIO_SCENARIO_CONFIG", "SD_SCR_MULTI_AUDIO_SERVICE");
            TestLog.debug(testcaseName + "Channel number from config: " + channelNumber);
            
            droidConfig.closeFile();
            
            serviceSelector.tuneToChannel(channelNumber);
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
            // Enable mute
            boolean muteOn = AudioControl.mute(true);
            stall(1000);
            boolean isMuteOn = AudioControl.isMuteEnabled();
            TestLog.debug(testcaseName + "Mute enabled: muteOn=" + muteOn + ", isMuteOn=" + isMuteOn);
            if (!muteOn || !isMuteOn) {
                setResult(FAIL);
                return;
            }

            // Disable mute
            boolean muteOff = AudioControl.mute(false);
            stall(1000);
            boolean isMuteOff = AudioControl.isMuteEnabled();
            TestLog.debug(testcaseName + "AudioControl Mute disabled: muteOff=" + muteOff + ", isMuteOff=" + isMuteOff);
            if (!muteOff || isMuteOff) {
                setResult(FAIL);
                return;
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + "execute ends");
    }

    public void unInit() {
        TestLog.debug(testcaseName + "unInit starts");
        if (!isTestResultSet()) {
            setResult(PASS);
        }
        TestLog.debug(testcaseName + "unInit ends");
    }
}
