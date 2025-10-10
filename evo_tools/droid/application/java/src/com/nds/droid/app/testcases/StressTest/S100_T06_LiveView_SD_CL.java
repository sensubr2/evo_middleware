package com.nds.droid.app.testcases.StressTest;

import java.util.Timer;
import java.util.TimerTask;
import java.io.IOException;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.droid.DroidConfig;

public class S100_T06_LiveView_SD_CL extends TestCase {

    private static final String SUITE_NAME = "S100_T06_LiveView_SD_CL";

    // Managers / helpers
    private ServiceSelector serviceSelector = null;
    private StreamManager streamManager = null;
    private SystemManager systemManager = null;

    private Stream stream = null;
    private Listener listener = null;

    // Configuration constants
    private static final int INVALID_SERVICE_NUMBER = 0xFFFF;
    private static final int MAX_INT_VALUE = Integer.MAX_VALUE;

    // Configuration variables from [STRESS_TEST_LIVE_VIEWING_SD_CL]
    private int channelNumberCount = 0;
    private int configuredServiceNumber = 0;
    private int liveViewingWaitTimeMins = 5; // default

    // Timer
    private Timer timer = null;
    private LiveViewTimerTask liveViewTimerTask = null;

    // State
    private boolean isTimerStarted = false;

    private void stopTimer() {
        if (liveViewTimerTask != null) {
            liveViewTimerTask.cancel();
            liveViewTimerTask = null;
        }
        if (timer != null) {
            timer.cancel();
            timer = null;
        }
        isTimerStarted = false;
    }

    private void startLiveViewTimer(long timeOutForCallBack, String phase) {
        TestLog.debug(SUITE_NAME + " Starting " + phase + " timer for " + timeOutForCallBack + " ms");
        try {
            stopTimer();
            timer = new Timer();
            liveViewTimerTask = new LiveViewTimerTask();
            timer.schedule(liveViewTimerTask, timeOutForCallBack);
            isTimerStarted = true;
        } catch (IllegalStateException e) {
            e.printStackTrace();
            TestLog.debug(SUITE_NAME + " Exception Caught:" + e.getMessage());
        }
    }

