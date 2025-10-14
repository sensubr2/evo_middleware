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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.appbase.InvalidLocatorException;

import java.io.IOException;
import java.util.Vector;

public class S21_T4_BannerSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T4_BannerSettingsTest";
    private static final int STREAM_STARTED = 1;
    private int hdServiceNumber = -1;
    private int originalBannerTime = -1;
    private ServiceSelector serviceSelector = null;
    private DisplayControl displayControl = null;
    private StreamManager streamManager = null;
    private Listener listener = null;
    private boolean streamStarted = false;

    private Vector bannerTimesToTest = new Vector();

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
        for (int i = 0; i < bannerTimesToTest.size(); i++) {
            int bannerTime = ((Integer)bannerTimesToTest.elementAt(i)).intValue();
            boolean pass = runBannerTimeScenario(bannerTime);
            allPassed = allPassed && pass;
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

        try {
            originalBannerTime = displayControl.getChannelBannerTime();
            TestLog.debug(SUITE_NAME + " Current banner time: " + originalBannerTime);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getChannelBannerTime(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }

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

        // Cleanup
        boolean cleanupSuccess = true;
        try {
            displayControl.setChannelBannerTime(originalBannerTime);
            int restoredBannerTime = displayControl.getChannelBannerTime();
            TestLog.debug(SUITE_NAME + " Restored banner time: " + restoredBannerTime);
            if (restoredBannerTime != originalBannerTime) cleanupSuccess = false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in restoring banner time: " + e.getMessage());
            e.printStackTrace();
            cleanupSuccess = false;
        }

        if (!cleanupSuccess) {
            TestLog.debug(SUITE_NAME + " Cleanup failed for banner time scenario.");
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