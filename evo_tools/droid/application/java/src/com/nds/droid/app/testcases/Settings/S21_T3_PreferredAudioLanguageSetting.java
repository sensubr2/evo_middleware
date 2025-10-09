/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Settings
 *  File Name           :  S21_T3_PreferredAudioLanguageSetting.java
 *  Author              :  Copilot
 *
 ****************************************************************************
 */
package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.appbase.InvalidParameterException;

public class S21_T3_PreferredAudioLanguageSetting extends TestCase {
    private final String testcaseName = "S21_T3_PreferredAudioLanguageSetting ";
    private String initialAudioLang = null;
    private String initialAudioLang2 = null;
    private boolean audioLangVerified = false;
    private String preferredAudioLanguage1 = null;
    private String preferredAudioLanguage2 = null;

    private void getPreferredAudioLanguageFromCfg() {
        try {
            com.nds.epg.droid.DroidConfig droidCfg = new com.nds.epg.droid.DroidConfig();
            droidCfg.openDroidCfgFile();
            preferredAudioLanguage1 = droidCfg.getString("SYSTEM_SETTINGS", "AUDIO_LANGUAGE_1");
            preferredAudioLanguage2 = droidCfg.getString("SYSTEM_SETTINGS", "AUDIO_LANGUAGE_2");
            droidCfg.closeFile();
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception reading AUDIO_LANGUAGE_1/2 from droid.cfg: " + e.getMessage());
        }
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        return true;
    }

    public void execute() {
        TestLog.debug(testcaseName + "execute starts");
        try {
            getPreferredAudioLanguageFromCfg();
            if (preferredAudioLanguage1 == null) {
                TestLog.debug(testcaseName + "null preferredAudioLanguage1 from droid.cfg: " );
            }
            if (preferredAudioLanguage2 == null) {
                TestLog.debug(testcaseName + "null preferredAudioLanguage2 from droid.cfg: " );
            }
            if  (preferredAudioLanguage1 == null || preferredAudioLanguage1.length() != 3)
            {
            	TestLog.debug(testcaseName + "Invalid audio language code length for preferredAudioLanguage1 from droid.cfg");
            }
            if  (preferredAudioLanguage2 == null || preferredAudioLanguage2.length() != 3)
            {
            	TestLog.debug(testcaseName + "Invalid audio language code length for preferredAudioLanguage2 from droid.cfg");
            }
            TestLog.debug(testcaseName + "Preferred Audio Language 1 from droid.cfg: " + preferredAudioLanguage1);
            TestLog.debug(testcaseName + "Preferred Audio Language 2 from droid.cfg: " + preferredAudioLanguage2);

            // Test Preferred Audio Language for both PREF1 and PREF2
            AudioControl audioControl = SystemManager.getInstance().getAudioControl();
            String currentAudioLang1 = audioControl.getPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG);
            String currentAudioLang2 = audioControl.getPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG);
            TestLog.debug(testcaseName + "Current Preferred Audio Language 1: " + currentAudioLang1);
            TestLog.debug(testcaseName + "Current Preferred Audio Language 2: " + currentAudioLang2);
            // Store initial values for revert
            initialAudioLang = currentAudioLang1;
            initialAudioLang2 = currentAudioLang2;

            // Set preferred audio language from droid.cfg if available and different from current (PREF1)
            if (preferredAudioLanguage1 != null && preferredAudioLanguage1.length() > 0
                    && !preferredAudioLanguage1.equals(currentAudioLang1)) {
                TestLog.debug(testcaseName + "Setting Preferred Audio Language 1 to (from droid.cfg): " + preferredAudioLanguage1);
                audioControl.setPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG, preferredAudioLanguage1);
            } else if (preferredAudioLanguage1 != null && preferredAudioLanguage1.equals(currentAudioLang1)) {
                TestLog.debug(testcaseName + "Preferred Audio Language 1 from droid.cfg is same as current, not setting.");
            }
            // Set preferred audio language for PREF2
            if (preferredAudioLanguage2 != null && preferredAudioLanguage2.length() > 0
                    && !preferredAudioLanguage2.equals(currentAudioLang2)) {
                TestLog.debug(testcaseName + "Setting Preferred Audio Language 2 to (from droid.cfg): " + preferredAudioLanguage2);
                audioControl.setPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG, preferredAudioLanguage2);
            } else if (preferredAudioLanguage2 != null && preferredAudioLanguage2.equals(currentAudioLang2)) {
                TestLog.debug(testcaseName + "Preferred Audio Language 2 from droid.cfg is same as current, not setting.");
            }
            SystemManager.getInstance().setAudioControl(audioControl);

            // Verify the set for both PREF1 and PREF2
            AudioControl audioControlVerify = SystemManager.getInstance().getAudioControl();
            String verifyAudioLang1 = audioControlVerify.getPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG);
            String verifyAudioLang2 = audioControlVerify.getPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG);
            TestLog.debug(testcaseName + "Verified Preferred Audio Language 1: " + verifyAudioLang1);
            TestLog.debug(testcaseName + "Verified Preferred Audio Language 2: " + verifyAudioLang2);
            if (preferredAudioLanguage1 != null && preferredAudioLanguage2 != null &&
                verifyAudioLang1.equals(preferredAudioLanguage1) && verifyAudioLang2.equals(preferredAudioLanguage2)) {
                TestLog.debug(testcaseName + "Preferred audio languages set and verified successfully for both PREF1 and PREF2.");
                audioLangVerified = true;
            } else {
                TestLog.debug(testcaseName + "Preferred audio language verification failed or not set from cfg!");
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(testcaseName + "InvalidParameterException: " + e.getMessage());
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception: " + e.getMessage());
        }
        TestLog.debug(testcaseName + "execute ends");
    }

    public void unInit() {
        TestLog.debug(testcaseName + "unInit starts");
        try {
            // Revert audio languages if they were changed
            AudioControl audioControl = SystemManager.getInstance().getAudioControl();
            boolean reverted = false;
            // PREF1
            if (initialAudioLang != null) {
                String currentAudioLang = audioControl.getPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG);
                if (!initialAudioLang.equals(currentAudioLang)) {
                    TestLog.debug(testcaseName + "Reverting Preferred Audio Language 1 to initial: " + initialAudioLang);
                    audioControl.setPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG, initialAudioLang);
                    reverted = true;
                }
            }
            // PREF2
            if (initialAudioLang2 != null) {
                String currentAudioLang2 = audioControl.getPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG);
                if (!initialAudioLang2.equals(currentAudioLang2)) {
                    TestLog.debug(testcaseName + "Reverting Preferred Audio Language 2 to initial: " + initialAudioLang2);
                    audioControl.setPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG, initialAudioLang2);
                    reverted = true;
                }
            }
            if (reverted) {
                SystemManager.getInstance().setAudioControl(audioControl);
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception during revert in unInit: " + e.getMessage());
        }
        // Set result based on verification flag
        if (audioLangVerified) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + "unInit ends");
    }
}
