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
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.droid.DroidConfig;
import java.io.IOException;

/* This test case tune to different services with all service types*/
public class S100_T01_ChannelZapTest extends TestCase {

    /** The service selector. */
    private ServiceSelector serviceSelector = null;
    private ServiceList tvServiceList = null;

    private Stream stream = null;

    /** The streammanager. */
    private StreamManager streamManager = null;
    private int tuneCount = 0;

    // Configuration constants
    private static final int MAX_CHANNEL_COUNT = 100;

    private static final int INVALID_SERVICE_NUMBER = 0xFFFF;

    private static final int MAX_INT_VALUE = Integer.MAX_VALUE;

    // Configuration variables from [STRESS_TEST_TUNE] section
    private int channelZapIterationCount = 0;
    private int channelNumberCount = 0;
    private int channelZapWaitTime = 5000; // Default wait time in milliseconds
    private int targetTuneCount = 0; // Total target tune count (channelZapIterationCount * channelNumberCount)

    // Service numbers from STRESS_TEST_TUNE section
    private int[] configuredServiceNumbers;

    /** The listener. */
    Listener listener = null;
    private static final String SUITE_NAME = "S100_T01_ChannelZapTest";

    /**
     * 
     * This method has to implemented to receive notifications from test cases &
     * test suites Window - Preferences - Java - Code Style - Code Templates
     */
    /** The timer. */
    private Timer timer = null;

    /** The l t task. */
    private LocalTimerTask localTimerTask;

    private long totalStallTime = 0;

    /**
     * Stops the timer and performs proper cleanup to prevent memory leaks
     */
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

    /**
     * Start timer.
     * 
     * @param timeOutForCallBack
     *            the time out for call back
     * 
     * @return the int
     */
    private void startTimer(long timeOutForCallBack) {
        //TestLog.debug("Asking for timer " + " Time Out:" + timeOutForCallBack);
        try {
            // Use stopTimer() for proper cleanup before creating new timer
            stopTimer();

            timer = new Timer();

            localTimerTask = new LocalTimerTask();
            timer.schedule(localTimerTask, timeOutForCallBack);
        } catch (IllegalStateException e) {
            e.printStackTrace();
            TestLog.debug("Exception Caught:" + e.getMessage());
        }
    }

    /**
     * The Class LocalTimerTask.
     */
    private class LocalTimerTask extends TimerTask {

        /*
         * (non-Javadoc)
         * 
         * @see java.util.TimerTask#run()
         */
        public void run() {
            //TestLog.debug("Time Out Happened");
            tuneToNextService();
        }
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean retVal = false;

        TestLog.debug("Inside init");
        streamManager = StreamManager.getInstance();
        listener = new Listener();
        serviceSelector = new ServiceSelector();

        // Read configuration parameters from droid.cfg
        readDroidCfgParam();

        try {
            streamManager.registerListener(
                    StreamListener.STREAM_STATE_LISTENER, listener);
            retVal = true;
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException");
            e.printStackTrace();
        }
        return retVal;
    }

    public void execute() {
        boolean tuneResult = false;

        TestLog.debug("S100_T01_ChannelZapTest starting test execution");

        // Check if configuration is valid before proceeding
        if (configuredServiceNumbers == null || configuredServiceNumbers.length == 0) {
            TestLog.debug("S100_T01_ChannelZapTest No valid services configured, ending test");
            setResult(FAIL);
            return;
        }
        TestLog.debug("S100_T01_ChannelZapTest will perform " + channelZapIterationCount + " iterations");
        TestLog.debug("S100_T01_ChannelZapTest testing with " + configuredServiceNumbers.length + " different service configurations");

        try {
            tvServiceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException ");
            e.printStackTrace();
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException ");
            e.printStackTrace();
        } catch (FeatureNotSupportedException e) {
            TestLog.debug("FeatureNotSupportedException ");
            e.printStackTrace();
        }
        if (tvServiceList.isEmpty()) {
            TestLog.debug("S100_T01_ChannelZapTest service list is empty for SVC_TYPE_ALL_MASK, cannot proceed with tuning");
            setResult(FAIL);
            return;
        }
        // Start with the first service - the rest will be handled in streamStateChanged
        tuneResult = tunetoService(configuredServiceNumbers[0]);

        if (!tuneResult) {
            TestLog.debug("S100_T01_ChannelZapTest Failed to tune to any available service - no valid services found");
            setResult(FAIL);
            return;
        }
        TestLog.debug("S100_T01_ChannelZapTest Initial tune operation initiated - waiting for sequence of tune calls");
        /* wait twice the estimated time, as after completion of test, this timer will be cancelled  */
        totalStallTime = channelZapWaitTime * targetTuneCount * 2;

        // If totalStallTime is greater than Integer.MAX_VALUE, then set to integer max value
        if (totalStallTime > MAX_INT_VALUE) {
            stall(MAX_INT_VALUE);
        } else {
            stall((int) totalStallTime);
        }
    }