    private class LiveViewTimerTask extends TimerTask {
        public void run() {
            TestLog.debug(SUITE_NAME + " Live view timer expired - performing verification");
            try {
                // Verify STB mode and current service
                int currentMode = systemManager.getSTBOperatingMode();
                TestLog.debug(SUITE_NAME + " Current STB operating mode: " + currentMode);

                stream = streamManager.getStream();
                if (stream == null) {
                    TestLog.debug(SUITE_NAME + " No active stream available at timer expiry");
                    setResult(FAIL);
                } else {
                    DVBService service = (DVBService) stream.getService();
                    int currentServiceNumber = service.getServiceChannelNumber();

                    if ((currentMode == SystemManager.OPERATING_MODE_NORMAL) &&
                            (currentServiceNumber == configuredServiceNumber)) {
                        TestLog.debug(SUITE_NAME + " SUCCESS - STB NORMAL and service verified: " + currentServiceNumber);
                        setResult(PASS);
                    } else {
                        TestLog.debug(SUITE_NAME + " FAILED - Verification failed. Expected mode: " +
                                SystemManager.OPERATING_MODE_NORMAL + " actual mode: " + currentMode +
                                ", expected service: " + configuredServiceNumber + " actual service: " + currentServiceNumber);
                        setResult(FAIL);
                    }
                }
            } catch (PersistentStoreException e) {
                TestLog.debug(SUITE_NAME + " PersistentStoreException during verification: " + e.getMessage());
                e.printStackTrace();
                setResult(FAIL);
            } catch (StreamException e) {
                TestLog.debug(SUITE_NAME + " StreamException during verification: " + e.getMessage());
                e.printStackTrace();
                setResult(FAIL);
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + " Exception during verification: " + e.getMessage());
                e.printStackTrace();
                setResult(FAIL);
            } finally {
                stopTimer();
                stall(0);
            }
        }
    }

    /**
     * Ensures STB is in OPERATING_MODE_NORMAL
     */
    private boolean ensureSTBNormalMode() {
        boolean result = false;
        try {
            int currentMode = systemManager.getSTBOperatingMode();
            TestLog.debug(SUITE_NAME + " Current STB operating mode: " + currentMode);
            if (currentMode != SystemManager.OPERATING_MODE_NORMAL) {
                TestLog.debug(SUITE_NAME + " STB not in OPERATING_MODE_NORMAL, attempting to set to normal mode");
                systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
                if (systemManager.getSTBOperatingMode() != SystemManager.OPERATING_MODE_NORMAL) {
                    TestLog.debug(SUITE_NAME + " Failed to set STB to OPERATING_MODE_NORMAL");
                } else {
                    TestLog.debug(SUITE_NAME + " Successfully set STB to OPERATING_MODE_NORMAL");
                    result = true;
                }
            } else {
                TestLog.debug(SUITE_NAME + " STB already in OPERATING_MODE_NORMAL");
                result = true;
            }
        } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " PersistentStoreException checking/setting STB operating mode: " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " InvalidParameterException checking/setting STB operating mode: " + e.getMessage());
            e.printStackTrace();
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception checking/setting STB operating mode: " + e.getMessage());
            e.printStackTrace();
        }
        return result;
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean retVal = false;

        TestLog.debug(SUITE_NAME + " Inside init");
        streamManager = StreamManager.getInstance();
        systemManager = SystemManager.getInstance();
        listener = new Listener();
        serviceSelector = new ServiceSelector();

        // Read configuration parameters from droid.cfg
        readDroidCfgParam();

        // Validate configuration
        if (configuredServiceNumber <= 0 || configuredServiceNumber > INVALID_SERVICE_NUMBER) {
            TestLog.debug(SUITE_NAME + " Invalid service number configured: " + configuredServiceNumber);
            setResult(FAIL);
        } else {
            // Verify STB is in normal operating mode before proceeding
            if (!ensureSTBNormalMode()) {
                TestLog.debug(SUITE_NAME + " Failed to ensure STB is in normal mode during init");
                setResult(FAIL);
            } else {
                try {
                    streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);
                    retVal = true;
                } catch (InvalidParameterException e) {
                    TestLog.debug(SUITE_NAME + " InvalidParameterException registering stream listener: " + e.getMessage());
                    e.printStackTrace();
                    setResult(FAIL);
                }
            }
        }
        return retVal;
    }

    public void execute() {
        boolean tuneResult = false;
        boolean success = false;

        TestLog.debug(SUITE_NAME + " starting test execution");
        TestLog.debug(SUITE_NAME + " will test service: " + configuredServiceNumber);
        TestLog.debug(SUITE_NAME + " live viewing duration: " + liveViewingWaitTimeMins + " minutes");

        tuneResult = tunetoService(configuredServiceNumber);

        if (!tuneResult) {
            TestLog.debug(SUITE_NAME + " Failed to tune to service: " + configuredServiceNumber);
            setResult(FAIL);
        } else {
            TestLog.debug(SUITE_NAME + " Initial tune operation initiated - waiting for stream state");
            success = true;
        }

        if (success) {
            // Stall for the expected timer + some buffer so the test runner doesn't finish early
            long totalStallTime = ((long) liveViewingWaitTimeMins * 60 * 1000) + 30000;
            if (totalStallTime > MAX_INT_VALUE) {
                stall(MAX_INT_VALUE);
            } else {
                stall((int) totalStallTime);
            }
        }
    }

    private boolean tunetoService(int serviceNumber) {
        boolean status = false;

        try {
            status = serviceSelector.tuneToChannel(serviceNumber);
        } catch (ServiceNotFoundException e) {
            TestLog.debug(SUITE_NAME + " ServiceNotFoundException");
            e.printStackTrace();
        } catch (InvalidLocatorException e) {
            TestLog.debug(SUITE_NAME + " InvalidLocatorException");
            e.printStackTrace();
        } catch (StreamException e) {
            TestLog.debug(SUITE_NAME + " StreamException");
            e.printStackTrace();
        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " IllegalArgumentException");
            e.printStackTrace();
        }

        return status;
    }

    public class Listener implements StreamStateListener {
        public void streamStateChanged(int streamType, int newState) {
            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                try {
                    TestLog.debug(SUITE_NAME + " streamStateChanged STREAM_STARTED and StreamType LIVE");

                    if (!isTimerStarted) {
                        TestLog.debug(SUITE_NAME + " First live stream start - starting live viewing timer");
                        long waitMs = (long) liveViewingWaitTimeMins * 60 * 1000;
                        startLiveViewTimer(waitMs, "live viewing");
                    } else {
                        TestLog.debug(SUITE_NAME + " Stream started but timer already running");
                    }

                } catch (Exception e) {
                    TestLog.debug(SUITE_NAME + " Got Exception in listener: " + e.getMessage());
                    e.printStackTrace();
                    setResult(FAIL);
                    stall(0);
                }
            }
        }
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " Inside unInit");

        // Stop and cleanup timer resources first
        stopTimer();

        // Ensure STB is in normal mode
        if (systemManager != null) {
            if (!ensureSTBNormalMode()) {
                TestLog.debug(SUITE_NAME + " Warning: Failed to ensure STB is in normal mode during cleanup");
            }
        }

        try {
            streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
            if (stream != null) {
                stream.stop();
            }
        } catch (StreamException e) {
            TestLog.debug(SUITE_NAME + " Got StreamException");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " Got InvalidParameterException");
            e.printStackTrace();
        }

        // Cleanup
        serviceSelector = null;
        listener = null;
        streamManager = null;
        systemManager = null;
        stream = null;
        timer = null;
        liveViewTimerTask = null;
    }

    private void readDroidCfgParam() {
        DroidConfig droidConfig = new DroidConfig();
        String SD_ClearSuffix = "_SD_CL";

        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " opening status = " + status);

            channelNumberCount = droidConfig.getInteger("STRESS_TEST_LIVE_VIEWING_SD_CL", "CHANNEL_NUMBER_COUNT");
            liveViewingWaitTimeMins = droidConfig.getInteger("STRESS_TEST_LIVE_VIEWING_SD_CL", "LIVE_VIEWING_WAIT_TIME_MINS");

            if (channelNumberCount <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: CHANNEL_NUMBER_COUNT is set to " + channelNumberCount + " - using default value of 1");
                channelNumberCount = 1;
            }

            if (liveViewingWaitTimeMins <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: LIVE_VIEWING_WAIT_TIME_MINS is set to " + liveViewingWaitTimeMins + " - using default value of 5 minutes");
                liveViewingWaitTimeMins = 5;
            }

            if (channelNumberCount > 0) {
                String configKey = "SERVICE_NUMBER_1" + SD_ClearSuffix;
                configuredServiceNumber = droidConfig.getInteger("STRESS_TEST_LIVE_VIEWING_SD_CL", configKey);

                if (configuredServiceNumber > INVALID_SERVICE_NUMBER || configuredServiceNumber < 1) {
                    TestLog.debug(SUITE_NAME + " WARNING: Configured service number out of range - using default 1");
                    configuredServiceNumber = 1;
                }
            } else {
                configuredServiceNumber = 1;
            }

            status = droidConfig.closeFile();
            TestLog.debug(SUITE_NAME + " file is closed and status = " + status);

            TestLog.debug(SUITE_NAME + " Loaded configuration: CHANNEL_NUMBER_COUNT=" + channelNumberCount +
                    ", SERVICE_NUMBER_1_SD_CL=" + configuredServiceNumber +
                    ", LIVE_VIEWING_WAIT_TIME_MINS=" + liveViewingWaitTimeMins);

        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " IllegalArgumentException reading droid cfg: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e1) {
            TestLog.debug(SUITE_NAME + " IOException reading droid cfg: " + e1.getMessage());
            e1.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " InvalidParameterException reading droid cfg: " + e.getMessage());
            e.printStackTrace();
        }
    }
}