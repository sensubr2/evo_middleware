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
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.appbase.InvalidLocatorException;

import java.io.IOException;
import java.util.Vector;

public class S21_T5_ReminderPopUpSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T5_ReminderPopUpSettingsTest";
    private static final int STREAM_STARTED = 1;
    private int hdServiceNumber = -1;
    private int originalAutoTuneOption = -1;
    private int originalEventReminderTime = -1;
    private ServiceSelector serviceSelector = null;
    private DisplayControl displayControl = null;
    private VideoControl videoControl = null;
    private StreamManager streamManager = null;
    private Listener listener = null;
    private boolean streamStarted = false;

    private Vector autoTuneTimesToTest = new Vector();

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        serviceSelector = new ServiceSelector();
        streamManager = StreamManager.getInstance();
        listener = new Listener();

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
        try {
            streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Failed to register stream listener: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
        TestLog.debug(SUITE_NAME + " init end");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute start");
        TestLog.debug(SUITE_NAME + " Tuning to service: " + hdServiceNumber);

        if (!tuneToService(hdServiceNumber)) {
            TestLog.debug(SUITE_NAME + " Failed to tune to service: " + hdServiceNumber);
            setResult(FAIL);
            return;
        }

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
            if (originalAutoTuneOption != 1) {
                videoControl.setAutoTuneOption(1);
                int newAutoTuneOption = videoControl.getAutoTuneOption();
                TestLog.debug(SUITE_NAME + " Auto tune option set to: 1, read back: " + newAutoTuneOption);
                autoTuneSetSuccess = (newAutoTuneOption == 1);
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
        try {
            streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception during unInit: " + e.getMessage());
            e.printStackTrace();
        }
        serviceSelector = null;
        displayControl = null;
        videoControl = null;
        streamManager = null;
        listener = null;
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

    private boolean tuneToService(int serviceNumber) {
        try {
            boolean tuneResult = serviceSelector.tuneToChannel(serviceNumber);
            if (tuneResult) {
                TestLog.debug(SUITE_NAME + " Service tuned successfully to channel: " + serviceNumber);
            } else {
                TestLog.debug(SUITE_NAME + " Service tuning failed for channel: " + serviceNumber);
            }
            return tuneResult;
        } catch (ServiceNotFoundException e) {
            TestLog.debug(SUITE_NAME + " ServiceNotFoundException: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (InvalidLocatorException e) {
            TestLog.debug(SUITE_NAME + " InvalidLocatorException: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (StreamException e) {
            TestLog.debug(SUITE_NAME + " StreamException: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " IllegalArgumentException: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private void waitForStreamStarted(int timeoutMs) {
        int waited = 0;
        int interval = 200;
        while (!streamStarted && waited < timeoutMs) {
            try {
                Thread.sleep(interval);
            } catch (InterruptedException e) {
            }
            waited += interval;
        }
    }

    private class Listener implements StreamStateListener {
        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug(SUITE_NAME + " streamStateChanged: streamType=" + streamType + ", newState=" + newState);
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                streamStarted = true;
                TestLog.debug(SUITE_NAME + " Stream started for service.");
            }
        }
    }
}