    private boolean tunetoService(int serviceNumber) {
        boolean status = false;

        try {
            status = serviceSelector.tuneToChannel(serviceNumber);
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException ");
            e.printStackTrace();
            tuneCount++;
            tuneToNextService();
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException ");
            e.printStackTrace();
            tuneCount++;
            tuneToNextService();
        } catch (StreamException e) {
            TestLog.debug("StreamException ");
            e.printStackTrace();
            tuneCount++;
            tuneToNextService();
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException ");
            e.printStackTrace();
            tuneCount++;
            tuneToNextService();
        }

        return status;
    }

    private boolean tuneToNextService() {
        // Check if we've completed all iterations
        if (tuneCount >= targetTuneCount) {
            TestLog.debug("S100_T01_ChannelZapTest All " + targetTuneCount + " tune operations completed successfully");
            setResult(PASS);
            // cancel the wait triggered from execute()
            stall(0);
            return false; // Stop tuning
        }

        // Calculate which service to tune to based on tuneCount using modulo
        int serviceIndex = tuneCount % configuredServiceNumbers.length;

        // Calculate current iteration
        int currentIteration = (channelNumberCount > 0) ?
            (tuneCount / channelNumberCount) + 1 : 1;

        TestLog.debug("S100_T01_ChannelZapTest Iteration " + currentIteration + "/" + channelZapIterationCount + 
                      " - Next service number: " + configuredServiceNumbers[serviceIndex] + 
                      " (Index: " + serviceIndex + ")");

        boolean tuneResult = tunetoService(configuredServiceNumbers[serviceIndex]);
        if (!tuneResult) {
            TestLog.debug("S100_T01_ChannelZapTest Failed to tune to service: " + configuredServiceNumbers[serviceIndex]);
        }
        return tuneResult;
    }

    public class Listener implements StreamStateListener {

        DVBService service = null;
        int serviceType = 0;
        boolean status = true;

        /*
         * (non-Javadoc)
         *
         * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
         * int)
         */

