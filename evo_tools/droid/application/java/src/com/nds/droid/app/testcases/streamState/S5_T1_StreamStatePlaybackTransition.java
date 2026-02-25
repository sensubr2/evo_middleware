package com.nds.droid.app.testcases.streamState;

import com.nds.core.FeatureNotSupportedException;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.droid.app.helper.EventListHelper;

/* During Live start service A  - Playback transition, request for new  Live  service B  */

public class S5_T1_StreamStatePlaybackTransition extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent firstXtvEvent;
	private DVBService currentService;
	private int currentChannelNo;
	private int channelNoOne;
	private int channelNoTwo;
	private int channelNoThree;
	private int channelNoFour;
	private XTVEvent firstEvent;
	private XTVEvent secondEvent;
	private XTVManager xtvMgr;
	private XTVEventLocator firstPlayBackEvent;
	private XTVEventLocator secondPlayBackEvent;
	private boolean streamStartNotificationLiveStarted = false;
	private boolean secondtunedCalled = false;
	private boolean thirdtunedCalled = false;
	private boolean fourthtunedCalled = false;
	private boolean streamNotificationRecieved = false;
	private boolean streamStopCalled = false;
	private boolean streamStoppedNotification = false;
	private boolean streamStartNotification = false;
	private boolean firstServiceTuned = false;
	private boolean secondServiceTuned = false;
	private boolean thirdServiceTuned = false;
	private boolean fourthServiceTuned = false;
	private boolean firstPBTriggered = false;
	private boolean firstPBStarted = false;
	private boolean secondPBTriggered = false;
	private boolean secondPBStarted = false;
	private boolean thirdPBTriggered = false;
	private boolean thirdPBStarted = false;
	private boolean fourthPBTriggered = false;
	private boolean fourthPBStarted = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();
		streamManager = StreamManager.getInstance();
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvMgr = XTVManager.getInstance();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

		try {
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.debug("register");
			serviceList = serviceSelector.createServiceList(streamStateSuite.serviceFilterMask);
			TestLog.debug("service list");
			TestLog.debug("serviceList size is : " + serviceList.size());

			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.debug("xtvEventList size-->" + xtvEventList.size());

			if ((xtvEventList == null) || (xtvEventList.size() < 2)) {
				TestLog.debug("recorded event list size is less than two");
				return false;
			} else {

				for (int i = 0; i < xtvEventList.size(); i++) {
					XTVEvent event = (XTVEvent) xtvEventList.elementAt(i);

					TestLog.debug("Name of event" + event.getName());
					TestLog.debug(" event duration " + event.getEventDuration());
					TestLog.debug(" event start time  " + event.getEventStartTime());
				}

				firstEvent = (XTVEvent) xtvEventList.elementAt(0);
				firstPlayBackEvent = (XTVEventLocator) firstEvent .getEventLocator();

				secondEvent = (XTVEvent) xtvEventList.elementAt(0);
				secondPlayBackEvent = (XTVEventLocator) secondEvent .getEventLocator();

				if (serviceList.size() > 0) {
					// FIRST Tune to service A
					serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
					channelNoOne = serviceSelector.getCurrentChannelNumber();
					TestLog.debug("FIRST TUNE TRIGGERED >> Tuned to channel at index : " + streamStateSuite.indexOfRec1Service + " >> " + channelNoOne);
					stall(EventListHelper.WAIT_FOR_CHANGE);
					TestLog.debug("Stall for 15 sec");
				}
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException " + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException " + e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("StreamException " + e.getMessage());
		} catch (FeatureNotSupportedException e) {
			TestLog.debug("FeatureNotSupportedException " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException " + e.getMessage());
		} catch (InvalidServiceFilterException e) {
			TestLog.debug("InvalidServiceFilterException " + e.getMessage());
		} catch (BookingException e) {
				TestLog.debug("BookingException : " + e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute");

		if (streamStartNotificationLiveStarted) {
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			try {
				xtvEventList = (XTVEventList) XTVManager.getInstance()
						.getXTVEventList(xEventFilter,
								XTVSortType.EVENT_START_TIME);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.debug("BookingException : " + e.getMessage());
			}

			TestLog.debug("xtvEventList size : " + xtvEventList.size());

			if (xtvEventList.size() < 0) {
				TestLog.debug("XTVEvent list size is less than zero");
				return;
			}

			firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);

			try {
				// FIRST Playback started
				firstPBTriggered = true;
				streamManager.playback((XTVEventLocator) firstXtvEvent.getEventLocator(), 0);
				TestLog.debug("FIRST PLAYBACK TRIGGERED >> 1st Event >> Wait time is 40 secs");
				stall(EventListHelper.WAIT_FOR_PLAYBACK);

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessage());
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException : " + e.getMessage());
			}
		} else {
			TestLog.debug("Live not started");
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("streamstateChanged callback");
		TestLog.debug("streamType : " + streamType + " newState : " + newState);

		streamNotificationRecieved = true;

		if ((streamStopCalled) && (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog.debug("streamstateChanged callback called for STREAM_STOPPED ");
			streamStoppedNotification = true;
			streamStopCalled = false;
		}

		if ((streamType == StreamType.LIVE) && (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.debug("first time streamstateChanged callback");

			if ( streamStartNotificationLiveStarted == false ) {
				serviceSelector.getCurrentChannelNumber();
				try {
					currentService = (DVBService) StreamManager.getInstance().getStream().getService();
					currentChannelNo = currentService.getServiceChannelNumber();

					TestLog.debug("currentChannelNo " + currentChannelNo);
					TestLog.debug("channelNoOne " + channelNoOne);
					TestLog.debug("FIRST TUNE >> STREAM_STARTED >> " + currentChannelNo);
					if (currentChannelNo == channelNoOne) {
						streamStartNotificationLiveStarted = true;
						firstServiceTuned = true;
						TestLog.debug(" tuned to first service  currentChannelNo--> " + currentChannelNo + " channelNoOne  " + channelNoOne);
					}

					// stop all stream
					streamManager.getStream().stop();
					TestLog.debug("Stream Stopped called for First tune. Wait time is 30 secs");
					streamStopCalled = true;
					stall(EventListHelper.WAIT_FOR_NOTIFICATION);

				} catch (StreamException e) {
					TestLog.debug("StreamException----->" + e.getMessageId());
				}
			}

			if (secondtunedCalled) {
				TestLog.debug("second time  streamstateChanged callback");

				serviceSelector.getCurrentChannelNumber();
				secondtunedCalled = false;
				try {
					currentService = (DVBService) StreamManager.getInstance().getStream().getService();
					currentChannelNo = currentService.getServiceChannelNumber();

					TestLog.debug("currentChannelNo " + currentChannelNo);
					TestLog.debug("channelNoTwo " + channelNoTwo);
					TestLog.debug("SECOND TUNE >> STREAM_STARTED >> " + currentChannelNo);
					if (currentChannelNo == channelNoTwo) {
						secondServiceTuned = true;
						TestLog.debug(" tuned to second service  currentChannelNo--> " + currentChannelNo + " channelNoTwo  " + channelNoTwo);

						// SECOND Playback started
						secondPBTriggered = true;
						streamManager.playback(firstPlayBackEvent, 0);
						TestLog.debug("SECOND PLAYBACK TRIGGERED >> 1st Event ");
					}
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessageId());
				} catch (StreamException e) {
					TestLog.debug("StreamException----->" + e.getMessageId());
				}
			}

			if (thirdtunedCalled ) {
				TestLog.debug("third time  streamstateChanged callback");
				serviceSelector.getCurrentChannelNumber();
				thirdtunedCalled = false;
				try {
					currentService = (DVBService) StreamManager.getInstance().getStream().getService();
					currentChannelNo = currentService.getServiceChannelNumber();

					TestLog.debug("currentChannelNo " + currentChannelNo);
					TestLog.debug("channelNoThree " + channelNoThree);
					TestLog.debug("THIRD TUNE >> STREAM_STARTED >> " + currentChannelNo);
					if (currentChannelNo == channelNoThree) {
						thirdServiceTuned = true;
						TestLog.debug(" tuned to third service  currentChannelNo--> " + currentChannelNo + " channelNoThree  " + channelNoThree);

						// FOURTH Playback started
						fourthPBTriggered = true;
						streamManager.playback(secondPlayBackEvent, 0);
						TestLog.debug("FOURTH PLAYBACK TRIGGERED >> 2nd Event ");
					}
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessageId());
				} catch (StreamException e) {
					TestLog.debug("StreamException----->" + e.getMessageId());
				}
			}

			if (fourthtunedCalled ) {
				TestLog.debug("third time  streamstateChanged callback");
				serviceSelector.getCurrentChannelNumber();
				fourthtunedCalled = false;
				try {
					currentService = (DVBService) StreamManager.getInstance().getStream().getService();
					currentChannelNo = currentService.getServiceChannelNumber();

					TestLog.debug("currentChannelNo " + currentChannelNo);
					TestLog.debug("channelNoFour " + channelNoFour);
					TestLog.debug("FOURTH TUNE >> STREAM_STARTED >> " + currentChannelNo);
					if (currentChannelNo == channelNoFour) {
						fourthServiceTuned = true;
						TestLog.debug(" tuned to fourth service  currentChannelNo--> " + currentChannelNo + " channelNoFour  " + channelNoFour);
					}

					// stop all stream
					streamManager.getStream().stop();
					TestLog.debug("Stream Stopped for Fourth tune. Wait time is 30 secs");
					stall(EventListHelper.WAIT_FOR_NOTIFICATION);

				} catch (StreamException e) {
					TestLog.debug("StreamException----->" + e.getMessageId());
				}
			}
		}

		try {
			if ((newState == StreamStateListener.STREAM_STOPPED) && (streamType == StreamType.PLAYBACK)) {

				if (secondPBTriggered && secondPBStarted) {
					TestLog.debug("SECOND PLAYBACK >> 1st Event >> STREAM_STOPPED ");

					// THIRD Playback started
					thirdPBTriggered = true;
					streamManager.playback(firstPlayBackEvent, 0);
					TestLog.debug("THIRD PLAYBACK TRIGGERED >> 1st Event ");
					secondPBTriggered = false;
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("StreamException----->" + e.getMessageId());
		}

		try {
			if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.PLAYBACK)) {
				if (firstPBTriggered) {
					TestLog.debug("FIRST PLAYBACK >> 1st Event >> STREAM_STARTED ");
					firstPBStarted =  true;
					if (serviceList.size() > 1) {
						// SECOND Tune to service B
						serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
						secondtunedCalled = true;
						channelNoTwo = serviceSelector.getCurrentChannelNumber();
						TestLog.debug("SECOND TUNE TRIGGERED >> Tuned to channel at index: " + streamStateSuite.indexOfRec2Service + " >> " + channelNoTwo );
					}
					firstPBTriggered = false;
				}
				if (secondPBTriggered) {
					TestLog.debug("SECOND PLAYBACK >> 1st Event >> STREAM_STARTED ");
					secondPBStarted =  true;
					streamManager.getStream().stop();
					TestLog.debug("Stream Stopped for Second playback.");
				}

				if (thirdPBTriggered) {
					TestLog.debug("THIRD PLAYBACK >> 1st Event >> STREAM_STARTED ");
					thirdPBStarted =  true;
					if (serviceList.size() > 1) {
						// THIRD Tune to service B
						serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
						thirdtunedCalled = true;
						channelNoThree = serviceSelector.getCurrentChannelNumber();
						TestLog.debug("THIRD TUNE TRIGGERED >> Tuned to channel at index " + streamStateSuite.indexOfRec2Service + " >> " + channelNoThree );
					}
					thirdPBTriggered = false;
				}

				if (fourthPBTriggered) {
					TestLog.debug("FOURTH PLAYBACK >> 2nd Event >> STREAM_STARTED ");
					fourthPBStarted =  true;

					if (serviceList.size() > 1) {
						// FOURTH Tune to service A
						serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
						fourthtunedCalled = true;
						channelNoFour = serviceSelector.getCurrentChannelNumber();
						TestLog.debug("FOURT TUNE TRIGGERED >> Tuned to channel at index: " + streamStateSuite.indexOfRec1Service + " >> " + channelNoFour );
					}
					fourthPBTriggered = false;
				}
			}
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException " + e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("StreamException----->" + e.getMessageId());
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		try {
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		}

	        TestLog.debug("[unInit()] "  + "streamNotificationRecieved : " + streamNotificationRecieved + " streamStartNotificationLiveStarted : " + streamStartNotificationLiveStarted + " firstServiceTuned : " + firstServiceTuned + " firstPBStarted : " + firstPBStarted
										+ " secondServiceTuned : " + secondServiceTuned + " secondPBStarted : " + secondPBStarted + " thirdPBStarted : " + thirdPBStarted + " thirdServiceTuned : " + thirdServiceTuned
										+ " fourthPBStarted : " + fourthPBStarted + " fourthServiceTuned  : " + fourthServiceTuned + " streamStoppedNotification  : " + streamStoppedNotification );

	        if (streamNotificationRecieved && streamStartNotificationLiveStarted && firstServiceTuned && firstPBStarted && secondServiceTuned && secondPBStarted && thirdPBStarted && thirdServiceTuned && fourthPBStarted && fourthServiceTuned && streamStoppedNotification) {
	            TestLog.info("[unInit()] Testcase PASS for scenario");
	            setResult(PASS);
	        } else {
	            TestLog.debug("[unInit()] Testcase FAIL for scenario");
	            setResult(FAIL);
	        }

		serviceSelector = null;
		streamManager = null;
		serviceList = null;
		xEventFilter = null;
		xtvEventList = null;
		firstXtvEvent = null;
		firstPlayBackEvent = null;
		secondPlayBackEvent = null;
	}
}
