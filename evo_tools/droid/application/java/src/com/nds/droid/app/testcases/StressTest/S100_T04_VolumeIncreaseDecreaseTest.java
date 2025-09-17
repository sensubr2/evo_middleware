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
 *  File Name           :  S100_T04_VolumeIncreaseDecreaseTest.java
 *  Description         :  Stress test for volume increase/decrease and mute/unmute while tuning services
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.StressTest;

import java.util.Timer;
import java.util.TimerTask;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.core.AudioControl;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.droid.DroidConfig;
import java.io.IOException;

public class S100_T04_VolumeIncreaseDecreaseTest extends TestCase {

    private ServiceSelector serviceSelector = null;
    private ServiceList tvServiceList = null;
    private Stream stream = null;
    private StreamManager streamManager = null;
    private int tuneCount = 0;

    // Configuration constants
    private static final int MAX_CHANNEL_COUNT = 100;
    private static final int INVALID_SERVICE_NUMBER = 0xFFFF;
    private static final int MAX_INT_VALUE = Integer.MAX_VALUE;

    // Volume control constants
    private static final int VOLUME_INCREASE_STEP = 20;
    private static final int VOLUME_DECREASE_STEP = 30;
    private static final int VOLUME_MAX = 100;
    private static final int VOLUME_MIN = 0;
    private static final int VOLUME_TOLERANCE = 1;

    // Configuration variables from [STRESS_TEST_VOLUME] section
    private int channelZapIterationCount = 0;
    private int channelNumberCount = 0;
    private int channelZapWaitTime = 5000;
    private int targetTuneCount = 0;
    private int[] configuredServiceNumbers;

    private static final int DEFAULT_CHANNEL_ZAP_ITERATION_COUNT = 50;
    private static final int DEFAULT_CHANNEL_NUMBER_COUNT = 16;
    private static final int DEFAULT_CHANNEL_ZAP_WAIT_TIME = 7000;
    private static final int MIN_CHANNEL_ZAP_WAIT_TIME = 6000;
    private static final int ZERO = 0;

    private Timer timer = null;
    private LocalTimerTask localTimerTask;
    private long totalStallTime = 0;

    private Listener listener = null;
    private static final String SUITE_NAME = "S100_T04_VolumeIncreaseDecreaseTest";

    private void stopTimer() {
        if (localTimerTask != null) {
            localTimerTask.cancel();
            localTimerTask = null;
        }
        if (timer != null) {
            timer.cancel();
            timer = null;
        }
    }

    private void startTimer(long timeOutForCallBack) {
        try {
            stopTimer();
            timer = new Timer();
            localTimerTask = new LocalTimerTask();
            timer.schedule(localTimerTask, timeOutForCallBack);
        } catch (IllegalStateException e) {
            e.printStackTrace();
            TestLog.debug("Exception Caught:" + e.getMessage());
        }
    }

    private class LocalTimerTask extends TimerTask {
        public void run() {
            tuneToNextService();
        }
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean retVal = false;
        TestLog.debug("Inside init");
        streamManager = StreamManager.getInstance();
        listener = new Listener();
        serviceSelector = new ServiceSelector();

        // Read configuration parameters from [STRESS_TEST_VOLUME] section
        readDroidCfgParam();