        public void streamStateChanged(int streamType, int newState) {

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                tuneCount++;

                try {
                    stream = streamManager.getStream();
                    service = (DVBService) stream.getService();
                    serviceType = service.getServiceType();
                    TestLog.debug("S100_T01_ChannelZapTest streamStateChanged STREAM_STARTED and  StreamType LIVE serviceType: " + serviceType + " tuneCount: " + tuneCount + " of " + targetTuneCount + " Current service No : " + service.getServiceChannelNumber());

                    // Add a small delay before tuning to next service
                    startTimer(channelZapWaitTime);

                } catch (StreamException e) {
                    TestLog.debug("Got StreamException in listner");
                    e.printStackTrace();
                }

            }
        }
    }


    public void unInit() {
        TestLog.debug("Inside S100_T01_ChannelZapTest TuneApplication unInit");

        // Stop and cleanup timer resources first
        stopTimer();

        try {
            streamManager.deRegisterListener(
                    StreamListener.STREAM_STATE_LISTENER, listener);
            if (stream != null) {
                stream.stop();
            }
        } catch (StreamException e) {
            TestLog.debug("Got StreamException");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("Got InvalidParameterException");
            e.printStackTrace();
        }

        // Set objects allocated with 'new' to null for memory cleanup
        if (serviceSelector != null) {
            serviceSelector = null;
        }

        if (listener != null) {
            listener = null;
        }

        if (streamManager != null) {
            streamManager = null;
        }

        if (stream != null) {
            stream = null;
        }

        if (tvServiceList != null) {
            tvServiceList = null;
        }

        if (configuredServiceNumbers != null) {
            configuredServiceNumbers = null;
        }

        // Set timer-related objects to null
        if (timer != null) {
            timer = null;
        }

        if (localTimerTask != null) {
            localTimerTask = null;
        }

    }

    private void readDroidCfgParam() {
        DroidConfig droidConfig = new DroidConfig();
        String SD_ClearSuffix = "_SD_CL";
        String HD_ClearSuffix = "_HD_CL";
        String SD_Scrambledsuffix = "_SD_SC";
        String HD_ScrambledSuffix = "_HD_SC";
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " opening  status = " + status);

            // Read all parameters from [STRESS_TEST_TUNE] section
            channelZapIterationCount = droidConfig.getInteger("STRESS_TEST_TUNE", "CHANNEL_ZAP_ITERATION_COUNT");
            channelNumberCount = droidConfig.getInteger("STRESS_TEST_TUNE", "CHANNEL_NUMBER_COUNT");
            channelZapWaitTime = droidConfig.getInteger("STRESS_TEST_TUNE", "CHANNEL_ZAP_WAIT_TIME");

            // Validate configuration parameters
            if (channelZapIterationCount <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: CHANNEL_ZAP_ITERATION_COUNT is set to " + channelZapIterationCount + 
                              " - using default value of 1");
                channelZapIterationCount = 1; // Reset to default value
            }

            if (channelZapWaitTime <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: CHANNEL_ZAP_WAIT_TIME is set to " + channelZapWaitTime + 
                              " - using default value of 5000 ms");
                channelZapWaitTime = 5000; // Reset to default value
            }

            // Read service numbers only if channelNumberCount is reasonable (less than MAX_CHANNEL_COUNT and greater than 0)
            if (channelNumberCount > 0 && channelNumberCount <= MAX_CHANNEL_COUNT) {
                configuredServiceNumbers = new int[channelNumberCount];
                for (int i = 0; i < channelNumberCount; i++) {
                    String configKey = "SERVICE_NUMBER_" + (i + 1) + SD_ClearSuffix;
                    /* Attempt to read from possible service number key combinations */
                    configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_TUNE", configKey);
                    if ((configuredServiceNumbers[i] > INVALID_SERVICE_NUMBER) || (configuredServiceNumbers[i] < 1)) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + HD_ClearSuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_TUNE", configKey);
                    }

                    if ((configuredServiceNumbers[i] > INVALID_SERVICE_NUMBER) || (configuredServiceNumbers[i] < 1)) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + SD_Scrambledsuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_TUNE", configKey);
                    }

                    if ((configuredServiceNumbers[i] > INVALID_SERVICE_NUMBER) || (configuredServiceNumbers[i] < 1)) {
                        configKey = "SERVICE_NUMBER_" + (i + 1) + HD_ScrambledSuffix;
                        configuredServiceNumbers[i] = droidConfig.getInteger("STRESS_TEST_TUNE", configKey);
                    }

                    if ((configuredServiceNumbers[i] > INVALID_SERVICE_NUMBER) || (configuredServiceNumbers[i] < 1)) {
                        TestLog.debug(SUITE_NAME + " No valid service number found for index:" + i + "resetting to 0");
                        configuredServiceNumbers[i] = 0; // Reset to 0 if no valid service number found
                    }
                }
            } else if (channelNumberCount == 0) {
                TestLog.debug(SUITE_NAME + " ERROR: CHANNEL_NUMBER_COUNT is 0 - no services to test, ending test case");
                configuredServiceNumbers = null; // No services to configure
                targetTuneCount = 0; // Set target to 0 to end test immediately
            } else {
                TestLog.debug(SUITE_NAME + " ERROR: CHANNEL_NUMBER_COUNT (" + channelNumberCount + ") exceeds maximum allowed value of " + (MAX_CHANNEL_COUNT - 1));
                configuredServiceNumbers = null; // No valid services to configure
                targetTuneCount = 0; // Set target to 0 to end test immediately
            }

            // Calculate target tune count based on channel number count from config (only if not already set to 0)
            if ((channelNumberCount != 0) && (channelZapIterationCount != 0)) {
                targetTuneCount = channelZapIterationCount * channelNumberCount;
            }

            status = droidConfig.closeFile();
            TestLog.debug(SUITE_NAME + " file is closed and status  = " + status);

            // Log all the loaded configuration values from [STRESS_TEST_TUNE] section
            TestLog.debug(SUITE_NAME + " === Configuration values from [STRESS_TEST_TUNE] section ===");
            TestLog.debug(SUITE_NAME + " CHANNEL_ZAP_ITERATION_COUNT = " + channelZapIterationCount);
            TestLog.debug(SUITE_NAME + " CHANNEL_NUMBER_COUNT = " + channelNumberCount);
            TestLog.debug(SUITE_NAME + " CHANNEL_ZAP_WAIT_TIME = " + channelZapWaitTime);

            if (configuredServiceNumbers != null) {
                TestLog.debug(SUITE_NAME + " CONFIGURED_SERVICE_COUNT = " + configuredServiceNumbers.length + " (all configured services as per CHANNEL_NUMBER_COUNT)");
                TestLog.debug(SUITE_NAME + " TARGET_TUNE_COUNT = " + targetTuneCount + " (" + channelZapIterationCount + " * " + channelNumberCount + ")");

                TestLog.debug(SUITE_NAME + " === All Service Numbers from [STRESS_TEST_TUNE] ===");
                for (int i = 0; i < configuredServiceNumbers.length; i++) {
                    TestLog.debug(SUITE_NAME + " Available Service[" + i + "] = " + configuredServiceNumbers[i]);
                }
            } else {
                TestLog.debug(SUITE_NAME + " CONFIGURED_SERVICE_COUNT = 0 (no valid services configured)");
                TestLog.debug(SUITE_NAME + " TARGET_TUNE_COUNT = " + targetTuneCount);
                TestLog.debug(SUITE_NAME + " === No Service Numbers configured ===");
            }
            TestLog.debug(SUITE_NAME + " === End of [STRESS_TEST_TUNE] configuration ===");

        } catch (IllegalArgumentException e) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", IllegalArgumentException is occured !!!!!"
                        + e.getMessage());
            e.printStackTrace();
        } catch (IOException e1) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", IOException is occured !!!!!" + e1.getMessage());

            e1.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", InvalidParameterException is occured !!!!!"
                        + e.getMessage());

            e.printStackTrace();
        }

    }

}
