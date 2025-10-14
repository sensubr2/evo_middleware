package com.nds.droid.app.testcases.liveView;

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
import com.nds.epg.si.service.InvalidServiceException;

/* This test case tune to different services with all service types*/
public class S1_T1_LiveView extends TestCase {

    /** The service selector. */
    private ServiceSelector serviceSelector = null;

    private Stream stream = null;

    /** The streammanager. */
    private StreamManager streamManager = null;

    private int tuneCount = 0;
    private int currentMaskIndex = 0;
    private boolean firstStreamStarted = false;

    // Array of service masks to tune in order
    private final int[] serviceMasks = {
        DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK,
        DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK,
        DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK,
        DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK,
        DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK,
        DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK,
        DVBServiceFilter.SVC_TYPE_FM_RADIO_MASK,
        DVBServiceFilter.SVC_TYPE_ALL_MASK
    };

    // Array of service indices for each mask
    private final int[] serviceIndices = {0, 0, 0, 1, 0, 1, 0, 0};

    // Array of expected service types corresponding to each service mask
    private final int[] expectedServiceTypes = {
        DVBService.SVC_TYPE_AVC_SD_DIGITAL_TV,
        DVBService.SVC_TYPE_DIGITAL_RADIO,
        DVBService.SVC_TYPE_DIGITAL_TV,
        DVBService.SVC_TYPE_DIGITAL_TV,
        DVBService.SVC_TYPE_AVC_HD_DIGITAL_TV,
        DVBService.SVC_TYPE_AVC_HD_DIGITAL_TV,
        DVBService.SVC_TYPE_FM_RADIO,
        DVBService.SERVICE_TYPE_UNKNOWN
    };

    // Array of service mask names for logging
    private final String[] serviceMaskNames = {
        "SVC_TYPE_AVC_SD_DIGITAL_TV_MASK",
        "SVC_TYPE_DIGITAL_RADIO_MASK",
        "SVC_TYPE_DIGITAL_TV_MASK",
        "SVC_TYPE_DIGITAL_TV_MASK",
        "SVC_TYPE_AVC_HD_DIGITAL_TV_MASK",
        "SVC_TYPE_AVC_HD_DIGITAL_TV_MASK",
        "SVC_TYPE_FM_RADIO_MASK",
        "SVC_TYPE_ALL_MASK"
    };

    /** The listener. */
    Listener listener = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean retVal = false;

	TestLog.debug("Inside init");
	streamManager = StreamManager.getInstance();
	listener = new Listener();
	serviceSelector = new ServiceSelector();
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
	boolean waitStatus = true;

	TestLog.debug("Inside execute");
	TestLog.debug("S1_T1_LiveView starting with first service mask");