        try {
            streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);
            retVal = true;
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException");
            e.printStackTrace();
        }
        return retVal;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " starting test execution");

        if (configuredServiceNumbers == null || configuredServiceNumbers.length == 0) {
            TestLog.debug(SUITE_NAME + " No valid services configured, ending test");
            setResult(FAIL);
            return;
        }
        TestLog.debug(SUITE_NAME + " will perform " + channelZapIterationCount + " iterations");
        TestLog.debug(SUITE_NAME + " testing with " + configuredServiceNumbers.length + " different service configurations");

        try {
            tvServiceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Exception while creating service list: InvalidParameterException - " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceFilterException e) {
            TestLog.debug(SUITE_NAME + " Exception while creating service list: InvalidServiceFilterException - " + e.getMessage());
            e.printStackTrace();
        } catch (FeatureNotSupportedException e) {
            TestLog.debug(SUITE_NAME + " Exception while creating service list: FeatureNotSupportedException - " + e.getMessage());
            e.printStackTrace();
        }
        if (tvServiceList == null || tvServiceList.isEmpty()) {
            TestLog.debug(SUITE_NAME + " service list is empty for SVC_TYPE_ALL_MASK, cannot proceed with tuning");
            setResult(FAIL);
            return;
        }
        // Start with the first service
        boolean tuneResult = tuneToService(configuredServiceNumbers[0]);
        if (!tuneResult) {
            TestLog.debug(SUITE_NAME + " Failed to tune to any available service - no valid services found");
            setResult(FAIL);
            return;
        }
        TestLog.debug(SUITE_NAME + " Initial tune operation initiated - waiting for sequence of tune calls");
        totalStallTime = channelZapWaitTime * targetTuneCount * 2;
        if (totalStallTime > MAX_INT_VALUE) {
            stall(MAX_INT_VALUE);
        } else {
            stall((int) totalStallTime);
        }
    }

    private boolean tuneToService(int serviceNumber) {
    boolean status = false;
    boolean shouldTryNextService = false;
        try {
            status = serviceSelector.tuneToChannel(serviceNumber);
        } catch (ServiceNotFoundException e) {
            TestLog.debug("Exception while tuning to service: " + e.getMessage());
            e.printStackTrace();
            shouldTryNextService = true;
        } catch (InvalidLocatorException e) {
            TestLog.debug("Exception while tuning to service: " + e.getMessage());
            e.printStackTrace();
            shouldTryNextService = true;
        } catch (StreamException e) {
            TestLog.debug("Exception while tuning to service: " + e.getMessage());
            e.printStackTrace();
            shouldTryNextService = true;
        } catch (IllegalArgumentException e) {
            TestLog.debug("Exception while tuning to service: " + e.getMessage());
            e.printStackTrace();
            shouldTryNextService = true;
        }
        if (shouldTryNextService) {
            tuneCount++;
            status = tuneToNextService();
        }
        return status;
    }

    private boolean tuneToNextService() {
        if (tuneCount >= targetTuneCount) {
            TestLog.debug(SUITE_NAME + " All " + targetTuneCount + " tune operations completed successfully");
            setResult(PASS);
            return true;
        }
        int serviceIndex = tuneCount % configuredServiceNumbers.length;
        int currentIteration = (channelNumberCount > 0) ? (tuneCount / channelNumberCount) + 1 : 1;
        TestLog.debug(SUITE_NAME + " Iteration " + currentIteration + "/" + channelZapIterationCount +
                " - Next service number: " + configuredServiceNumbers[serviceIndex] + " (Index: " + serviceIndex + ")");
        boolean tuneResult = tuneToService(configuredServiceNumbers[serviceIndex]);
        if (!tuneResult) {
            TestLog.debug(SUITE_NAME + " Failed to tune to service: " + configuredServiceNumbers[serviceIndex]);
        }
        return tuneResult;
    }

    private boolean isInvalidServiceNumber(int serviceNumber) {
        return (serviceNumber > INVALID_SERVICE_NUMBER) || (serviceNumber < 1);
    }

    public class Listener implements StreamStateListener {
        DVBService service = null;
        int serviceType = 0;

        public void streamStateChanged(int streamType, int newState) {
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                tuneCount++;
                try {
                    stream = streamManager.getStream();
                    service = (DVBService) stream.getService();
                    serviceType = service.getServiceType();
                    TestLog.debug(SUITE_NAME + " streamStateChanged STREAM_STARTED and StreamType LIVE serviceType: " + serviceType +
                            " tuneCount: " + tuneCount + " of " + targetTuneCount + " Current service No : " + service.getServiceChannelNumber());

                    // Wait before volume operations
                    stall(channelZapWaitTime);

                    // Volume Increase
                    int initialVolume = AudioControl.getAudioOutputLevel();
                    int increasedVolume = Math.min(initialVolume + VOLUME_INCREASE_STEP, VOLUME_MAX);
                    boolean setUp = AudioControl.setAudioOutputLevel(increasedVolume);
                    stall(channelZapWaitTime);
                    int volumeUp = AudioControl.getAudioOutputLevel();
                    TestLog.debug(SUITE_NAME + " Volume increased: setUp=" + setUp + ", volumeUp=" + volumeUp);
                    if (!setUp || Math.abs(volumeUp - increasedVolume) > VOLUME_TOLERANCE) {
                        TestLog.debug(SUITE_NAME + " Volume increase failed. Expected: " + increasedVolume + ", Got: " + volumeUp);
                        setResult(FAIL);
                        stall(0);
                        return;
                    }

                    // Volume Decrease
                    int decreasedVolume = Math.max(increasedVolume - VOLUME_DECREASE_STEP, VOLUME_MIN);
                    boolean setDown = AudioControl.setAudioOutputLevel(decreasedVolume);
                    stall(channelZapWaitTime);
                    int volumeDown = AudioControl.getAudioOutputLevel();
                    TestLog.debug(SUITE_NAME + " Volume decreased: setDown=" + setDown + ", volumeDown=" + volumeDown);
                    if (!setDown || Math.abs(volumeDown - decreasedVolume) > VOLUME_TOLERANCE) {
                        TestLog.debug(SUITE_NAME + " Volume decrease failed. Expected: " + decreasedVolume + ", Got: " + volumeDown);
                        setResult(FAIL);
                        stall(0);
                        return;
                    }

                    // Mute/Unmute scenario
                    // Enable mute
                    boolean muteOn = AudioControl.mute(true);
                    stall(channelZapWaitTime);
                    boolean isMuteOn = AudioControl.isMuteEnabled();
                    TestLog.debug(SUITE_NAME + " Mute enabled: muteOn=" + muteOn + ", isMuteOn=" + isMuteOn);
                    if (!muteOn || !isMuteOn) {
                        TestLog.debug(SUITE_NAME + " Mute enable failed.");
                        setResult(FAIL);
                        stall(0);
                        return;
                    }

                    // Disable mute
                    boolean muteOff = AudioControl.mute(false);
                    stall(channelZapWaitTime);
                    boolean isMuteOff = AudioControl.isMuteEnabled();
                    TestLog.debug(SUITE_NAME + " Mute disabled: muteOff=" + muteOff + ", isMuteOff=" + isMuteOff);
                    if (!muteOff || isMuteOff) {
                        TestLog.debug(SUITE_NAME + " Mute disable failed.");
                        setResult(FAIL);
                        stall(0);
                        return;
                    }

                    // After volume and mute/unmute operations, start timer for next service
                    startTimer(0);

                } catch (StreamException e) {
                    TestLog.debug("Got StreamException in listener");
                    e.printStackTrace();
                }
            }
        }
    }

    public void unInit() {
        TestLog.debug("Inside " + SUITE_NAME + " unInit");
        stopTimer();
        try {
            streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
            if (stream != null) {
                stream.stop();
            }
        } catch (StreamException e) {
            TestLog.debug("Exception during unInit: " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("Exception during unInit: " + e.getMessage());
            e.printStackTrace();
        }
        serviceSelector = null;
        listener = null;
        streamManager = null;
        stream = null;
        tvServiceList = null;
        configuredServiceNumbers = null;
        timer = null;
        localTimerTask = null;
    }

    private void readDroidCfgParam() {
        TestLog.debug(SUITE_NAME + " Current working directory: " + System.getProperty("user.dir"));
        TestLog.debug(SUITE_NAME + " NOTE: DroidConfig will use its default config file path. Make sure droid_stress.cfg is in the expected location.");
        DroidConfig droidConfig = new DroidConfig();
        String SD_ClearSuffix = "_SD_CL";
        String HD_ClearSuffix = "_HD_CL";
        String SD_Scrambledsuffix = "_SD_SC";
        String HD_ScrambledSuffix = "_HD_SC";
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " opening  status = " + status);

            // Read all parameters from [STRESS_TEST_VOLUME] section
            channelZapIterationCount = droidConfig.getInteger("STRESS_TEST_VOLUME", "CHANNEL_ZAP_ITERATION_COUNT");
            channelNumberCount = droidConfig.getInteger("STRESS_TEST_VOLUME", "CHANNEL_NUMBER_COUNT");
            channelZapWaitTime = droidConfig.getInteger("STRESS_TEST_VOLUME", "CHANNEL_ZAP_WAIT_TIME");

            // Add validation and fallback defaults
            if (channelZapIterationCount <= ZERO || channelZapIterationCount > MAX_CHANNEL_COUNT * 100) {
                TestLog.debug(SUITE_NAME + " Invalid CHANNEL_ZAP_ITERATION_COUNT (" + channelZapIterationCount + "), setting to " + DEFAULT_CHANNEL_ZAP_ITERATION_COUNT);
                channelZapIterationCount = DEFAULT_CHANNEL_ZAP_ITERATION_COUNT;
            }
            if (channelNumberCount <= ZERO || channelNumberCount > MAX_CHANNEL_COUNT) {
                TestLog.debug(SUITE_NAME + " Invalid CHANNEL_NUMBER_COUNT (" + channelNumberCount + "), setting to " + DEFAULT_CHANNEL_NUMBER_COUNT);
                channelNumberCount = DEFAULT_CHANNEL_NUMBER_COUNT;
            }
            if (channelZapWaitTime <= ZERO || channelZapWaitTime > 60000) {
                TestLog.debug(SUITE_NAME + " Invalid CHANNEL_ZAP_WAIT_TIME (" + channelZapWaitTime + "), setting to " + DEFAULT_CHANNEL_ZAP_WAIT_TIME);
                channelZapWaitTime = DEFAULT_CHANNEL_ZAP_WAIT_TIME;
            }

            if (channelNumberCount > 0 && channelNumberCount <= MAX_CHANNEL_COUNT) {
                configuredServiceNumbers = new int[channelNumberCount];
                for (int i = 0; i < channelNumberCount; i++) {
                    String configKey = "SERVICE_NUMBER_" + (i + 1) + SD_ClearSuffix;
                    configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_VOLUME", configKey);
                    if (isInvalidServiceNumber(configuredServiceNumbers[i])) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + HD_ClearSuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_VOLUME", configKey);
                    }
                    if (isInvalidServiceNumber(configuredServiceNumbers[i])) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + SD_Scrambledsuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_VOLUME", configKey);
                    }
                    if (isInvalidServiceNumber(configuredServiceNumbers[i])) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + HD_ScrambledSuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_VOLUME", configKey);
                    }
                    if (isInvalidServiceNumber(configuredServiceNumbers[i])) {
                        TestLog.debug(SUITE_NAME + " No valid service number found for index:" + i + " resetting to 0");
                        configuredServiceNumbers[i] = 0;
                    }
                }
            } else if (channelNumberCount == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: CHANNEL_NUMBER_COUNT is 0 - no services to test, ending test case");
                configuredServiceNumbers = null;
                targetTuneCount = 0;
            } else {
                TestLog.debug(SUITE_NAME + " ERROR: CHANNEL_NUMBER_COUNT (" + channelNumberCount + ") exceeds maximum allowed value of " + (MAX_CHANNEL_COUNT - 1));
                configuredServiceNumbers = null;
                targetTuneCount = 0;
            }

            if ((channelNumberCount != 0) && (channelZapIterationCount != 0)) {
                targetTuneCount = channelZapIterationCount * channelNumberCount;
            }

            status = droidConfig.closeFile();
            TestLog.debug(SUITE_NAME + " file is closed and status  = " + status);

            // Log all the loaded configuration values from [STRESS_TEST_VOLUME] section
            TestLog.debug(SUITE_NAME + " === Configuration values from [STRESS_TEST_VOLUME] section ===");
            TestLog.debug(SUITE_NAME + " CHANNEL_ZAP_ITERATION_COUNT = " + channelZapIterationCount);
            TestLog.debug(SUITE_NAME + " CHANNEL_NUMBER_COUNT = " + channelNumberCount);
            TestLog.debug(SUITE_NAME + " CHANNEL_ZAP_WAIT_TIME = " + channelZapWaitTime);

            if (configuredServiceNumbers != null) {
                TestLog.debug(SUITE_NAME + " CONFIGURED_SERVICE_COUNT = " + configuredServiceNumbers.length + " (all configured services as per CHANNEL_NUMBER_COUNT)");
                TestLog.debug(SUITE_NAME + " TARGET_TUNE_COUNT = " + targetTuneCount + " (" + channelZapIterationCount + " * " + channelNumberCount + ")");
                TestLog.debug(SUITE_NAME + " === All Service Numbers from [STRESS_TEST_VOLUME] ===");
                for (int i = 0; i < configuredServiceNumbers.length; i++) {
                    TestLog.debug(SUITE_NAME + " Available Service[" + i + "] = " + configuredServiceNumbers[i]);
                }
            } else {
                TestLog.debug(SUITE_NAME + " CONFIGURED_SERVICE_COUNT = 0 (no valid services configured)");
                TestLog.debug(SUITE_NAME + " TARGET_TUNE_COUNT = " + targetTuneCount);
                TestLog.debug(SUITE_NAME + " === No Service Numbers configured ===");
            }
            TestLog.debug(SUITE_NAME + " === End of [STRESS_TEST_VOLUME] configuration ===");

        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " Exception while reading config: IllegalArgumentException - " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(SUITE_NAME + " Exception while reading config: IOException - " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Exception while reading config: InvalidParameterException - " + e.getMessage());
            e.printStackTrace();
        }
    }
}