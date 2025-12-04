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
 *  File Name           :  S20_T6_AudioPreferredLanguageRFTest.java
 *  Description         :  Test Preferred Audio Language and Device Output Mode (RF)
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
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.DolbyDigitalConstant;
import com.nds.epg.system.SystemManager;

public class S20_T6_AudioPreferredLanguageRFTest extends TestCase {

    private String testcaseName = "S20_T6_AudioPreferredLanguageRFTest ";
    private int channelNumber = -1;
    private ServiceSelector serviceSelector = null;
    private boolean exceptionOccurred = false;
    private AudioControl audioControl = null;
    private SystemManager systemManager = null;
    private String originalLang = null;
    private int prefType = AudioControl.AUDIO_PREF1_LANG;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        try {
            // Read configuration from droid.cfg
            DroidConfig droidConfig = new DroidConfig();
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.info(testcaseName + "[init] Failed to open droid.cfg file");
                setResult(FAIL);
                return false;
            }
            channelNumber = droidConfig.getInteger("AUDIO_SCENARIO_CONFIG", "SD_SCR_AUDIO_PREFERRED_LANGUAGE_RF_SERVICE");
            droidConfig.closeFile();

            serviceSelector = new ServiceSelector();
            serviceSelector.tuneToChannel(channelNumber);
            stall(5000);
            systemManager = SystemManager.getInstance();
            audioControl = systemManager.getAudioControl(AudioControl.AUDIODEVICE_HDMI);

            // Save original language
            originalLang = audioControl.getPreferredAudioLanguage(prefType);

            // Set language to "hin" and output mode
            audioControl.setPreferredAudioLanguage(prefType, "hin");
            audioControl.setInputAudioPreference(AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE);
            audioControl.setAudioDeviceOutputMode(DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS);
            systemManager.setAudioControl(audioControl);
            stall(1000);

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
            // Print preferred audio language for all prefTypes
            for (int i = AudioControl.AUDIO_PREF1_LANG; i <= AudioControl.AUDIO_PREF3_LANG; i++) {
                try {
                    String lang = audioControl.getPreferredAudioLanguage(i);
                    TestLog.debug(testcaseName + "Preferred Audio Language for prefType " + i + ": " + lang);
                } catch (InvalidParameterException e) {
                    TestLog.debug(testcaseName + "InvalidParameterException for prefType " + i + ": " + e.getMessage());
                }
            }

            // Validation for "hin"
            audioControl = systemManager.getAudioControl(AudioControl.AUDIODEVICE_HDMI);
            String verifyLang1 = audioControl.getPreferredAudioLanguage(prefType);
            TestLog.debug(testcaseName + "Verified Preferred Audio Language for prefType " + prefType + ": " + verifyLang1);
            if (!("hin".equals(verifyLang1))) {
                TestLog.debug(testcaseName + "Audio language set verification failed. Expected: hin, Got: " + verifyLang1);
                setResult(FAIL);
                return;
            }

            //Verify set device output mode is successful
            int outputMode1 = audioControl.getAudioDeviceOutputMode();
            TestLog.debug(testcaseName + "Audio Device Output Mode after setting lang hin: " + outputMode1);
            if (outputMode1 != DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS) {
                TestLog.debug(testcaseName + "Expected DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS for HIN, got: " + outputMode1);
                setResult(FAIL);
                return;
            }

            int inputAudioPref = audioControl.getInputAudioPreference();
            TestLog.debug(testcaseName + "Input Audio Preference after setting: " + inputAudioPref);
            if (inputAudioPref != AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE) {
                TestLog.debug(testcaseName + "Input Audio Preference validation failed. Expected: " 
                        + AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE + ", Got: " + inputAudioPref);
                setResult(FAIL);
                return;
            }

            int ddOutMode1 = audioControl.getDolbyDigitalOutputMode();
            TestLog.debug(testcaseName + "Dolby Digital Output mode after setting lang hin: " + ddOutMode1);
            if (ddOutMode1 != DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_RF) {
                TestLog.debug(testcaseName + "Dolby Digital Output Mode is NOT set to DOLBYDIGITAL_OUTPUT_RF. Current value: " + ddOutMode1);
                setResult(FAIL);
                return;
            }

            // Now set to langToSet2 and validate
            audioControl.setPreferredAudioLanguage(prefType, "eng");
            audioControl.setInputAudioPreference(AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE);
            audioControl.setAudioDeviceOutputMode(DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS);
            systemManager.setAudioControl(audioControl);
            stall(1000);

            audioControl = systemManager.getAudioControl(AudioControl.AUDIODEVICE_HDMI);
            String verifyLang2 = audioControl.getPreferredAudioLanguage(prefType);
            TestLog.debug(testcaseName + "Verified Preferred Audio Language for prefType " + prefType + ": " + verifyLang2);
            if (!("eng".equals(verifyLang2))) {
                TestLog.debug(testcaseName + "Audio language set verification failed. Expected: eng, Got: " + verifyLang2);
                setResult(FAIL);
                return;
            }

            int outputMode2 = audioControl.getAudioDeviceOutputMode();
            TestLog.debug(testcaseName + "Audio Device Output Mode after setting lang eng: " + outputMode2);
            if (outputMode2 != DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS) {
                TestLog.debug(testcaseName + "Expected DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS for ENG, got: " + outputMode2);
                setResult(FAIL);
                return;
            }

            int inputAudioPref2 = audioControl.getInputAudioPreference();
            TestLog.debug(testcaseName + "Input Audio Preference after setting: " + inputAudioPref2);
            if (inputAudioPref2 != AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE) {
                TestLog.debug(testcaseName + "Input Audio Preference validation failed. Expected: " + AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE + ", Got: " + inputAudioPref2);
                setResult(FAIL);
                return;
            }

            int ddOutMode2 = audioControl.getDolbyDigitalOutputMode();
            TestLog.debug(testcaseName + "Dolby Digital Output mode after setting lang eng: " + ddOutMode2);
            if (ddOutMode2 != DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_RF) {
                TestLog.debug(testcaseName + "Dolby Digital Output Mode is NOT set to DOLBYDIGITAL_OUTPUT_RF. Current value: " + ddOutMode2);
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
        try {
            if (originalLang != null) {
                audioControl.setPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG, originalLang);
                TestLog.debug(testcaseName + "Restored Preferred Audio Language to original: " + originalLang);
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception during cleanup: " + e.getMessage());
        }
        if (!isTestResultSet()) {
            // No explicit result set, default to PASS
            TestLog.debug(testcaseName + "No explicit result set, setting PASS");
            setResult(PASS);
        }
        TestLog.debug(testcaseName + "unInit ends");
    }
}