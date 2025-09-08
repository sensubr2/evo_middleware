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
import com.nds.core.ObjectNotCreatedException;

import com.nds.epg.appbase.EPGTime;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SIQueryException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryListener;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;


/* This test case performs guide data query for different days in loop and validates event data. */
public class S100_T03_GuideNavigationTest extends TestCase implements SIQueryListener {

    /** The service selector. */
    private ServiceList tvServiceList = null;
    private Stream stream = null;
    private SIManager siManager = null;
    private ServiceFilter serviceFilter = null;
    private ServiceListFactory serviceListFactory = null;
    private CompositeServiceFilter compositeServiceFilter = null;
    private SIQueryFilter siQueryFilter = null;
    private EventFilter eventFilter = null;
    private ServiceSelector serviceSelector = null;
    private EPGServiceList epgServiceList = null;
    private SIQueryRequest siQueryRequest = null;
    private StreamManager streamManager = null;

    // Configuration constants
    private static final int MAX_INT_VALUE = Integer.MAX_VALUE;
    private static final int[] DAY_TIME_RANGE = {0, 86400, 172800, 259200, 345600, 432000, 518400, 604800};
    private static final int SECOND_TO_MILLISECONDS = 1000;
    private static final int MINUTE_TO_SECONDS = 60;
    private static final int DURATION_30_MINUTES_IN_SECS = 1800;

    // Configuration variables from [STRESS_TEST_GUIDE_NAVIGATION] section
    private int guideNavigationIterationCount = 0;
    private int guideNavigationIterationTime = 60000; // Default wait time in milliseconds
    private int guideNavigationDays = 1;
    private int guideServiceNumber = 0;
    private int guideSiDataCollectionDurationMins = 5; // Default SI data collection duration in minutes
    private int guideGridWindowServiceListSize = 5; // Default grid window service list size

    private int dayIndex = 0;
    private int currentIteration = 0;
    private long testStartTimeTicks = 0; // Store test start ticks for duration calculation

