package com.nds.droid.app.testcases.streamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class S3_T2_StreamStateRBplaybackWithPlaybackCases extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent firstXtvEvent;
	private XTVEvent secondXtvEvent;
	private XTVEvent currentDecoderEvent;
	private int xtvEventId;
	private int decoderEventId;
	private boolean livestarted = false;
	private boolean stopStreamCalled = false;
	private Stream currentStream;
	private boolean rbPlayBackStarted = false;
	private boolean tunedToChannel = false;
	private boolean playBackCalled = false;
	private boolean stopped = false;
	private int tunedChannelNumber;
	private int decoderChannelnumber;
	private boolean eventPlaybackCalled = false;
	private int testCaseCounter = 0;
       private int lastTunedChannelNumber;


	private Service service;
	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted;
	private XTVEvent currentEvent;
	private int indexOfEvent;
	private XTVEventLocator currentPlayBackEvent;
	private XTVEventLocator xtvEventLocator;
	private int xtvId;
	private XTVEventLocator currentEventLocator;
	private int currentXTVEventID;
	private XTVManager xtvMgr;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();
		streamManager = StreamManager.getInstance();

		try {
	                 streamManager.registerListener(
	                 StreamListener.STREAM_STATE_LISTENER, this);
	                 serviceList = serviceSelector
	                                     .createServiceList(streamStateSuite.serviceFilterMask);
	                 TestLog.debug("serviceList size is : " + serviceList.size());

	                 if (serviceList.size() > 1) {
		              serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
		              TestLog.debug("Tuned to channel at index " + streamStateSuite.indexOfRec1Service);
	                     stall(EventListHelper.WAIT_FOR_CHANGE);
	                } else {
		             TestLog.debug("Not enough services available for testing.");
		              return false;
                       }
	       } catch (IllegalArgumentException e) {
	             TestLog.debug("IllegalArgumentException " + e.getMessage());
	             return false;
	       } catch (ServiceNotFoundException e) {
	             TestLog.debug("ServiceNotFoundException " + e.getMessage());
	             return false;
	       } catch (InvalidLocatorException e) {
	             TestLog.debug("InvalidLocatorException " + e.getMessage());
	              return false;
	       } catch (StreamException e) {
	             TestLog.debug("StreamException  in init " + e.getMessageId());
	             return false;
	       } catch (FeatureNotSupportedException e) {
	             TestLog.debug("FeatureNotSupportedException " + e.getMessage());
	             return false;
	       } catch (InvalidParameterException e) {
	             TestLog.debug("InvalidParameterException " + e.getMessage());
	             return false;
	       } catch (InvalidServiceFilterException e) {
	             TestLog.debug("InvalidServiceFilterException " + e.getMessage());
	              return false;
	       }
	       return true;
	}

	public void execute() {
	      TestLog.debug("Inside execute");

	      if (livestarted) {
	             try {
	                    streamManager.getStream().setSpeed(0);
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	                    TestLog.debug("Paused current stream");
	             } catch (InvalidParameterException e) {
	                   TestLog.debug("InvalidParameterException : " + e.getMessage());
	              } catch (StreamException e) {
	                   TestLog.debug("StreamException : in  " + e.getMessageId());
	              }
	      } else {
	                   TestLog.debug("live  not started");
	      }
	}

	public void streamStateChanged(int streamType, int newState) {
		boolean incrementTestCounter = false;
		TestLog.debug("streamStateChanged ENTER callback");
		TestLog.debug("streamType ENTER : " + streamType + " newState : " + newState);
		TestLog.debug("testCaseCounter ENTER  : " + testCaseCounter);
		TestLog.debug("incrementTestCounter ENTER : " + incrementTestCounter);
	
		if (testCaseCounter == 0) {
			TestLog.debug("testCaseCounter is 0");
			TestLog.debug("Usecase 0");
	
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.debug("LIVE :STREAM_STARTED ");
				livestarted = true;
				incrementTestCounter = true;
			}
		}
	
		if (testCaseCounter == 1) {
			TestLog.debug("testCaseCounter is 1");
			TestLog.debug("Usecase 1");
	
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				TestLog.debug("LIVE :STREAM_STOPPED");
				livestarted = false;
				incrementTestCounter = true;
			}
		}
	
		if (testCaseCounter == 2) {
			TestLog.debug("testCaseCounter is 2");
			TestLog.debug("Usecase 2");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.debug("RBPlayBack Started for Usecase 2");
	
				xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
				try {
					xtvEventList = (XTVEventList) XTVManager.getInstance()
							.getXTVEventList(xEventFilter,
									XTVSortType.EVENT_START_TIME);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
					return;
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessage());
					return;
				}
	
				TestLog.debug("xtvEventList size : " + xtvEventList.size());
	
				if (xtvEventList.size() < 1) {
					TestLog.debug("XTVEvent list size is less than 1 for Usecase2");
					return;
				}
	
				firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				try {
					incrementTestCounter = true;
					streamManager.playback((XTVEventLocator) firstXtvEvent
							.getEventLocator(), 0);
					TestLog.debug("First Event playedback for Usecase1");
					xtvEventId = ((XTVEventLocator) firstXtvEvent
							.getEventLocator()).getXTVEventId();
					TestLog.debug("xtvEventId : " + xtvEventId);
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 3) {
			TestLog.debug("testCaseCounter is 3");
			TestLog.debug("Usecase 3");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				TestLog.debug("RBPlayBack Stopped");
				incrementTestCounter = true;
			}
		}
	
		if (testCaseCounter == 4) {
			TestLog.debug("testCaseCounter is 4");
			TestLog.debug("Usecase 4");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				try {
					currentDecoderEvent = (XTVEvent) streamManager.getStream()
							.getCurrentDecoderEvent();
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
					return;
				}
	
				decoderEventId = ((XTVEventLocator) currentDecoderEvent
						.getEventLocator()).getXTVEventId();
				TestLog.debug("decoderEventId : " + decoderEventId);
				TestLog.debug("xtvEventId : " + xtvEventId);
	
				if (xtvEventId == decoderEventId) {
					TestLog.debug("Usecase 4 Pass : eventID comparision success");
	
					try {
						incrementTestCounter = true;
						streamManager.getStream().stop();
						TestLog.debug("Stopped the stream");
	
						stall(EventListHelper.WAIT_FOR_CHANGE);
					} catch (StreamException e) {
						TestLog.debug("StreamException : " + e.getMessage());
					}
				} else {
					TestLog.debug("XTVEventID doesnot match : usecase 1 failed");
					setResult(FAIL);
				}
			}
		}
	
		if (testCaseCounter == 5) {
			TestLog.debug("testCaseCounter is 5");
			TestLog.debug("Usecase 5");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
	
				try {
					incrementTestCounter = true;
					serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
					lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	
					TestLog.debug("Tuned channel number at Index : " + streamStateSuite.indexOfRec2Service + " channel number: " + lastTunedChannelNumber);
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				} catch (IllegalArgumentException e) {
					TestLog.debug("IllegalArgumentException : " + e.getMessage());
				} catch (ServiceNotFoundException e) {
					TestLog.debug("ServiceNotFoundException : " + e.getMessage());
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 6) {
			TestLog.debug("testCaseCounter is 6");
			TestLog.debug("Usecase 6");
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				try {
					streamManager.getStream().setSpeed(0);
					rbPlayBackStarted = true;
					incrementTestCounter = true;
					TestLog.debug("Paused the current stream");
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
				}
			}
		}
	
		if (testCaseCounter == 7) {
			TestLog.debug("testCaseCounter is 7");
			TestLog.debug("Usecase 7");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.debug("RBPlayBack Started for Usecase 2");
	
				xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
				try {
					xtvEventList = (XTVEventList) XTVManager.getInstance()
							.getXTVEventList(xEventFilter,
									XTVSortType.EVENT_START_TIME);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
					return;
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessage());
					return;
				}
	
				TestLog.debug("xtvEventList size : " + xtvEventList.size());
	
				if (xtvEventList.size() < 1) {
					TestLog.debug("XTVEvent list size is less than 1 for Usecase7");
					return;
				}
	
				firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				try {
					incrementTestCounter = true;
					streamManager.playback((XTVEventLocator) firstXtvEvent
							.getEventLocator(), 0);
					TestLog.debug("First Event playedback for Usecase7");
					xtvEventId = ((XTVEventLocator) firstXtvEvent
							.getEventLocator()).getXTVEventId();
					TestLog.debug("xtvEventId : " + xtvEventId);
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 8) {
			TestLog.debug("testCaseCounter is 8");
			TestLog.debug("Usecase 8");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				TestLog.debug("RBPlayBack Stopped");
				incrementTestCounter = true;
			}
		}
	
		if (testCaseCounter == 9) {
			TestLog.debug("testCaseCounter is 9");
			TestLog.debug("Usecase 9");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				try {
					currentDecoderEvent = (XTVEvent) streamManager.getStream()
							.getCurrentDecoderEvent();
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
					return;
				}
	
				decoderEventId = ((XTVEventLocator) currentDecoderEvent
						.getEventLocator()).getXTVEventId();
				TestLog.debug("decoderEventId : " + decoderEventId);
				TestLog.debug("xtvEventId : " + xtvEventId);
	
				if (xtvEventId == decoderEventId) {
					TestLog.debug("Usecase 9 Pass : RBPlayback - Play back transition - a new Play back request");
	
					try {
						incrementTestCounter = true;
						streamManager.getStream().stop();
						TestLog.debug("Stopped the stream");
	
						stall(EventListHelper.WAIT_FOR_CHANGE);
					} catch (StreamException e) {
						TestLog.debug("StreamException : " + e.getMessage());
					}
				} else {
					TestLog.debug("XTVEventID doesnot match : usecase 1 failed");
					setResult(FAIL);
				}
			}
		}
	
		if (testCaseCounter == 10) {
			TestLog.debug("testCaseCounter is 10");
			TestLog.debug("Usecase 10");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
	
				try {
					incrementTestCounter = true;
					serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
					lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	
					TestLog.debug("Tuned channel number at Index : " + streamStateSuite.indexOfRec1Service + " channel number : " + lastTunedChannelNumber);
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				} catch (IllegalArgumentException e) {
					TestLog.debug("IllegalArgumentException : " + e.getMessage());
				} catch (ServiceNotFoundException e) {
					TestLog.debug("ServiceNotFoundException : " + e.getMessage());
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 11) {
			TestLog.debug("testCaseCounter is 11");
			TestLog.debug("Usecase 11");
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				try {
					streamManager.getStream().setSpeed(0);
					rbPlayBackStarted = true;
					incrementTestCounter = true;
					TestLog.debug("Paused the current stream");
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
				}
			}
		}
	
		if (testCaseCounter == 12) {
			TestLog.debug("testCaseCounter is 12");
			TestLog.debug("Usecase 12");
	
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				TestLog.debug("LIVE :STREAM_STOPPED");
				livestarted = false;
				incrementTestCounter = true;
			}
		}
	
		if (testCaseCounter == 13) {
			TestLog.debug("testCaseCounter is 13");
			TestLog.debug("Usecase 13");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
	
				TestLog.debug("Usecase 13 inside");
	
				try {
					incrementTestCounter = true;
					streamManager.getStream().stop();
					TestLog.debug("Stopped the stream");
	
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 14) {
			TestLog.debug("testCaseCounter is 14");
			TestLog.debug("Usecase 14");
	
			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				TestLog.debug("RBPlayBack Started for Usecase 14");
	
				xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
				try {
					xtvEventList = (XTVEventList) XTVManager.getInstance()
							.getXTVEventList(xEventFilter,
									XTVSortType.EVENT_START_TIME);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
					return;
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessage());
					return;
				}
	
				TestLog.debug("xtvEventList size : " + xtvEventList.size());
	
				if (xtvEventList.size() < 1) {
					TestLog.debug("XTVEvent list size is less than 1 for Usecase14");
					return;
				}
	
				firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				try {
					incrementTestCounter = true;
					streamManager.playback((XTVEventLocator) firstXtvEvent
							.getEventLocator(), 0);
					TestLog.debug("First Event playedback for Usecase7");
					xtvEventId = ((XTVEventLocator) firstXtvEvent
							.getEventLocator()).getXTVEventId();
					TestLog.debug("xtvEventId : " + xtvEventId);
					stall(EventListHelper.WAIT_FOR_CHANGE);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessage());
				}
			}
		}
	
		if (testCaseCounter == 15) {
			TestLog.debug("testCaseCounter is 15");
			TestLog.debug("Usecase 15");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				try {
					currentDecoderEvent = (XTVEvent) streamManager.getStream()
							.getCurrentDecoderEvent();
				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
					return;
				}
	
				decoderEventId = ((XTVEventLocator) currentDecoderEvent
						.getEventLocator()).getXTVEventId();
				TestLog.debug("decoderEventId : " + decoderEventId);
				TestLog.debug("xtvEventId : " + xtvEventId);
	
				if (xtvEventId == decoderEventId) {
					TestLog.debug("Usecase 15 Pass : RBPlayback - Play back transition - a new Play back request");
	
					try {
						incrementTestCounter = true;
						streamManager.getStream().stop();
						TestLog.debug("Stopped the stream");
	
						stall(EventListHelper.WAIT_FOR_CHANGE);
					} catch (StreamException e) {
						TestLog.debug("StreamException : " + e.getMessage());
					}
				} else {
					TestLog.debug("XTVEventID doesnot match : usecase 1 failed");
					setResult(FAIL);
				}
			}
		}
	
		if (testCaseCounter == 16) {
			TestLog.debug("testCaseCounter is 16");
			TestLog.debug("Usecase 16");
	
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				setResult(PASS);
				stall(0);
			}
		}
	
		if (incrementTestCounter == true) {
			++testCaseCounter;
		}

		TestLog.debug("streamType EXIT : " + streamType + " newState : " + newState);
		TestLog.debug("testCaseCounter EXIT  : " + testCaseCounter);
		TestLog.debug("incrementTestCounter EXIT : " + incrementTestCounter);
		TestLog.debug("streamStateChanged EXIT callback");		
	}

	public void unInit() {
	      TestLog.debug("Inside uninit");

	       try {
	              streamManager.deRegisterListener(
	                         StreamListener.STREAM_STATE_LISTENER, this);
              } catch (InvalidParameterException e) {
                    TestLog.debug("InvalidParameterException : " + e.getMessage());
              }

	       serviceSelector = null;
	       streamManager = null;
	       serviceList = null;
	       xEventFilter = null;
	       xtvEventList = null;
	       firstXtvEvent = null;
	       secondXtvEvent = null;
	       currentDecoderEvent = null;
	}
}
