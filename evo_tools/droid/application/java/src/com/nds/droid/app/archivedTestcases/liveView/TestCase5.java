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

/**
 * Tune to two different tv channels
 */
public class TestCase5 extends TestCase {

    /** The service selector. */
    private ServiceSelector serviceSelector = null;

    private ServiceList digitalTVServiceList = null;

    private Stream stream = null;

    private int tuneCount = 0;

    /** The streammanager. */
    private StreamManager streamManager = null;

    /** The listener. */
    private Listener listener = null;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String sequenceId, TestCaseParam param) {
	boolean retVal = false;

	TestLog.debug("Inside testcase5 :init()");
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

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#execute()
     */
    public void execute() {
	int serviceIndex = 0;
	boolean status = false;

	TestLog.debug("Inside testcase5 :execute()");
	try {
	    digitalTVServiceList = serviceSelector
		    .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

	    if (!digitalTVServiceList.isEmpty()) {
		serviceSelector.tuneToChannelByIndex(serviceIndex);
	    }
	    status = true;
	    stall(6000);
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

	if (status == false) {
	    setResult(FAIL);
	}
    }

    /**
     * The Class Listener.
     */
    public class Listener implements StreamStateListener {

	int secondServiceIndex = 1;
	int finalTuneCount = 2;
	boolean status = false;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int,
	 * int)
	 */
	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Inside testcase5 :Listener streamStateChanged()");
	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
		tuneCount += 1;

		/*
		 * If tuning to second channel happened or service list has only
		 * one service then mark the test case as PASS.
		 */
		if ((tuneCount == finalTuneCount)
			|| (digitalTVServiceList.size() == 1)) {
		    setResult(PASS);
		    status = true;
		} else if (digitalTVServiceList.size() > 1) {
		    try {
			TestLog.debug("Inside testcase5 :Listener streamStateChanged() tuning to second service");
			serviceSelector
				.tuneToChannelByIndex(secondServiceIndex);
			status = true;
		    } catch (ServiceNotFoundException e) {
			TestLog
				.debug("Got ServiceNotFoundException in listner");
			e.printStackTrace();
		    } catch (InvalidLocatorException e) {
			TestLog.debug("Got InvalidLocatorException in listner");
			e.printStackTrace();
		    } catch (StreamException e) {
			TestLog.debug("Got StreamException in listner");
			e.printStackTrace();
		    } catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ");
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
	TestLog.debug("Inside TestCase5 TuneApplication unInit");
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
