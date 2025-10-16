/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Reminder PopUp Settings
 *  File Name           :  S21_T5_ReminderPopUpSettingsTest.java
 *  Description         :  L3 Test for Auto Tune Option and Event Reminder Notification Time using VideoControl and DisplayControl APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;

import java.io.IOException;
import java.util.Vector;

public class S21_T5_ReminderPopUpSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T5_ReminderPopUpSettingsTest";
    private static final int AUTO_TUNE_OPTION_ENABLED = 1;
    private int hdServiceNumber = -1;
    private int originalAutoTuneOption = -1;
    private int originalEventReminderTime = -1;
    private DisplayControl displayControl = null;
    private VideoControl videoControl = null;
    private Vector autoTuneTimesToTest = new Vector();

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
        try {
            videoControl = SystemManager.getInstance().getVideoControl();
        } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " Failed to get VideoControl: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
        TestLog.debug(SUITE_NAME + " init end");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute start");

        boolean allPassed = true;
        for (int j = 0; j < autoTuneTimesToTest.size(); j++) {
            int autoTuneTime = ((Integer)autoTuneTimesToTest.elementAt(j)).intValue();
            boolean pass = runAutoTuneTimeScenario(autoTuneTime);
            allPassed = allPassed && pass;
        }

        if (allPassed) {
            TestLog.debug(SUITE_NAME + " All auto tune time values PASSED");
            setResult(PASS);
        } else {
            TestLog.debug(SUITE_NAME + " One or more auto tune time values FAILED");
            setResult(FAIL);
        }

        TestLog.debug(SUITE_NAME + " execute end");
    }

    private boolean runAutoTuneTimeScenario(int autoTuneTimeToSet) {
        TestLog.debug(SUITE_NAME + " AutoTuneTimeScenario: autoTuneTime=" + autoTuneTimeToSet);

        boolean scenarioPassed = true;

        try {
            originalAutoTuneOption = videoControl.getAutoTuneOption();
            TestLog.debug(SUITE_NAME + " Current auto tune option: " + originalAutoTuneOption);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getAutoTuneOption(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }

        boolean autoTuneSetSuccess = true;
        try {
            if (originalAutoTuneOption != AUTO_TUNE_OPTION_ENABLED) {
                videoControl.setAutoTuneOption(AUTO_TUNE_OPTION_ENABLED);
                int newAutoTuneOption = videoControl.getAutoTuneOption();
                TestLog.debug(SUITE_NAME + " Auto tune option set to: " + AUTO_TUNE_OPTION_ENABLED + ", read back: " + newAutoTuneOption);
                autoTuneSetSuccess = (newAutoTuneOption == AUTO_TUNE_OPTION_ENABLED);
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setAutoTuneOption(): " + e.getMessage());
            e.printStackTrace();
            autoTuneSetSuccess = false;
        }
        if (!autoTuneSetSuccess) {
            TestLog.debug(SUITE_NAME + " Auto tune set verification failed.");
            scenarioPassed = false;
        }

        try {
            originalEventReminderTime = displayControl.getEventReminderNotificationTime();
            TestLog.debug(SUITE_NAME + " Current event reminder notification time: " + originalEventReminderTime);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getEventReminderNotificationTime(): " + e.getMessage());
            e.printStackTrace();
            scenarioPassed = false;
        }

        boolean eventReminderSetSuccess = false;
        try {
            displayControl.setEventReminderNotificationTime(autoTuneTimeToSet);
            int newEventReminderTime = displayControl.getEventReminderNotificationTime();
            TestLog.debug(SUITE_NAME + " Event reminder notification time set to: " + autoTuneTimeToSet + ", read back: " + newEventReminderTime);
            eventReminderSetSuccess = (newEventReminderTime == autoTuneTimeToSet);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setEventReminderNotificationTime(): " + e.getMessage());
            e.printStackTrace();
        }
        if (!eventReminderSetSuccess) {
            TestLog.debug(SUITE_NAME + " Event reminder notification time set verification failed.");
            scenarioPassed = false;
        }

        // Cleanup
        boolean cleanupSuccess = true;
        try {
            videoControl.setAutoTuneOption(originalAutoTuneOption);
            int restoredAutoTuneOption = videoControl.getAutoTuneOption();
            TestLog.debug(SUITE_NAME + " Restored auto tune option: " + restoredAutoTuneOption);
            if (restoredAutoTuneOption != originalAutoTuneOption) cleanupSuccess = false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in restoring auto tune option: " + e.getMessage());
            e.printStackTrace();
            cleanupSuccess = false;
        }
        try {
            displayControl.setEventReminderNotificationTime(originalEventReminderTime);
            int restoredEventReminderTime = displayControl.getEventReminderNotificationTime();
            TestLog.debug(SUITE_NAME + " Restored event reminder notification time: " + restoredEventReminderTime);
            if (restoredEventReminderTime != originalEventReminderTime) cleanupSuccess = false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in restoring event reminder notification time: " + e.getMessage());
            e.printStackTrace();
            cleanupSuccess = false;
        }

        if (!cleanupSuccess) {
            TestLog.debug(SUITE_NAME + " Cleanup failed for auto tune time scenario.");
            scenarioPassed = false;
        }

        return scenarioPassed;
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit start");
        displayControl = null;
        videoControl = null;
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
                hdServiceNumber = 202;
            }
            autoTuneTimesToTest.removeAllElements();
            int i;
            for (i = 1; i <= 6; i++) {
                try {
                    int val = droidConfig.getInteger("BANNER_SETTINGS", "AUTO_TUNE_TIME_" + i);
                    autoTuneTimesToTest.addElement(new Integer(val));
                    TestLog.debug(SUITE_NAME + " AUTO_TUNE_TIME_" + i + " read from config: " + val);
                } catch (InvalidParameterException e) {
                    TestLog.debug(SUITE_NAME + " InvalidParameterException while reading AUTO_TUNE_TIME_" + i + ": " + e.getMessage());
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

