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

/* This test case first tune to a SD TV service if succeed,tune to a HD TV service 
 * if succeed, tune back to SD TV service again.
 */
public class TestCase6 extends TestCase {

    /** The service selector. */
    private ServiceSelector serviceSelector = null;

    private Stream stream = null;

    /** The streammanager. */
    private StreamManager streamManager = null;

    private int tuneCount = 0;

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
	TestLog.debug("tuning to SD_DIGITAL_TV service");
	waitStatus = tunetoTVService(DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK);
	if (true == waitStatus) {
		stall(9000);
	} else {
	    setResult(FAIL);
	}
    }

    private boolean tunetoTVService(int filterMask) {
	boolean status = false;
	int serviceIndex = 0;
	ServiceList tvServiceList = null;

	TestLog.debug("Inside tunetoTVService");
	try {
	    tvServiceList = serviceSelector.createServiceList(filterMask);

	    if (!tvServiceList.isEmpty()) {
		serviceSelector.tuneToChannelByIndex(serviceIndex);
	    } else {
		TestLog.debug("Service list is empty");
		setResult(PASS);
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
	    TestLog.debug("ServiceNotFoundException ");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("ServiceNotFoundException ");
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
	int finaltuneCount = 3;
	boolean status = true;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
	 * int)
	 */

	public void streamStateChanged(int streamType, int newState) {
	    	TestLog.debug("Inside listner");
		TestLog.debug("streamType " +  streamType);
		TestLog.debug("newState " +  newState);
	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
			TestLog.debug("STREAM_STARTED and  StreamType LIVE");
		tuneCount++;

		try {
		    stream = streamManager.getStream();
		    service = (DVBService) stream.getService();
		    serviceType = service.getServiceType();
			TestLog.debug("service name : " + service.getServiceName());
		    if (tuneCount == finaltuneCount) { // tuned back to SD
						       // service
			setResult(PASS);
			status = true;
		    } else if (serviceType == DVBService.SVC_TYPE_AVC_SD_DIGITAL_TV) {
			TestLog.debug("tuning to HD_DIGITAL_TV service");
			status = tunetoTVService(DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK);
		    } else if (serviceType == DVBService.SVC_TYPE_AVC_HD_DIGITAL_TV) {
			TestLog.debug("tuning to SD_DIGITAL_TV service");
			status = tunetoTVService(DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK);
		    }
		} catch (StreamException e) {
		    TestLog.debug("Got StreamException in listner");
		    e.printStackTrace();
		} catch (InvalidServiceException e){
		TestLog.debug("Invaid service exception" + e.getMessage());
		}
		if (status == false) {
		    setResult(FAIL);
		}
	    }
	}
    }

    public void unInit() {
	TestLog.debug("Inside TestCase6 TuneApplication unInit");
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
