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
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/*Tune to a service,call pause, check for RB - End of file*/

public class ReviewBufferTestCase20 extends TestCase implements
		StreamRBListener, StreamSpeedListener, StreamStateListener,
		StreamPositionListener,ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	private int index = 0;
	Service service;
	private int serviceFilter;
	ServiceLocator serviceLocator = null;
	private boolean status = false;
	static boolean statusPlay = false;
	private boolean statusPosition = false;
	private boolean isSupressNotification;
	private boolean passstatus;
	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 20 Init() : Start");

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
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException ");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug(" IllegalArgumentException ");
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(" InvalidLocatorException "+e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug(" StreamException "+e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 20 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 20 execute() : Start");
		if (status) {
			try {
				TestLog.debug("Registering StreamSpeedListener");
				streamManager.registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
				TestLog.debug("Registering StreamStateListener");
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("setting speed to ZERO:");
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Registering STREAM_POSITION_LISTENER");
				streamManager.registerListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
				stall(stall3*6);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException "+e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog.debug("RB_NOTSTARTED:");
		}
		TestLog.debug("Reviewbuffer Test case 20 execute() : End");
	}

	public void rbStateChanged(int newState) {

		TestLog.debug("Reviewbuffer Test case 20 : Inside RBCallBack and newstate:" + newState);
		if (newState == RB_STARTED) {
			TestLog.debug("RB started");
			status = true;
			stall(stall1);
		} else {
			TestLog.debug("RB not started");
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("Reviewbuffer Test case 20 : streamSpeedChanged: streamType: " + streamType
				+ "newSpeed: " + newSpeed);

		try {
			if (newSpeed == 0) {
				TestLog.debug("Setting speed to 2000 ");
				streamManager.getStream().setSpeed(2000);
				TestLog.debug("Event Paused");
				stall(stall1);
			} else {
				TestLog.debug("Event Not Paused");
			}
			if ((statusPlay) && (newSpeed == 2000)) {
				TestLog.debug("Event FAST-FORWARDED");
				stall(stall1);
				statusPosition = true;
			} else {
				TestLog
						.debug("Notification from RB_PLAYBACK Failed:Event Not FAST-FORWARDED ");
			}
		} catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Reviewbuffer Test case 20 : streamStateChanged: streamType: " + streamType
				+ "newState: " + newState);

		if (streamType == StreamType.RB_PLAYBACK) {
			TestLog.debug("Stream Started");
			statusPlay = true;
			stall(stall2*3);
		} else {
			TestLog.debug("Stream Not started");
		}
	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.debug("Reviewbuffer Test case 20 : Inside StreamPositionChanged");
		TestLog.debug("position origin : " + positionOrigin
				+ " and position offset : " + positionOffset);

		if (!isSupressNotification) {
			try {
				if ((statusPosition)
						&& (positionOrigin == StreamPositionOrigin.END)) {
					TestLog.debug("Stream positon END: Testcase passed");
					isSupressNotification = true;
					passstatus=true;
					stall(0);
				} else {
					TestLog.debug("Stream position is: " + positionOrigin);
					passstatus=false;
				}
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException");
				e.printStackTrace();
			}
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 20 unInit() : Start");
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
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException "+e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException "+e.getMessageId());
			e.printStackTrace();
		}
		try {
			streamManager.deRegisterListener(
					StreamSpeedListener.STREAM_SPEED_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		}
		try {
			streamManager.deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		}
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_POSITION_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException ");
			e.printStackTrace();
		}
		serviceSelector = null;
		streamManager = null;
		serviceLocator = null;
		serviceList = null;
		TestLog.debug("Reviewbuffer Test case 20 unInit() : End");
	}

}
