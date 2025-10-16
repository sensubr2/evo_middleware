/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Banner Settings
 *  File Name           :  S21_T4_BannerSettingsTest.java
 *  Description         :  L3 Test for Banner Time using DisplayControl API
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;

import java.io.IOException;
import java.util.Vector;

public class S21_T4_BannerSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T4_BannerSettingsTest";
    private static final int DEFAULT_HD_SERVICE_NUMBER = 202;
    private int hdServiceNumber = -1;
    private int originalBannerTime = -1;
    private DisplayControl displayControl = null;
    private Vector bannerTimesToTest = new Vector();

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");

        readDroidCfgParam();

        try {
            displayControl = SystemManager.getInstance().getDisplayControl();
        } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " Failed to get DisplayControl: " + e.getMessage());
            e.printStackTrace();
            return false;
        }

        TestLog.debug(SUITE_NAME + " init end");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute start");

        // Retrieve original banner time once before running scenarios
        try {
            originalBannerTime = displayControl.getChannelBannerTime();
            TestLog.debug(SUITE_NAME + " Original banner time before tests: " + originalBannerTime);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getChannelBannerTime(): " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return;
        }

        boolean allPassed = true;
        for (int i = 0; i < bannerTimesToTest.size(); i++) {
            int bannerTime = ((Integer)bannerTimesToTest.elementAt(i)).intValue();
            boolean pass = runBannerTimeScenario(bannerTime);
            allPassed = allPassed && pass;
        }

        // Restore original banner time after all scenarios
        boolean restoreSuccess = true;
        try {
            displayControl.setChannelBannerTime(originalBannerTime);
            int restoredBannerTime = displayControl.getChannelBannerTime();
            TestLog.debug(SUITE_NAME + " Restored banner time after all tests: " + restoredBannerTime);
            if (restoredBannerTime != originalBannerTime) restoreSuccess = false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in restoring banner time after all tests: " + e.getMessage());
            e.printStackTrace();
            restoreSuccess = false;
        }
        if (!restoreSuccess) {
            TestLog.debug(SUITE_NAME + " Cleanup failed after all banner time scenarios.");
            allPassed = false;
        }

        if (allPassed) {
            TestLog.debug(SUITE_NAME + " All banner time values PASSED");
            setResult(PASS);
        } else {
            TestLog.debug(SUITE_NAME + " One or more banner time values FAILED");
            setResult(FAIL);
        }

        TestLog.debug(SUITE_NAME + " execute end");
    }

    private boolean runBannerTimeScenario(int bannerTimeToSet) {
        TestLog.debug(SUITE_NAME + " BannerTimeScenario: bannerTime=" + bannerTimeToSet);

        boolean scenarioPassed = true;

        TestLog.debug(SUITE_NAME + " Banner time before set: " + originalBannerTime);

        boolean bannerSetSuccess = false;
        try {
            displayControl.setChannelBannerTime(bannerTimeToSet);
            int newBannerTime = displayControl.getChannelBannerTime();
            TestLog.debug(SUITE_NAME + " Banner time set to: " + bannerTimeToSet + ", read back: " + newBannerTime);
            bannerSetSuccess = (newBannerTime == bannerTimeToSet);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setChannelBannerTime(): " + e.getMessage());
            e.printStackTrace();
        }
        if (!bannerSetSuccess) {
            TestLog.debug(SUITE_NAME + " Banner time set verification failed.");
            scenarioPassed = false;
        }

        return scenarioPassed;
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit start");
        displayControl = null;
        TestLog.debug(SUITE_NAME + " unInit end");
    }

    private void readDroidCfgParam() {
        TestLog.debug(SUITE_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " openDroidCfgFile status: " + status);
            try {
                hdServiceNumber = droidConfig.getInteger("SETTINGS", "HD_SERVICE_NUMBER");
                TestLog.debug(SUITE_NAME + " HD_SERVICE_NUMBER read from config: " + hdServiceNumber);
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + " InvalidParameterException while reading HD_SERVICE_NUMBER: " + e.getMessage());
                hdServiceNumber = DEFAULT_HD_SERVICE_NUMBER;
            }
            bannerTimesToTest.removeAllElements();
            int i;
            for (i = 1; i <= 10; i++) {
                try {
                    int val = droidConfig.getInteger("BANNER_SETTINGS", "BANNER_TIME_" + i);
                    bannerTimesToTest.addElement(new Integer(val));
                    TestLog.debug(SUITE_NAME + " BANNER_TIME_" + i + " read from config: " + val);
                } catch (InvalidParameterException e) {
                    TestLog.debug(SUITE_NAME + " InvalidParameterException while reading BANNER_TIME_" + i + ": " + e.getMessage());
                }
            }
            status = droidConfig.closeFile();
            TestLog.debug(SUITE_NAME + " closeFile status: " + status);
        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(SUITE_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        }
    }
}