	// Start with the first service mask in the array
	if (currentMaskIndex < serviceMasks.length) {
	    String maskName = (currentMaskIndex < serviceMaskNames.length) ? serviceMaskNames[currentMaskIndex] : "UNKNOWN_MASK";
	    TestLog.debug("S1_T1_LiveView execute: Starting with mask index " + currentMaskIndex + " (" + maskName + ")");
	    waitStatus = tunetoService(serviceMasks[currentMaskIndex], serviceIndices[currentMaskIndex]);
	    if (true == waitStatus) {
		TestLog.debug("Waiting for first stream to start...");
		stall(18000);
		// Check if first stream actually started
		if (!firstStreamStarted) {
		    TestLog.debug("First stream did not start within timeout - setting FAIL");
		    setResult(FAIL);
		}
	    } else {
		TestLog.debug("Initial tuning failed - setting FAIL");
		setResult(FAIL);
	    }
	} else {
	    TestLog.debug("No service masks available");
	    setResult(FAIL);
	}
    }

    private boolean tunetoService(int filterMask,int serviceIndex) {
	boolean status = false;
	ServiceList tvServiceList = null;

	TestLog.debug("Inside tunetoTVService");
	try {
	    tvServiceList = serviceSelector.createServiceList(filterMask);

	    if (!tvServiceList.isEmpty()) {
		serviceSelector.tuneToChannelByIndex(serviceIndex);
	    } else {
		TestLog.debug("Service list is empty");
		setResult(FAIL);
	    }
	    status = true;
	} catch (InvalidLocatorException e) {
	    TestLog.debug("InvalidLocatorException ");
	    e.printStackTrace();
	} catch (StreamException e) {
	    TestLog.debug("StreamException ");
	    e.printStackTrace();
	} catch (ServiceNotFoundException e) {
	    TestLog.debug("ServiceNotFoundException ");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException ");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("InvalidServiceFilterException ");
	    e.printStackTrace();
	} catch (IllegalArgumentException e) {
	    TestLog.debug("IllegalArgumentException ");
	    e.printStackTrace();
	}

	return status;
    }

    public class Listener implements StreamStateListener {

	DVBService service = null;
	int serviceType = 0;
	int finaltuneCount = serviceMasks.length; // Derived from the number of service masks
	boolean status = true;

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
	 * int)
	 */

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("S1_T1_LiveView streamStateChanged streamType " +  streamType + " newState " +  newState);

	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
			TestLog.debug("S1_T1_LiveView streamStateChanged STREAM_STARTED and  StreamType LIVE");
			tuneCount++;
			firstStreamStarted = true; // Mark that first stream has started

		try {
		     stream = streamManager.getStream();
		     service = (DVBService) stream.getService();
		     serviceType = service.getServiceType();
		     String currentMaskName = (currentMaskIndex < serviceMaskNames.length) ? serviceMaskNames[currentMaskIndex] : "UNKNOWN_MASK";
		     TestLog.debug("S1_T1_LiveView streamStateChanged service No : " + service.getServiceChannelNumber());
		     TestLog.debug("S1_T1_LiveView tuneCount: " + tuneCount + ", currentMaskIndex: " + currentMaskIndex + " (" + currentMaskName + ")");
		     TestLog.debug("S1_T1_LiveView received serviceType: " + serviceType);

		     // Check if received service type matches expected service type
		     if (currentMaskIndex < expectedServiceTypes.length) {
		         int expectedServiceType = expectedServiceTypes[currentMaskIndex];
		         TestLog.debug("S1_T1_LiveView expected serviceType: " + expectedServiceType + " for mask " + currentMaskName);

		         if (serviceType == expectedServiceType) {
		             TestLog.debug("S1_T1_LiveView SUCCESS: Received expected service type " + serviceType + " for mask index " + currentMaskIndex + " (" + currentMaskName + ")");
		         } else {
		             TestLog.debug("S1_T1_LiveView WARNING: Service type mismatch! Expected: " + expectedServiceType + ", Received: " + serviceType + " for mask index " + currentMaskIndex + " (" + currentMaskName + ")");
		         }
		     } else {
		         TestLog.debug("S1_T1_LiveView WARNING: currentMaskIndex " + currentMaskIndex + " is out of bounds for expectedServiceTypes array");
		     }

		     if (tuneCount >= finaltuneCount) {
				TestLog.debug("S1_T1_LiveView All services tuned successfully");
				setResult(PASS);
				status = true;
		     } else {
		         // Move to next service mask
		         currentMaskIndex++;
		         if (currentMaskIndex < serviceMasks.length) {
		             String nextMaskName = (currentMaskIndex < serviceMaskNames.length) ? serviceMaskNames[currentMaskIndex] : "UNKNOWN_MASK";
		             TestLog.debug("S1_T1_LiveView tuning to next service with mask index: " + currentMaskIndex + " (" + nextMaskName + ")");
		             status = tunetoService(serviceMasks[currentMaskIndex], serviceIndices[currentMaskIndex]);
		             if (!status) {
		                 TestLog.debug("Failed to tune to service with mask index: " + currentMaskIndex + " (" + nextMaskName + ")");
		                 setResult(FAIL);
		                 return;
		             }
		         } else {
		             TestLog.debug("S1_T1_LiveView Reached end of service masks");
		             setResult(PASS);
		         }
		     }
		} catch (StreamException e) {
		    TestLog.debug("Got StreamException in listener");
		    e.printStackTrace();
		    setResult(FAIL);
		    return;
		}
		if (status == false) {
		    setResult(FAIL);
		}
	    }
	}
    }

    public void unInit() {
	TestLog.debug("Inside LiveView TuneApplication unInit");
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

	if (serviceSelector != null) {
	    serviceSelector = null;
	}

	if (listener != null) {
	    listener = null;
	}

	if (streamManager != null) {
	    streamManager = null;
	}
    }

}
