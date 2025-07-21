package com.nds.droid.app.testcases.reviewBuffer;

import java.util.Vector;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*Playback a recorded content, tune to a channel, check for RB start*/

public class ReviewBufferTestCase17 extends TestCase implements RecordListener,
		StreamStateListener, StreamRBListener{

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private StreamManager streamManager;
	private boolean streamStarted = false;
	private boolean recordStarted = false;
    private ServiceSelector serviceSelector;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean CurrentChannel = false;
	private boolean recordStopped = false;
	private boolean passstatus;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		recordHelper = new RecordHelper();

		try {
			recordHelper.deleteAllRecords();
			DVBEventList cuurentEventlist = EventListHelper.generateEventList();
			streamManager = StreamManager.getInstance();
			if ((cuurentEventlist.size() == 0) && (!CurrentChannel)) {
				TestLog.debug("Initial event list is 0");
				serviceSelector = new ServiceSelector();
				serviceSelector.tuneToChannel(eventListHelper
						.getChannel_number());
				stall(EventListHelper.WAIT_FOR_TUNE);
			} else {
				TestLog.debug("Event list available size is "
						+ cuurentEventlist.size());
				Event event = (Event) cuurentEventlist
						.elementAt(EventListHelper.SELECTED_EVENT_INDEX);
				recordHelper.registerRecordListener(this, null);
				TestLog.debug("Registered record listener");
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
				if (null != xtvEvent) {
					TestLog.debug("XTV Event for booked program ");
					stall(EventListHelper.WAIT_FOR_RECORDINGS);
				} else {
					TestLog.debug("Failed to book event");
				}
			}

		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.debug("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (StreamException e) {
			TestLog.debug("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidServiceException e) {
			TestLog.debug("Err: InvalidServiceException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidEventFilterException e) {
			TestLog.debug("Err: InvalidEventFilterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} 
		return true;
	}

	public void execute() {

		if (recordStarted) {
			recordHelper.cancelXTVEvent(xtvEvent,
					CancelOption.USER_RECORD_SUSPEND);
			stall(EventListHelper.WAIT_FOR_STREAM_CHANGE);
		}

		else {
			TestLog.debug("Record not started");
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.debug("Got record notification : " + type);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog.debug("Record Started");
			recordStarted = true;
		}

		if ((type == RecordNotificationType.RECORD_STOPED) && recordStarted
				&& !recordStopped) {
			TestLog.debug("RECORD_STOPED");
			recordStopped = true;

			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("Registered STREAM_STATE_LISTENER");
				PlaybackConfig playBackConfig = PlaybackConfig
						.getPlaybackConfig();
				playBackConfig
						.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
				TestLog.debug("SetPosition PLAYBACK_OFFSET_START");
				XTVEventLocator xtvEventLocator = recordHelper
						.getRecordedEventLocator();
				TestLog.debug("Got recorded eventlocator : " + xtvEventLocator);
				if (xtvEventLocator != null) {
					StreamManager.getInstance().playback(xtvEventLocator,
							playBackConfig);
					TestLog.debug("Playback called");
					stall(10000);
				}
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug("StreamException" + e.getMessageId());
			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);
        if(streamStarted==false)
		if ((newState == StreamStateListener.STREAM_STARTED) 
				&& (streamType == StreamType.PLAYBACK)) {
			try {
				streamStarted = true;
				TestLog.debug("STREAM_STARTED");
				streamManager.getStream().stop();
				stall(5000);
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException ");
				e.printStackTrace();
			}
		}
		if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted
				&& (streamType == StreamType.PLAYBACK)) {
			try {
				TestLog.debug("STREAM_STOPPED");
				TestLog.debug("Registered StreamRBListener");
				streamManager.registerListener(
						StreamRBListener.RB_LISTENER, this);
				System.out.println("inside statechange after registering");
				serviceSelector.tuneToChannel(eventListHelper
						.getChannel_number());
				CurrentChannel = true;
				
				stall(60000);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException " + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException ");
				e.printStackTrace();
			} catch (ServiceNotFoundException e) {
				TestLog.debug("ServiceNotFoundException");
				e.printStackTrace();
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException");
				e.printStackTrace();
			}
		} else {
			TestLog.debug("STREAM NOT STOPPED");
		}

	}

	public void rbStateChanged(int newState) {
		TestLog.debug("Inside RBCallBack and newstate:" + newState);
		if (newState == RB_STARTED) {
			TestLog.debug("RB started");
			passstatus=true; 
			stall(0);
		} else {
			TestLog.debug("RB not started");
		    passstatus=false;
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");
		if(passstatus==true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}

		try {
			recordHelper.deRegisterRecordListener(this, null);
			TestLog.debug("Inside uninit try block 1  ");
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		}

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.debug("Inside uninit try block 2  ");
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		}

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamRBListener.RB_LISTENER, this);
			TestLog.debug("Inside uninit try block 3  ");
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		}

		try {
			recordHelper.deleteAllRecords();
			TestLog.debug("Inside uninit try block 4a  ");
			serviceSelector.channelUp();
			TestLog.debug("Inside uninit try block 4b  ");
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in uninit " + e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ");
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
		} catch (Exception e) {
			TestLog.debug("Exception");
			e.printStackTrace();
		}
	

		recordHelper = null;
		xtvEvent = null;

	}

	
}
