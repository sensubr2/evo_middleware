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
 *  File Name           :  S21_T2_DisplayLanguageSetting.java
 *  Author              :  Copilot
 *
 ****************************************************************************
 */
package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.appbase.InvalidParameterException;

public class S21_T2_DisplayLanguageSetting extends TestCase {
    private final String testcaseName = "S21_T2_DisplayLanguageSetting ";
    private String initialDisplayLang = null;
    private boolean displayLangVerified = false;

    private String getDisplayLanguageFromCfg() {
        String displayLanguage = null;
        try {
            com.nds.epg.droid.DroidConfig droidCfg = new com.nds.epg.droid.DroidConfig();
            droidCfg.openDroidCfgFile();
            displayLanguage = droidCfg.getString("SYSTEM_SETTINGS", "DISPLAY_LANGUAGE");
            droidCfg.closeFile();
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception reading display language from droid.cfg: " + e.getMessage());
        }
        return displayLanguage;
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        return true;
    }

    public void execute() {
        TestLog.debug(testcaseName + "execute starts");
        try {
            String displayLanguage = getDisplayLanguageFromCfg();
            if  (displayLanguage == null || displayLanguage.length() != 3)
            {
            	TestLog.debug(testcaseName + "Invalid display language code length (expected 3 characters). Display Language from droid.cfg: " + displayLanguage);
            }
            TestLog.debug(testcaseName + "Display Language from droid.cfg: " + displayLanguage);

            // Test Display Language
            DisplayControl displayControl = SystemManager.getInstance().getDisplayControl();
            String currentDisplayLang = displayControl.getDisplayLanguage();
            TestLog.debug(testcaseName + "Current Display Language: " + currentDisplayLang);
            // Store initial value for revert
            initialDisplayLang = currentDisplayLang;

            // Set display language from droid.cfg if available and different from current
            if (displayLanguage != null && displayLanguage.length() > 0
                    && !displayLanguage.equals(currentDisplayLang)) {
                TestLog.debug(testcaseName + "Setting Display Language to (from droid.cfg): " + displayLanguage);
                displayControl.setDisplayLanguage(displayLanguage);
                SystemManager.getInstance().setDisplayControl(displayControl);
            } else if (displayLanguage != null && displayLanguage.equals(currentDisplayLang)) {
                TestLog.debug(testcaseName + "Display Language from droid.cfg is same as current, not setting.");
            }

            // Verify the set
            DisplayControl displayControlVerify = SystemManager.getInstance().getDisplayControl();
            String verifyDisplayLang = displayControlVerify.getDisplayLanguage();
            TestLog.debug(testcaseName + "Verified Display Language: " + verifyDisplayLang);
            if (displayLanguage != null && verifyDisplayLang.equals(displayLanguage)) {
                TestLog.debug(testcaseName + "Display language set and verified successfully.");
                displayLangVerified = true;
            } else {
                TestLog.debug(testcaseName + "Display language verification failed or not set from cfg!");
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
            // Revert display language if it was changed
            if (initialDisplayLang != null) {
                DisplayControl displayControl = SystemManager.getInstance().getDisplayControl();
                String currentDisplayLang = displayControl.getDisplayLanguage();
                if (!initialDisplayLang.equals(currentDisplayLang)) {
                    TestLog.debug(testcaseName + "Reverting Display Language to initial: " + initialDisplayLang);
                    displayControl.setDisplayLanguage(initialDisplayLang);
                    SystemManager.getInstance().setDisplayControl(displayControl);
                }
            }
        } catch (Exception e) {
            TestLog.debug(testcaseName + "Exception during revert in unInit: " + e.getMessage());
        }
        // Set result based on verification flag
        if (displayLangVerified) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + "unInit ends");
    }
}
