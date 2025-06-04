package com.nds.droid.app.testcases.liveView;

import java.util.NoSuchElementException;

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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* This test case tune to two different ((first and second service in the Servicelist ) Digital radio services
 */
public class TestCase2 extends TestCase {

    private ServiceSelector serviceSelector = null;
    private ServiceList digitalRadioServiceList = null;
    private int tuneCount = 0;

    private StreamManager streammanager = null;
    private Listener listener = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean retVal = false;

	serviceSelector = new ServiceSelector();
	listener = new Listener();
	streammanager = StreamManager.getInstance();
	try {
	    streammanager.registerListener(StreamListener.STREAM_STATE_LISTENER, (StreamListener) listener);
	    retVal = true;
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException");
	    e.printStackTrace();
	}

	return retVal;
    }

    public void execute() {
	int serviceIndex = 0;
	int filterMask = DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK;
	boolean result = false;

	try {
	    digitalRadioServiceList = serviceSelector
		    .createServiceList(filterMask);
	    if (!digitalRadioServiceList.isEmpty()) {
		serviceSelector.tuneToChannelByIndex(serviceIndex);
		stall(6000);
	    } else {
		setResult(PASS);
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
	}  catch (NoSuchElementException e){
	    TestLog.debug("NoSuchElementException ");
	    e.printStackTrace();	    
	}
	
	if (result == false) {
	    setResult(FAIL);
	}
    }

    public class Listener implements StreamStateListener {
	int serviceIndex = 1;
	int finalTuneCount = 2; // The number of services to be tuned.
	boolean status = false;

	public void streamStateChanged(int streamType, int newState) {
	    TestLog.debug("Inside TestCase2 Listener");
	    tuneCount += 1;
		
	    /*
	     * If tuning to second channel happened or service list has only one
	     * service then mark the test case as PASS.
	     */
	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
		if ((tuneCount == finalTuneCount)
			|| (digitalRadioServiceList.size() == 1)) {
		    setResult(PASS);
		    status = true;
		} else if (digitalRadioServiceList.size() > 1) { // tune to
								 // second
								 // service in
								 // the service
								 // list
		    try {
			serviceSelector.tuneToChannelByIndex(serviceIndex);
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
		    } catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ");
			e.printStackTrace();
		    } catch (NoSuchElementException e){
			TestLog.debug("NoSuchElementException ");
			e.printStackTrace();	    
			}
		}
		if (status == false) {
		    setResult(FAIL);
		}
	    }
	}
    }

    public void unInit() {
	TestLog.debug("Inside TuneApplication unInit");
	try {
	    streammanager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, (StreamListener) listener);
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

	if (streammanager != null) {
	    streammanager = null;
	}
    }
}
