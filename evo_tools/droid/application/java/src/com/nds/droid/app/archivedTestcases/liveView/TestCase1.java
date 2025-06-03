package com.nds.droid.app.testcases.liveView;

import com.nds.droid.app.helper.ParameterExtractor;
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

public class TestCase1 extends TestCase {
    private TestCaseParam tcp = null;
    private String SequenceName = null;
    private ServiceSelector serviceSelector = null;
    private StreamManager streammanager = null;
    Listener listener = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	TestLog.debug("Inside init");
	tcp = param;
	SequenceName = sequenceId;
	serviceSelector = new ServiceSelector();
	listener = new Listener();
	streammanager = StreamManager.getInstance();

	try {
	    streammanager.registerListener(
		    StreamListener.STREAM_STATE_LISTENER, listener);
	    status = true;
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException");
	    e.printStackTrace();
	}

	return status;
    }

    public void execute() {
	boolean result = false;
	int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
	int channelNumber = -1;
	ServiceList serviceList = null;

	TestLog.debug("Inside execute");
	try {
	    channelNumber = ParameterExtractor.getIntParamValue(tcp,
		    "CHANNELNUMBER");
	    TestLog.debug("channelNumber is : " + channelNumber);
	    serviceList = serviceSelector.createServiceList(serviceFilter);
	    if (!serviceList.isEmpty()) {
		serviceSelector.tuneToChannel(channelNumber);
		stall(3000);
	    } else {
		setResult(PASS);
	    }
	    result = true;

	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("InvalidServiceFilterException");
	    e.printStackTrace();
	} catch (ServiceNotFoundException e) {
	    TestLog.debug("ServiceNotFoundException");
	    e.printStackTrace();
	} catch (InvalidLocatorException e) {
	    TestLog.debug("InvalidLocatorException");
	    e.printStackTrace();
	} catch (StreamException e) {
	    TestLog.debug("StreamException");
	    e.printStackTrace();
	} catch (IllegalArgumentException e) {
	    TestLog.debug("IllegalArgumentException");
	}

	if (result == false) {
	    setResult(FAIL);
	}
    }

    public class Listener implements StreamStateListener {

	public void streamStateChanged(int streamType, int newState) {
	    TestLog.debug("Inside TestCase1 Listener");

	    if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
		setResult(PASS);
	    } else {
		setResult(FAIL);
	    }
	}
    }

    public void unInit() {
	TestLog.debug("Inside TuneApplication unInit");
	try {
	    streammanager.deRegisterListener(
		    StreamListener.STREAM_STATE_LISTENER, listener);
	} catch (InvalidParameterException e) {
	    TestLog.debug("Got InvalidParameterException");
	    e.printStackTrace();
	}

	if (serviceSelector != null) {
	    serviceSelector = null;
	}

	if (tcp != null) {
	    tcp = null;
	}

	SequenceName = null;

	if (listener != null) {
	    listener = null;
	}

	if (streammanager != null) {
	    streammanager = null;
	}
    }

}
