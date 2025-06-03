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
	                                     .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
	                 TestLog.debug("serviceList size is : " + serviceList.size());

	                 if (serviceList.size() > 1) {
		              serviceSelector.tuneToChannelByIndex(0);
		              TestLog.debug("Tuned to channel at index zero");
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
	       TestLog.debug("streamstateChanged callback");
	       TestLog.debug("streamType : " + streamType + " newState : " + newState);
	       TestLog.debug("testCaseCounter" + testCaseCounter);

	       /* During RBPlayback - Play back transition, a new Play back request */
	       if (testCaseCounter == 0) {
	             TestLog.debug("Usecase 1");

	       if ((streamType == StreamType.LIVE)
	                   && (newState == StreamStateListener.STREAM_STARTED)) {
	            livestarted = true;
	       }

	       if ((streamType == StreamType.RB_PLAYBACK)
	                  && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug("RBPlayBack Started for Usecase 1");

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

	             if (xtvEventList.size() < 2) {
	                    TestLog.debug("XTVEvent list size is less than 2 for Usecase1");
	                    return;
	             }

	             firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
                    secondXtvEvent = (XTVEvent) xtvEventList.elementAt(1);
	             try {
	                    streamManager.playback((XTVEventLocator) firstXtvEvent
	                                 .getEventLocator(), 0);
	                    TestLog.debug("First Event playedback for Usecase1");
	                    streamManager.playback((XTVEventLocator) secondXtvEvent
	                                 .getEventLocator(), 0);
	                    TestLog.debug("Second Event playedback for Usecase1");
	                    xtvEventId = ((XTVEventLocator) secondXtvEvent
	                                 .getEventLocator()).getXTVEventId();
	                    TestLog.debug("xtvEventId : " + xtvEventId);
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	              } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	              } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessage());
	              }
	       }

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
	                     TestLog.debug("Usecase 1 Pass : RBPlayback - Play back transition - a new Play back request");

	                 try {
	                        streamManager.getStream().stop();
	                        TestLog.debug("Stopped the stream");

	                        serviceSelector.tuneToChannelByIndex(1);
	                        lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	                        testCaseCounter++;

	                        TestLog.debug("Tuned channel number : " + lastTunedChannelNumber);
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
	             } else {
	                    TestLog.debug("XTVEventID doesnot match : usecase 1 failed");
	                    setResult(FAIL);
	             }
	       }
	}

	/* During RBPlayback - Playback transition, stop is request */
	  if (testCaseCounter == 1) {
	      TestLog.debug("Usecase 2");
	      if ((streamType == StreamType.LIVE)
	                  && (newState == StreamStateListener.STREAM_STARTED)) {
	            try {
	                    streamManager.getStream().setSpeed(0);
	                    TestLog.debug("Paused the current stream");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	            } catch (InvalidParameterException e) {
	                  TestLog.debug("InvalidParameterException : " + e.getMessage());
	            } catch (StreamException e) {
	                  TestLog.debug("StreamException : " + e.getMessageId());
	            }
	      }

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
	                    TestLog.debug("XTVEvent list size is less than 1 for use Case 2");
	                    return;
	             }

	             firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
	             try {
	                    currentStream = streamManager.getStream();
	                    streamManager.playback((XTVEventLocator) firstXtvEvent
	                                         .getEventLocator(), 0);
	                    TestLog.debug("First Event playedback for Usecase 2");
	                    currentStream.stop();
	                    TestLog.debug("Stream stopped called for Usecase 2");
	                    stopStreamCalled = true;
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	      }

	      if (stopStreamCalled) {
	              if (((streamType == StreamType.PLAYBACK) || (streamType == StreamType.RB_PLAYBACK))
	                          && (newState == StreamStateListener.STREAM_STOPPED)) {
	                    TestLog.debug("Usecase 2 Pass :RBPlayback - Playback transition - stop is request ");
	                    try {

	                        serviceSelector.tuneToChannelByIndex(0);
	                        lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	                        testCaseCounter++;

	                        TestLog.debug("Tuned channel number : " + lastTunedChannelNumber);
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
	             } else {
	                    TestLog.info("Usecase 2 Failed");
	                    setResult(FAIL);
	            }
	      }
       }

      /* During RBPlayback - Playback transition, new live is requested */
	 if (testCaseCounter == 2) {
	      TestLog.debug("Usecase 3");
	      if (!tunedToChannel) {
	           if ((streamType == StreamType.LIVE)
	                           && (newState == StreamStateListener.STREAM_STARTED)
	                           && !rbPlayBackStarted) {
	             try {
	                    streamManager.getStream().setSpeed(0);
	                    rbPlayBackStarted = true;
	                    TestLog.debug("Paused the current stream");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	          }
	      }
	      if ( rbPlayBackStarted == true ){
	      if ((streamType == StreamType.RB_PLAYBACK)
	                   && (newState == StreamStateListener.STREAM_STARTED) ) {
	             TestLog.debug("RBPlayBack Started for Usecase 3");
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
	                    TestLog.debug("XTVEvent list size is less than 1 for usecase 3");
	                    return;
	             }

	             firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);

	             try {
	                    currentStream = streamManager.getStream();
	                    streamManager.playback((XTVEventLocator) firstXtvEvent
	                                         .getEventLocator(), 0);
	                    TestLog.debug("First Event playedback for Usecase 3");
	                     rbPlayBackStarted = false;
	                     stall(EventListHelper.WAIT_FOR_CHANGE);
                    } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	         }
	      }
	      if ((streamType == StreamType.PLAYBACK) && (newState == StreamStateListener.STREAM_STARTED)) {
	            try {
	                    currentStream = streamManager.getStream();
	                    currentStream.stop();
	                    TestLog.debug("Stream stopped ");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             }  catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }

	      }
	      if ((streamType == StreamType.PLAYBACK) && (newState == StreamStateListener.STREAM_STOPPED)) {
	             try {
	                    serviceSelector.tuneToChannelByIndex(1);
	                    TestLog.debug("Tuned to channel at index 1 for Usecase 3");
	                    tunedToChannel = true;
	                    tunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	                    TestLog.debug("Tuned channel number : " + tunedChannelNumber);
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
	       if (tunedToChannel) {
	             if (((streamType == StreamType.LIVE) && (newState == StreamStateListener.STREAM_STARTED))) {
	                   try {
	                          decoderChannelnumber = ((DVBService) (streamManager
	                                        .getStream().getService()))
	                                         .getServiceChannelNumber();
	                          TestLog.debug("decoderChannelnumber : "
	                                        + decoderChannelnumber);
	                     } catch (StreamException e) {
	                           TestLog.debug("StreamException " + e.getMessage());
	                           return;
	                     }
	                      if (decoderChannelnumber == tunedChannelNumber) {
	                           TestLog.debug("Useccase 3 Pass: RBPlayback - Playback transition, new live is requested");
	                           tunedToChannel = false; // Reset for next test case

	                           try {
	                                     serviceSelector.tuneToChannelByIndex(0);
	                                     lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	                                     testCaseCounter++;

	                                     TestLog.debug("Tuned channel number : " + lastTunedChannelNumber);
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

	                    } else {
	                           TestLog.info("Usecase 3 Failed");
	                           setResult(FAIL);
	                    }
	             }
	        }
	}

       /* During RBPlayback - none transition, new playback is request */
	if (testCaseCounter == 3 ) {
	      TestLog.debug("Usecase 4");
	      if ((streamType == StreamType.LIVE)
	                    && (newState == StreamStateListener.STREAM_STARTED)) {
	             try {
	                    streamManager.getStream().setSpeed(0);
	                    TestLog.debug("Paused the current stream");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	      }

	      if ((streamType == StreamType.RB_PLAYBACK)
	                   && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug("RBPlayBack Started for Usecase 4");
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
	                    TestLog.debug("XTVEvent list size is less than 1 for Usecase 4");
	                     return;
	             }

	             try {
	                    streamManager.getStream().stop();
	                    TestLog.debug("Stopped the stream ");

	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (StreamException e) {
	                     TestLog.debug("StreamException : " + e.getMessageId());
	             }
	    }

	    if (((streamType == StreamType.RB_PLAYBACK))&& (newState == StreamStateListener.STREAM_STOPPED)) {
	             firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
	             try {
	                    streamManager.playback((XTVEventLocator) firstXtvEvent
	                                .getEventLocator(), 0);
	                    TestLog.debug("First Event playedback for Usecase 4");
	                    eventPlaybackCalled = true;
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	      }

	      if (eventPlaybackCalled) {
	            if ((streamType == StreamType.PLAYBACK)
	                          && (newState == StreamStateListener.STREAM_STARTED)) {
	                    TestLog.debug("Usecase 4 Passed");
	                    eventPlaybackCalled = false; // Reset for next test case
	                    try {
	                               streamManager.getStream().stop();
	                               TestLog.debug("Stopped the stream for usecase 5");
	                               stall(EventListHelper.WAIT_FOR_CHANGE);
	                    } catch (StreamException e) {
	                          TestLog.debug("StreamException : " + e.getMessageId());
	                    }
	              } else {
	                    TestLog.info("Usecase 4 Failed");
	                    setResult(FAIL);
	              }
	    }

	    if ((streamType == StreamType.PLAYBACK) && (newState == StreamStateListener.STREAM_STOPPED)) {
	             try {
	                    serviceSelector.tuneToChannelByIndex(0);
	                    TestLog.debug("Tuned to channel at index 0 for Usecase 5");

	                    testCaseCounter++;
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

	/* During RBPlayback - diff Playback transition, Playback should begin  */
	if (testCaseCounter == 4 ) {
	   	TestLog.debug("Usecase 5");
		if ((streamType == StreamType.LIVE)
	                   && (newState == StreamStateListener.STREAM_STARTED)) {
	              try {
	                    streamManager.getStream().setSpeed(0);
	                    TestLog.debug("Paused the current stream");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	       }

	       if ((streamType == StreamType.RB_PLAYBACK)
	                    && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug("RBPlayBack Started");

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

	              if (xtvEventList.size() < 1) {
	                    TestLog.debug("XTVEvent list size is less than 1");
	                    return;
	              }

	             xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
	             try {
	                    streamManager.playback((XTVEventLocator) xtvEvent
	                                      .getEventLocator(), 0);
	                    TestLog.debug(" Event playedback");
	                    stall(EventListHelper.WAIT_FOR_CHANGE);
	             } catch (InvalidParameterException e) {
	                   TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                   TestLog.debug("StreamException : " + e.getMessage());
	             }

	    }

	    if ((streamType == StreamType.PLAYBACK)
	                  && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug(": Usecase 5 PASS - RBPlayback - diff Playback transition - Playback should begin ");
	             setResult(PASS);
	             stall(0);
	    }

	}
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
