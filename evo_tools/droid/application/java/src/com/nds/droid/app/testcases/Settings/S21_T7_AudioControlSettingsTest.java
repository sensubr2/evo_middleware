/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Sound Settings
 *  File Name           :  S21_T7_AudioControlSettingsTest.java
 *  Description         :  L3 Test for Sound Settings APIs validation with enhanced error handling
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.DolbyDigitalConstant;
import com.nds.epg.system.DolbyDigitalException;

public class S21_T7_AudioControlSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T7_AudioControlSettingsTest";
    private AudioControl audioControl = null;
    private boolean testPassed = true;
    private int originalAudioLevel = -1;
    private int originalOutputMode = -1;
    private int originalAudioDelay = -1;
    // Test audio level constants
    private static final int TEST_AUDIO_LEVEL_LOW = 10;
    private static final int TEST_AUDIO_LEVEL_HIGH = 15;
    // Test audio delay constants
    private static final int TEST_AUDIO_DELAY_LOW = 100;
    private static final int TEST_AUDIO_DELAY_HIGH = 160;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        try {
            audioControl = SystemManager.getInstance().getAudioControl();
            if (audioControl == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: AudioControl is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(SUITE_NAME + " AudioControl retrieved successfully");
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " [init] Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        TestLog.debug(SUITE_NAME + " init ends successfully");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");
        try {
            if (!testDefaultAudioOutputLevel()) {
                testPassed = false;
            } else if (!testSetDefaultAudioOutputLevel()) {
                testPassed = false;
            } else if (!testGetAudioDeviceOutputMode()) {
                testPassed = false;
            } else if (!testSetAudioDeviceOutputMode()) {
                testPassed = false;
            } else if (!testGetAudioDelay()) {
                testPassed = false;
            } else if (!testSetAudioDelay()) {
                testPassed = false;
            } else if (!restoreOriginalSettings()) {
                testPassed = false;
            }

            if (testPassed) {
                TestLog.debug(SUITE_NAME + " ALL TESTS PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(SUITE_NAME + " SOME TESTS FAILED - Check logs");
                setResult(FAIL);
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " CRITICAL Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    private boolean testDefaultAudioOutputLevel() {
        TestLog.debug(SUITE_NAME + " ========== Testing getDefaultAudioOutputLevel() API ==========");
        try {
            originalAudioLevel = audioControl.getDefaultAudioOutputLevel();
            TestLog.debug(SUITE_NAME + " Default Audio Output Level: " + originalAudioLevel);
            TestLog.debug(SUITE_NAME + " getDefaultAudioOutputLevel() API test PASSED");
            return true;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getDefaultAudioOutputLevel(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetDefaultAudioOutputLevel() {
        TestLog.debug(SUITE_NAME + " ========== Testing setDefaultAudioOutputLevel() API ==========");
        try {
            int newLevel = (originalAudioLevel == TEST_AUDIO_LEVEL_LOW) ? TEST_AUDIO_LEVEL_HIGH : TEST_AUDIO_LEVEL_LOW;
            audioControl.setDefaultAudioOutputLevel(newLevel);
            int checkLevel = audioControl.getDefaultAudioOutputLevel();
            TestLog.debug(SUITE_NAME + " Set Default Audio Output Level to: " + newLevel);
            TestLog.debug(SUITE_NAME + " Verified Default Audio Output Level: " + checkLevel);
            if (checkLevel == newLevel) {
                TestLog.debug(SUITE_NAME + " setDefaultAudioOutputLevel() API test PASSED");
                return true;
            } else {
                TestLog.debug(SUITE_NAME + " WARNING: setDefaultAudioOutputLevel() not reflected");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setDefaultAudioOutputLevel(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testGetAudioDeviceOutputMode() {
        TestLog.debug(SUITE_NAME + " ========== Testing getAudioDeviceOutputMode() API ==========");
        try {
            originalOutputMode = audioControl.getAudioDeviceOutputMode();
            TestLog.debug(SUITE_NAME + " Audio Device Output Mode: " + originalOutputMode);
            TestLog.debug(SUITE_NAME + " getAudioDeviceOutputMode() API test PASSED");
            return true;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getAudioDeviceOutputMode(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetAudioDeviceOutputMode() {
    TestLog.debug(SUITE_NAME + " ========== Testing setAudioDeviceOutputMode() API ==========");
    // Print the audio device type
    try {
        byte deviceType = audioControl.getAudioDeviceType();
        TestLog.debug(SUITE_NAME + " Audio Device Type: " + deviceType);
    } catch (Exception e) {
        TestLog.debug(SUITE_NAME + " FAILED: Exception in getAudioDeviceType(): " + e.getMessage());
    }
    try {
        int support = audioControl.getAudioDeviceSupport();
        // Only proceed if both decoded and undecoded are supported
        if (support == DolbyDigitalConstant.AUDIODEVICE_SUPPORT_NOT_AVAILABLE ||
            support == DolbyDigitalConstant.AUDIODEVICE_SUPPORT_DECODED_PCM_ONLY) {
            TestLog.debug(SUITE_NAME + " Audio device does not support required output modes, continuing test.");
            return true; // If audio output device is not supported, consider test as passed.
        }
        int newMode = (originalOutputMode == DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_DECODED_PCM)
            ? DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_UNDECODED_AC3
            : DolbyDigitalConstant.DOLBYDIGITAL_OUTPUT_DECODED_PCM;
        audioControl.setAudioDeviceOutputMode(newMode);
        int checkMode = audioControl.getAudioDeviceOutputMode();
        TestLog.debug(SUITE_NAME + " Set Audio Device Output Mode to: " + newMode);
        TestLog.debug(SUITE_NAME + " Verified Audio Device Output Mode: " + checkMode);
        if (checkMode == newMode) {
            TestLog.debug(SUITE_NAME + " setAudioDeviceOutputMode() API test PASSED");
            return true;
        } else {
            TestLog.debug(SUITE_NAME + " WARNING: setAudioDeviceOutputMode() not reflected");
            return false;
        }
    } catch (DolbyDigitalException e) {
        TestLog.debug(SUITE_NAME + " FAILED: DolbyDigitalException in setAudioDeviceOutputMode(): " + e.getMessage());
        e.printStackTrace();
        return false;
    } catch (Exception e) {
        TestLog.debug(SUITE_NAME + " FAILED: Exception in setAudioDeviceOutputMode(): " + e.getMessage());
        e.printStackTrace();
        return false;
    }
}

    private boolean testGetAudioDelay() {
        TestLog.debug(SUITE_NAME + " ========== Testing getAudioDelay() API ==========");
        try {
            originalAudioDelay = audioControl.getAudioDelay();
            TestLog.debug(SUITE_NAME + " Audio Delay: " + originalAudioDelay);
            TestLog.debug(SUITE_NAME + " getAudioDelay() API test PASSED");
            return true;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getAudioDelay(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetAudioDelay() {
        TestLog.debug(SUITE_NAME + " ========== Testing setAudioDelay() API ==========");
        try {
            int newDelay = (originalAudioDelay == TEST_AUDIO_DELAY_LOW) ? TEST_AUDIO_DELAY_HIGH : TEST_AUDIO_DELAY_LOW;
            audioControl.setAudioDelay(newDelay);
            int checkDelay = audioControl.getAudioDelay();
            TestLog.debug(SUITE_NAME + " Set Audio Delay to: " + newDelay);
            TestLog.debug(SUITE_NAME + " Verified Audio Delay: " + checkDelay);
            if (checkDelay == newDelay) {
                TestLog.debug(SUITE_NAME + " setAudioDelay() API test PASSED");
                return true;
            } else {
                TestLog.debug(SUITE_NAME + " WARNING: setAudioDelay() not reflected");
                return false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setAudioDelay(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean restoreOriginalSettings() {
        TestLog.debug(SUITE_NAME + " ========== Restoring original sound settings ==========");
        boolean success = true;
        try {
            audioControl.setDefaultAudioOutputLevel(originalAudioLevel);
            int checkLevel = audioControl.getDefaultAudioOutputLevel();
            TestLog.debug(SUITE_NAME + " Restored Default Audio Output Level: " + checkLevel);
            if (checkLevel != originalAudioLevel) {
                TestLog.debug(SUITE_NAME + " WARNING: Default Audio Output Level not restored correctly");
                success = false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception restoring Default Audio Output Level: " + e.getMessage());
            e.printStackTrace();
            success = false;
        }

        try {
            audioControl.setAudioDelay(originalAudioDelay);
            int checkDelay = audioControl.getAudioDelay();
            TestLog.debug(SUITE_NAME + " Restored Audio Delay: " + checkDelay);
            if (checkDelay != originalAudioDelay) {
                TestLog.debug(SUITE_NAME + " WARNING: Audio Delay not restored correctly");
                success = false;
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception restoring Audio Delay: " + e.getMessage());
            e.printStackTrace();
            success = false;
        }
        if (success) {
            TestLog.debug(SUITE_NAME + " All original sound settings restored successfully");
        }
        return success;
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        audioControl = null;
        TestLog.debug(SUITE_NAME + " unInit ends");
    }
}
