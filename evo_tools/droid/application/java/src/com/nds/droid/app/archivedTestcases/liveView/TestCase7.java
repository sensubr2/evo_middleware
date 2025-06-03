/*
 * 
 */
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/**
 * The Class TestCase7. 4. Tune between FTA and PPV services TV services.
 */
public class TestCase7 extends TestCase {

    /** The service selector. */
    private ServiceSelector serviceSelector = null;

    private ServiceList digitalTVServiceList = null;

    private int tuneCount = 0;

    private DVBService currService = null;

    private StreamManager streamManager = null;

    private Listener listener = null;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String sequenceId, TestCaseParam param) {
	boolean retVal = false;

	serviceSelector = new ServiceSelector();
	listener = new Listener();
	streamManager = StreamManager.getInstance();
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

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#execute()
     */
    public void execute() {

	int serviceIndex = -1;
	int filterMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;
	boolean result = false;

	try {
	    digitalTVServiceList = serviceSelector
		    .createServiceList(filterMask);
	    if (digitalTVServiceList.isEmpty()) {
		setResult(PASS);
	    } else {
		while (digitalTVServiceList.hasMoreElements()) {
		    currService = (DVBService) digitalTVServiceList.next();
		    if (currService.isFreeCaMode()) {
			serviceIndex = digitalTVServiceList.getCurrentIndex();
			TestLog.debug("service index to be tuned is : "
				+ serviceIndex);
			TestLog.debug("tuning to FTA service");
			serviceSelector.tuneToChannelByIndex(serviceIndex);
			stall(6000);
			break;
		    }
		}
		digitalTVServiceList.setCurrentIndex(0);
	    }
	    result = true;
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidLocatorException ");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("InvalidServiceFilterException ");
	    e.printStackTrace();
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

	if (result == false) {
	    setResult(FAIL);
	}
    }

    /**
     * The Class Listener.
     */
    public class Listener implements StreamStateListener {

	int finalTuneCount = 2; // The number of services to be tuned.
	boolean status = false;
	int serviceIndex = -1;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
	 * int)
	 */
	public void streamStateChanged(int streamType, int newState) {

	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
		TestLog.debug("Inside TestCase7 Listener");
		tuneCount += 1;
		if ((tuneCount == finalTuneCount)
			|| (digitalTVServiceList.size() == 1)) {
		    setResult(PASS);
		    status = true;
		} else if (digitalTVServiceList.size() > 1) { // tune to PPV
							      // service
		    try {
			while (digitalTVServiceList.hasMoreElements()) {
			    currService = (DVBService) digitalTVServiceList
				    .next();
			    if (!currService.isFreeCaMode()) {
				serviceIndex = digitalTVServiceList
					.getCurrentIndex();
				TestLog.debug("service index to be tuned is : "
					+ serviceIndex);
				TestLog.debug("tuning to PPV service");
				serviceSelector
					.tuneToChannelByIndex(serviceIndex);
				stall(6*1000);   						//Chandrababu K
				status = true;
				break;
			    }
			}
		    } catch (IllegalArgumentException e) {
			e.printStackTrace();
		    } catch (ServiceNotFoundException e) {
			e.printStackTrace();
		    } catch (InvalidLocatorException e) {
			e.printStackTrace();
		    } catch (StreamException e) {
			e.printStackTrace();
		    }
		}

		if (status == false) {
		    setResult(FAIL);
		}
	    }
	}
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#unInit()
     */
    public void unInit() {
	TestLog.debug("Inside TuneApplication unInit");
	try {
	    streamManager.deRegisterListener(
		    StreamListener.STREAM_STATE_LISTENER, listener);
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException ");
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
