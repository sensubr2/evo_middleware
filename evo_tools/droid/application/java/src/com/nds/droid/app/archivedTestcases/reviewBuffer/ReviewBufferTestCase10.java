package com.nds.droid.app.testcases.reviewBuffer;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/*Tune to a service,on RB,call pause, change to another channel*/

public class ReviewBufferTestCase10 extends TestCase implements
		StreamRBListener, StreamSpeedListener, StreamStateListener,ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
	private boolean RBStarted = false;
	boolean RbPause = false;
    private boolean passstatus;
	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 10 Init() : Start");

			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			streamManager = StreamManager.getInstance();
			service = (Service) serviceList.getCurrentElement();
			serviceLocator = service.getServiceLocator();
			if (!serviceList.isEmpty()) {
				TestLog.debug("service list size:" + serviceList.size());
				index = serviceList.findService(serviceLocator);
				TestLog.debug("Found at " + index);
				TestLog.debug("Registering RB_LISTENER:");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,
						this);
				TestLog.debug("Tuning to channel by index:");
				serviceSelector.tuneToChannelByIndex(index);
				/* Extra 5 seconds for Time manage */
				stall(stall15);
			} else {
				TestLog.debug("Empty service list");
			}
		} catch (InvalidServiceFilterException e) {
			TestLog.debug(" InvalidServiceFilterException "+e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug(" IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(" InvalidLocatorException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 10 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 10 execute() : Start");

		try {
			if (RBStarted) {
				TestLog.debug("Registering STREAM_SPEED_LISTENER");
				streamManager.registerListener(
						StreamSpeedListener.STREAM_SPEED_LISTENER, this);
				TestLog.debug("Setting speed to ZERO");
				streamManager.getStream().setSpeed(0);
				stall(stall3*2);
			} else {
				TestLog.debug("Not getting RB_started notification:");
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug(" IllegalArgumentException ");
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 10 execute() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("Reviewbuffer Test case 10 : Inside RBCallBack and newstate:" + newState);
		if (newState == RB_STARTED) {
			TestLog.debug("Review Buffer started");
			RBStarted = true;
			stall(0);
		} else {
			TestLog.debug("RB not started");
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("Reviewbuffer Test case 10 : Streamspeedchanged streamType: " + streamType + "newSpeed: " + newSpeed);

		try {
			if (newSpeed == 0 && streamType ==StreamType.RB_PLAYBACK) {
				TestLog.debug("Paused on RB");
					if (serviceList.hasNext()) {
						serviceSelector.channelUp();
					TestLog.debug("Registering STREAM_STATE_LISTENER");
					streamManager.registerListener(
							StreamStateListener.STREAM_STATE_LISTENER, this);
					stall(stall1);
				}
			} else {
				TestLog.debug("Not Paused on RB");
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(" InvalidLocatorException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug(" InvalidServiceException "+e.getMessageId());
			e.printStackTrace();
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Reviewbuffer Test case 10 : Inside streamStateChanged Callback streamtype="+streamType+" newstate="+newState );

		try {
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
				passstatus=true;
			} else {
				TestLog.debug("Stream not started");
				passstatus=false;
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 10 unInit() : Start");
        if(passstatus==true)
        {
        	setResult(PASS);
        }
        else
        {
        	setResult(FAIL);
        }
		try {
			serviceSelector.channelUp();
			streamManager
					.deRegisterListener(StreamRBListener.RB_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException");
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException");
			e.printStackTrace();
		}
		try {
			streamManager.deRegisterListener(
					StreamSpeedListener.STREAM_SPEED_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}
		try {
			streamManager.deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		}

		serviceSelector = null;
		streamManager = null;
		serviceLocator = null;
		serviceList = null;
		TestLog.debug("Reviewbuffer Test case 10 unInit() : End");
	}

}