    /** The listener. */
    Listener listener = null;
    private static final String SUITE_NAME = "S100_T03_GuideNavigationTest";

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
        TestLog.debug("Asking for timer " + " Time Out:" + timeOutForCallBack);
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
            TestLog.debug("Time Out Happened");
            setFilterAndGetEventData();
        }
    }

    public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
        TestLog.debug("" + SUITE_NAME
                + ", notifySIQueryResponseAvailable status = "
                + siQueryStatus.status + ", handle = "
                + siQueryStatus.queryHandle);
    }

    private void validateResult(SIQueryStatus siQueryStatus) {

        int currTime = 0;
        boolean resultException = false;
        boolean eventInfoFound = false;
        EventList eventList = null;

        TestLog.debug("" + SUITE_NAME
                + ", validateResult with currentIteration = " + currentIteration + " dayIndex = " + dayIndex);
        try {
            GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
                    .getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
                            siQueryStatus.queryHandle);
            GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
                    .getGridData();
            Service[] service = gridSiData.getServiceArray();
            TestLog.debug("currentIteration : " + currentIteration + " size of servicelist is = " + service.length);

            for (int i = 0; i < service.length; i++) {
                eventList = gridSiData.getServiceEventList(service[i]);
                try {
                    TestLog.debug("currentIteration : " + currentIteration + " size of eventlist at "
                            + service[i].getServiceName() + " is  = "
                            + eventList.size());
                    /* check event info found in any of the service */
                    if ((eventInfoFound == false) && (eventList.size() > 0)) {
                        eventInfoFound = true;
                    }
                } catch (InvalidServiceException e) {
                    TestLog.debug("" + SUITE_NAME + ", validateResult"
                            + ", InvalidServiceException is occurred !!!!!"
                            + e.getMessageId());
                    e.printStackTrace();
                }
            }

            /* Fail the test, if none of the services has event info */
            if (eventInfoFound == false) {
                TestLog.debug("" + SUITE_NAME + ", validateResult"
                    + ", eventList is empty, FAIL the test case");
                setResult(FAIL);
                stall(0);
            }

        } catch (SIQueryException e) {
            resultException = true;
            TestLog.debug("" + SUITE_NAME + ", validateResult"
                    + ", SIQueryException is occurred !!!!!" + e.getMessageId());
            e.printStackTrace();
        } catch (DataNotAvailableException e) {
            resultException = true;
            TestLog.debug("" + SUITE_NAME + ", validateResult"
                    + ", test cases failed because event is not found !!!!!");
            TestLog.debug("" + SUITE_NAME + ", validateResult"
                    + ", DataNotAvailableException is occurred !!!!!"
                    + e.getMessageId());
            e.printStackTrace();
        } catch (InvalidLocatorException e) {
            resultException = true;
            TestLog.debug("" + SUITE_NAME + ", validateResult"
                    + ", InvalidLocatorException is occurred !!!!!"
                    + e.getMessageId());
            e.printStackTrace();
        }

        if (resultException == true) {
            TestLog.debug("" + SUITE_NAME + ", validateResult"
                + ", Exception occurred, FAIL the test case");
            setResult(FAIL);
            stall(0);
        } else {
            setTimerForNextIteration();
        }
    }

    private void setTimerForNextIteration() {
        dayIndex++;
        currentIteration++;

        TestLog.debug(SUITE_NAME + " setTimerForNextIteration with dayIndex = " + dayIndex + " and currentIteration = " + currentIteration );
        if ( (dayIndex >= guideNavigationDays) || (dayIndex >= DAY_TIME_RANGE.length)) {
            dayIndex = 0;
            TestLog.debug(SUITE_NAME + " reset dayIndex to 0 and currentIteration = " + currentIteration);
        }
        if (currentIteration < guideNavigationIterationCount) {
            startTimer(guideNavigationIterationTime);
        } else {
            TestLog.debug(SUITE_NAME + " All " + currentIteration + " Guide Navigation iterations completed successfully");
            setResult(PASS);
            // cancel the wait triggered from execute()
            stall(0);
        }

    }

    /**
     * set the required filters and get PF data for the channel
     */
    private void setFilterAndGetEventData() {

        int startTime = 0;
        int currentTime = 0;
        int endTime = 0;
        byte windowStartIndex = 0;
        int chNumber = serviceSelector.getCurrentChannelNumber();
        int endChannlNumber = chNumber + guideGridWindowServiceListSize;
        boolean sendQueryException = false;
        currentTime = EPGTime.getUTCCurrentTime();
        TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData" + ", current Time in second = "
                + currentTime + " chNumber = " + chNumber + " dayIndex " + dayIndex + " currentIteration = " + currentIteration);
        try {
            startTime = currentTime + DAY_TIME_RANGE[dayIndex];
            if (dayIndex + 1 < DAY_TIME_RANGE.length) {
                endTime = currentTime + DAY_TIME_RANGE[dayIndex+1];
            } else {
                // in case end time goes beyond day range, add end time as 30mins
                endTime = currentTime + DAY_TIME_RANGE[dayIndex] + DURATION_30_MINUTES_IN_SECS;
                TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData: dayIndex+1 out of bounds, setting endTime as 30 mins");
            }

            eventFilter.setEventFilterStartTime(startTime);
            eventFilter.setEventFilterDuration(endTime);

            siQueryFilter.setGridEventFilter(eventFilter);

            TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                    + " currentIteration = " + currentIteration + " startTime:"+ startTime + " endTime:" + endTime);

            serviceFilter.setServiceFilterStartChannelNumber(chNumber);
            serviceFilter.setServiceFilterEndChannelNumber(endChannlNumber);

            compositeServiceFilter.add(serviceFilter);

            // Clean up previous EPGServiceList to prevent memory leak
            if (epgServiceList != null) {
                epgServiceList.destroy();
            }
            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);
            TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                    + " currentIteration = " + currentIteration + " EpgServiceList size = " + epgServiceList.size());

            siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex,
                    guideGridWindowServiceListSize);

            siQueryRequest = SIQueryRequest
                    .getSIQueryRequest(siQueryFilter);
            TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                    + ", sendSIQuery trigerred");

            SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

            if (SIQueryStatus.OK == siQueryStatus.status) {
                validateResult(siQueryStatus);
            } else if (SIQueryStatus.PENDING == siQueryStatus.status) {
                TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                        + ", Waiting for callback");
            } else {
                TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                    + ", sendSIQuery failed, FAIL the test case, siQueryStatus status = " + siQueryStatus.status
                    + " queryHandle handle = " + siQueryStatus.queryHandle);
                setResult(FAIL);
                stall(0);
            }

        } catch (InvalidParameterException e) {
            sendQueryException = true;
            TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                    + ", InvalidParameterException is occurred !!!!!"
                    + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            sendQueryException = true;
            TestLog.debug(""
                    + SUITE_NAME
                    + ", setFilterAndGetEventData"
                    + ", ObjectNotCreatedException is occurred !!!!! message Id = "
                    + e.getExceptionID());
            e.printStackTrace();
        } catch (DataNotAvailableException e) {
            sendQueryException = true;
            TestLog.debug(""
                    + SUITE_NAME
                    + ", setFilterAndGetEventData"
                    + ", DataNotAvailableException is occurred !!!!! message Id = "
                    + e.getMessageId());
            e.printStackTrace();
        }

        TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData exit with currentIteration = " + currentIteration);

        if (sendQueryException == true) {
            TestLog.debug("" + SUITE_NAME + ", setFilterAndGetEventData"
                + ", sendQueryException, FAIL the test case");
            setResult(FAIL);
            stall(0);
        }
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean tuneResult = false;

        // Store test start ticks for duration calculation
        testStartTimeTicks = EPGTime.getOSTicks();
        TestLog.debug(SUITE_NAME + " init started at ticks: " + testStartTimeTicks);

        streamManager = StreamManager.getInstance();
        listener = new Listener();
        serviceSelector = new ServiceSelector();
        siManager = SIManager.getInstance();
        siManager.registerSIQueryListener(this);
        eventFilter = DVBEventFilter.getDVBEventFilter();

        serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
        serviceListFactory = ServiceListFactory.getInstance();
        compositeServiceFilter = CompositeServiceFilter
                .getCompositeServiceFilter();

        siQueryFilter = SIQueryFilter
                .getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);

        // Read configuration parameters from droid.cfg
        readDroidCfgParam();

        try {
            streamManager.registerListener(
                    StreamListener.STREAM_STATE_LISTENER, listener);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException");
            e.printStackTrace();
        }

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
            TestLog.debug(SUITE_NAME + " service list is empty for SVC_TYPE_ALL_MASK, cannot proceed with tuning");
            setResult(FAIL);
            return false;
        }

        // Do initial tune to a clear service
        tuneResult = tunetoService(guideServiceNumber);

        if (!tuneResult) {
            TestLog.debug(SUITE_NAME + " Failed to tune to any available service - no valid services found");
            setResult(FAIL);
            return false;
        }

        TestLog.debug(SUITE_NAME + " init wait "+ guideSiDataCollectionDurationMins + " mins for SI data collection, currentTime:" + EPGTime.getUTCCurrentTime());
        /* wait for tune to happen and SI data collection */
        stall(guideSiDataCollectionDurationMins * MINUTE_TO_SECONDS * SECOND_TO_MILLISECONDS);
        return true;
    }

    public void execute() {

        TestLog.debug(SUITE_NAME + " starting test execution, currentTime:" + EPGTime.getUTCCurrentTime());

        // Check if configuration is valid before proceeding

        TestLog.debug(SUITE_NAME + " will perform " + guideNavigationIterationCount + " iterations");

        /* wait twice the estimated time, as after completion of test, this timer will be cancelled  */
        totalStallTime = guideNavigationIterationTime * guideNavigationIterationCount;
        TestLog.debug(SUITE_NAME + " estimated wait time for test execution = " + totalStallTime + " ms");
        setFilterAndGetEventData();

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
            TestLog.debug("tunetoService tuning to serviceNumber = " + serviceNumber );
            status = serviceSelector.tuneToChannel(serviceNumber);
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException ");
            e.printStackTrace();
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException ");
            e.printStackTrace();
        } catch (StreamException e) {
            TestLog.debug("StreamException ");
            e.printStackTrace();
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException ");
            e.printStackTrace();
        }

        return status;
    }

    public class Listener implements StreamStateListener {
        /*
         * (non-Javadoc)
         *
         * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
         * int)
         */

        public void streamStateChanged(int streamType, int newState) {
            DVBService service = null;
            int serviceType = 0;

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {

                try {
                    stream = streamManager.getStream();
                    service = (DVBService) stream.getService();
                    serviceType = service.getServiceType();
                    TestLog.debug(SUITE_NAME + " streamStateChanged STREAM_STARTED and StreamType LIVE serviceType: " + serviceType + " Current service No : " + service.getServiceChannelNumber());
                } catch (StreamException e) {
                    TestLog.debug("Got StreamException in listner");
                    e.printStackTrace();
                }

            }
        }
    }


    public void unInit() {
        // Calculate and log test execution time using ticks
        long testEndTimeTicks = EPGTime.getOSTicks();
        long testDurationTicks = testEndTimeTicks - testStartTimeTicks;

        TestLog.debug(SUITE_NAME + " unInit with actual execution time: " + testDurationTicks + " ticks (from " + testStartTimeTicks + " to " + testEndTimeTicks + ")");
        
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

        // Set timer-related objects to null
        if (timer != null) {
            timer = null;
        }

        if (localTimerTask != null) {
            localTimerTask = null;
        }

        if (epgServiceList != null) {
            epgServiceList.destroy();
        }
        siManager.deRegisterSIQueryListener(this);
        TestLog.debug("" + SUITE_NAME + "SIQuery Deregistered");
        siManager = null;
        serviceFilter = null;
        serviceListFactory = null;
        compositeServiceFilter = null;
        siQueryFilter = null;
        eventFilter = null;
        siQueryRequest = null;
    }

    private void readDroidCfgParam() {
        DroidConfig droidConfig = new DroidConfig();
        boolean fileOpened = false;

        try {
            int status = droidConfig.openDroidCfgFile();
            fileOpened = true;
            TestLog.debug(SUITE_NAME + " opening  status = " + status);

            // Read all parameters from [STRESS_TEST_GUIDE_NAVIGATION] section
            guideNavigationIterationCount = droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_NAVIGATION_ITERATION_COUNT");
            guideNavigationIterationTime = (droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_NAVIGATION_EACH_ITERATION_SECS")) * SECOND_TO_MILLISECONDS;
            guideNavigationDays = droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_NAVIGATION_DAYS");
            guideServiceNumber = droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_SERVICE_NUMBER");
            guideSiDataCollectionDurationMins = droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_SI_DATA_COLLECTION_DURATION_MINS");
            guideGridWindowServiceListSize = droidConfig.getInteger("STRESS_TEST_GUIDE_NAVIGATION", "GUIDE_GRID_WINDOW_SERVICE_LIST_SIZE");

            // Validate configuration parameters
            if (guideNavigationIterationCount <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_NAVIGATION_ITERATION_COUNT is set to " + guideNavigationIterationCount + 
                              " - using default value of 1");
                guideNavigationIterationCount = 1; // Reset to default value
            }

            if (guideNavigationIterationTime <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_NAVIGATION_EACH_ITERATION_SECS is set to " + guideNavigationIterationTime + 
                              " - using default value of 60000 ms");
                guideNavigationIterationTime = 60000; // Reset to default value
            }

            if (guideNavigationDays <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_NAVIGATION_DAYS is set to " + guideNavigationDays + 
                              " - using default value of 1");
                guideNavigationDays = 1; // Reset to default value
            }

            if (guideServiceNumber <= 0 ) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_SERVICE_NUMBER is set to " + guideServiceNumber + 
                              " - using default value of 101");
                guideServiceNumber = 101;
            }

            if (guideSiDataCollectionDurationMins <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_SI_DATA_COLLECTION_DURATION_MINS is set to " + guideSiDataCollectionDurationMins + 
                              " - using default value of 5");
                guideSiDataCollectionDurationMins = 5;
            }

            if (guideGridWindowServiceListSize <= 0) {
                TestLog.debug(SUITE_NAME + " WARNING: GUIDE_GRID_WINDOW_SERVICE_LIST_SIZE is set to " + guideGridWindowServiceListSize + 
                              " - using default value of 5");
                guideGridWindowServiceListSize = 5;
            }

            // Log all the loaded configuration values from [STRESS_TEST_GUIDE_NAVIGATION] section
            TestLog.debug(SUITE_NAME + " === Configuration values from [STRESS_TEST_GUIDE_NAVIGATION] section ===");
            TestLog.debug(SUITE_NAME + " GUIDE_NAVIGATION_ITERATION_COUNT = " + guideNavigationIterationCount);
            TestLog.debug(SUITE_NAME + " GUIDE_NAVIGATION_EACH_ITERATION_SECS = " + (guideNavigationIterationTime / SECOND_TO_MILLISECONDS));
            TestLog.debug(SUITE_NAME + " GUIDE_NAVIGATION_DAYS = " + guideNavigationDays);
            TestLog.debug(SUITE_NAME + " GUIDE_SERVICE_NUMBER = " + guideServiceNumber);
            TestLog.debug(SUITE_NAME + " GUIDE_SI_DATA_COLLECTION_DURATION_MINS = " + guideSiDataCollectionDurationMins);
            TestLog.debug(SUITE_NAME + " GUIDE_GRID_WINDOW_SERVICE_LIST_SIZE = " + guideGridWindowServiceListSize);

            TestLog.debug(SUITE_NAME + " === End of [STRESS_TEST_GUIDE_NAVIGATION] configuration ===");

        } catch (IllegalArgumentException e) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", IllegalArgumentException is occurred !!!!!"
                        + e.getMessage());
            e.printStackTrace();
        } catch (IOException e1) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", IOException is occurred !!!!!" + e1.getMessage());

            e1.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("" + SUITE_NAME + ", init"
                        + ", InvalidParameterException is occurred !!!!!"
                        + e.getMessage());

            e.printStackTrace();
        } finally {
            // Ensure file is closed even if exceptions occur
            if (fileOpened) {
                try {
                    int status = droidConfig.closeFile();
                    TestLog.debug(SUITE_NAME + " file is closed and status  = " + status);
                } catch (Exception e) {
                    TestLog.debug("Error closing DroidConfig file: " + e.getMessage());
                    e.printStackTrace();
                }
            }
        }

    }

}
