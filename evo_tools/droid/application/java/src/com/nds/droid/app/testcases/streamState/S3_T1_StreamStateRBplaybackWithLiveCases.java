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

public class S3_T1_StreamStateRBplaybackWithLiveCases extends TestCase implements
	StreamStateListener {

    private ServiceSelector serviceSelector;
    private StreamManager streamManager;
    private ServiceList serviceList;
    private boolean rbPlayBackStarted = false;
    private int tunedChannelNumber;
    private int decoderChannelnumber;
    private boolean livestarted = false ;
    private XTVEventFilter xEventFilter;
    private XTVEventList xtvEventList;
    private XTVEvent firstXtvEvent;
    private boolean eventPlaybackCalled = false;
    private boolean streamStopCalled = false;
    private Stream currentStream;
    private boolean tuneCalled = false;
    private int lastTunedChannelNumber;
    private boolean catchUpCalled = false;

    private int testCaseCounter = 0;

    public boolean init(String sequenceId, TestCaseParam param) {

    	serviceSelector = new ServiceSelector();
    	streamManager = StreamManager.getInstance();

	try {
	     streamManager.registerListener(
	              StreamListener.STREAM_STATE_LISTENER, this);
	     serviceList = serviceSelector
                     .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
	     TestLog.debug("serviceList size is : " + serviceList.size());
	     if (serviceList.size() < 3) {
             TestLog.debug("List size not sufficient to run testcase");
	       return false;
	     }

	     serviceSelector.tuneToChannelByIndex(0);
	     lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	     TestLog.debug("Tuned to channel at index zero");
	     stall(15000);
	     TestLog.debug("Stall for 15 sec");

	} catch (IllegalArgumentException e) {
	TestLog.debug("IllegalArgumentException " + e.getMessage());
	} catch (ServiceNotFoundException e) {
	TestLog.debug("ServiceNotFoundException " + e.getMessage());
	} catch (InvalidLocatorException e) {
	TestLog.debug("InvalidLocatorException " + e.getMessage());
	} catch (StreamException e) {
	TestLog.debug("StreamException " + e.getMessageId());
	} catch (FeatureNotSupportedException e) {
	TestLog.debug("FeatureNotSupportedException " + e.getMessage());
	} catch (InvalidParameterException e) {
	TestLog.debug("InvalidParameterException " + e.getMessage());
	} catch (InvalidServiceFilterException e) {
	TestLog.debug("InvalidServiceFilterException " + e.getMessage());
	}

	return true;
    }

	public void execute() {
	TestLog.debug("Inside execute");

	if (livestarted) {
	       try {
	               streamManager.getStream().setSpeed(0);
	               TestLog.debug("Paused the current stream");
	               stall(25000);
	       } catch (InvalidParameterException e) {
	           TestLog.debug("InvalidParameterException : " + e.getMessage());
	       } catch (StreamException e) {
	           TestLog.debug("StreamException : " + e.getMessageId());
	       }
	} else {
                TestLog.debug("live not started");
       }

	}

    public void streamStateChanged(int streamType, int newState) {
    	TestLog.debug("streamStateChanged callback");
    	TestLog.debug("streamType : " + streamType + " newState : " + newState);
    	TestLog.debug("testCaseCounter : " + testCaseCounter );

             /* During RBPlayback - none transition, new live is request */
	if (testCaseCounter == 0 ){

	     TestLog.debug("Usecase 1");

	            if ((streamType == StreamType.LIVE)
	                         && (newState == StreamStateListener.STREAM_STARTED)
                                && !rbPlayBackStarted) {
	                  TestLog.debug("LIVE :STREAM_STARTED ");
	                  livestarted = true;
	            }
	            if ((streamType == StreamType.RB_PLAYBACK)
                                && (newState == StreamStateListener.STREAM_STARTED)) {
                         TestLog.debug("RBPlayBack Started");
                         livestarted = false;
                         try {
	                        streamManager.getStream().stop();
	                        TestLog.debug("Stopped the stream");

	                        serviceSelector.tuneToChannelByIndex(1);
	                        lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	                        testCaseCounter++;

	                        TestLog.debug("Tuned channel number : " + lastTunedChannelNumber);
	                        stall(15000);
	                        TestLog.debug("Stall for 15 sec");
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

	/* During RBPlayback - Live transition, new playback is requested */
	if ( testCaseCounter == 1 ){

	      TestLog.debug("Usecase 2");

	    if ((streamType == StreamType.LIVE)
	                 && (newState == StreamStateListener.STREAM_STARTED)
	                 && !rbPlayBackStarted) {

	                    try {
	                           decoderChannelnumber = ((DVBService) (streamManager
	                                        .getStream().getService()))
	                                        .getServiceChannelNumber();
	                           TestLog.debug("decoderChannelnumber : "
	                                         + decoderChannelnumber);
	                    } catch (StreamException e) {
	                          TestLog.debug("StreamException " + e.getMessage());
	                    }

	                    if (lastTunedChannelNumber == decoderChannelnumber) {
	                        TestLog.debug("Usecase 1 :RB playback - Stop - Live request success");

	                    try {
	                           streamManager.getStream().setSpeed(0);
	                           TestLog.debug("Paused the current stream");
	                           stall(5000);
	                    } catch (InvalidParameterException e) {
	                          TestLog.debug("InvalidParameterException : " + e.getMessage());
	                    } catch (StreamException e) {
	                          TestLog.debug("StreamException : " + e.getMessageId());
	                    }

	                    } else {
	                          TestLog
	                                        .debug("Mismatch in channel number : Usecase 1 failed");
	                          setResult(FAIL);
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
	                    setResult(FAIL);
                    }

	             firstXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
	             try {
	                    serviceSelector.tuneToChannelByIndex(1);
                           TestLog.debug("Tuned to channel");
                           streamManager.playback((XTVEventLocator) firstXtvEvent
	                               .getEventLocator(), 0);
	                    TestLog.debug("First Event playedback");
	                    eventPlaybackCalled = true;
	                    stall(35000);
	                    TestLog.debug("Stall for 15 sec");
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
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

	      if (eventPlaybackCalled) {
	             if ((streamType == StreamType.PLAYBACK)
	                          && (newState == StreamStateListener.STREAM_STARTED)) {

	             TestLog.debug("Usecase 2 :RB playback - Live request - Record Playback success");

	             try{

	                    streamManager.getStream().stop();
	                    TestLog.debug("Stopped the stream");

	                    serviceSelector.tuneToChannelByIndex(0);
	                    testCaseCounter++;

	                    TestLog.debug("Tuned to channel at index zero");
	                    stall(15000);
	                    TestLog.debug("Stall for 15 sec");

	             }catch (IllegalArgumentException e) {
	                  TestLog.debug("IllegalArgumentException " + e.getMessage());
	             } catch (ServiceNotFoundException e) {
	                  TestLog.debug("ServiceNotFoundException " + e.getMessage());
	             } catch (InvalidLocatorException e) {
	                  TestLog.debug("InvalidLocatorException " + e.getMessage());
	             } catch (StreamException e) {
	                  TestLog.debug("StreamException " + e.getMessageId());
	             } catch (FeatureNotSupportedException e) {
	                  TestLog.debug("FeatureNotSupportedException " + e.getMessage());
	             }
	           } 
	           else
	           {
	                    TestLog.debug("Usecase2 FAIL");
	                    setResult(FAIL);
	           }
	       }
	}

	/* During RBPlayback - Live transition, stop is requested */
	 if ( testCaseCounter == 2 ){
	        TestLog.debug("Usecase 3");

		  if ((streamType == StreamType.LIVE)
	                     && (newState == StreamStateListener.STREAM_STARTED)
	                     && !rbPlayBackStarted) {

	             TestLog.debug("Usecase3");
	             try {
	                    streamManager.getStream().setSpeed(0);
	                    TestLog.debug("Paused the current stream");
	                    stall(5000);
	             } catch (InvalidParameterException e) {
	                    TestLog.debug("InvalidParameterException : " + e.getMessage());
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             }
	         }

	         if ((streamType == StreamType.RB_PLAYBACK)
	                      && (newState == StreamStateListener.STREAM_STARTED)) {
	                 TestLog.debug("RBPlayBack Started in Listener");
	                 try {
	                     currentStream = streamManager.getStream();
	                     serviceSelector.tuneToChannelByIndex(1);
	                     TestLog.debug("Tuned to channel in Listener");

	                     currentStream.stop();
	                     TestLog.debug("Stream stopped called in Listener");
	                     streamStopCalled = true;
	                     stall(50000);
	                 } catch (StreamException e) {
	                       TestLog.debug("StreamException : " + e.getMessageId());
	                 } catch (IllegalArgumentException e) {
	                       TestLog.debug("IllegalArgumentException : "
	                                 + e.getMessage());
	                 } catch (ServiceNotFoundException e) {
	                       TestLog.debug("ServiceNotFoundException : "
	                                + e.getMessage());
	                 } catch (InvalidLocatorException e) {
	                       TestLog
	                               .debug("InvalidLocatorException : "
	                                + e.getMessage());
	                 }
	         }

	         if (streamStopCalled) {
	                 if (((streamType == StreamType.LIVE) || (streamType == StreamType.RB_PLAYBACK))
	                               && (newState == StreamStateListener.STREAM_STOPPED)) {

	                      TestLog.debug("Usecase 3 :RB playback - Live request - Stop Live success");
	                      testCaseCounter++;
	                      try{
	                           serviceSelector.tuneToChannelByIndex(0);
	                           TestLog.debug("Tuned to channel at index zero");
	                           stall(15000);
	                           TestLog.debug("Stall for 15 sec");
	                     }catch (IllegalArgumentException e) {
	                           TestLog.debug("IllegalArgumentException " + e.getMessage());
	                     } catch (ServiceNotFoundException e) {
	                           TestLog.debug("ServiceNotFoundException " + e.getMessage());
	                     } catch (InvalidLocatorException e) {
	                          TestLog.debug("InvalidLocatorException " + e.getMessage());
	                     } catch (StreamException e) {
	                          TestLog.debug("StreamException " + e.getMessageId());
	                     } catch (FeatureNotSupportedException e) {
	                          TestLog.debug("FeatureNotSupportedException " + e.getMessage());
	                     }
	              }
	              else
	              {
	                   TestLog.debug("Usecase 3 failed");
	                   setResult(FAIL);
	              }
	        }
	  }

	 /* During RBPlayback - Live transition, new live requested */
 	 if ( testCaseCounter == 3 ){

	      TestLog.debug("Usecase 4");
	      if ((streamType == StreamType.LIVE)
	                    && (newState == StreamStateListener.STREAM_STARTED)
	                    && !rbPlayBackStarted) {
	                    try {
	                           streamManager.getStream().setSpeed(0);
	                           TestLog.debug("Paused the current stream");
	                           stall(5000);
	                    } catch (InvalidParameterException e) {
	                          TestLog.debug("InvalidParameterException : " + e.getMessage());
	                    } catch (StreamException e) {
	                          TestLog.debug("StreamException : " + e.getMessageId());
	                    }
	      }

	      if ((streamType == StreamType.RB_PLAYBACK)
	                   && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug("RBPlayBack Started");
	             rbPlayBackStarted = true;
	             try {
	                    serviceSelector.tuneToChannelByIndex(1);
	                    TestLog.debug("Tuned to channel at index 1");
	                    serviceSelector.tuneToChannelByIndex(2);
	                    TestLog.debug("Tuned to channel at index 2");
	                    tuneCalled = true;
	                    lastTunedChannelNumber = serviceSelector
	                                 .getCurrentChannelNumber();
	                    TestLog.debug("lastTunedChannelNumber : "
	                                 + lastTunedChannelNumber);
	                    stall(15000);
	                    TestLog.debug("Stall for 15 sec");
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

	      if (tuneCalled) {
	             if ((streamType == StreamType.LIVE)
	                         && (newState == StreamStateListener.STREAM_STARTED)) {
	                    try {
	                           decoderChannelnumber = ((DVBService) (streamManager
	                                        .getStream().getService()))
	                                        .getServiceChannelNumber();
	                           TestLog.debug("decoderChannelnumber : "
                                               + decoderChannelnumber);
	                    } catch (StreamException e) {
	                           TestLog.debug("StreamException " + e.getMessage());
	                    }

	                    if (lastTunedChannelNumber == decoderChannelnumber) {

	                    TestLog.debug("Usecase 4 :RB playback - Mutliple Live request success");
	                    testCaseCounter++;
	                        try{
	                               serviceSelector.tuneToChannelByIndex(0);
	                               TestLog.debug("Tuned to channel at index zero");
	                               stall(15000);
	                               TestLog.debug("Stall for 15 sec");
	                        }catch (IllegalArgumentException e) {
	                             TestLog.debug("IllegalArgumentException " + e.getMessage());
	                        } catch (ServiceNotFoundException e) {
	                             TestLog.debug("ServiceNotFoundException " + e.getMessage());
	                        } catch (InvalidLocatorException e) {
	                             TestLog.debug("InvalidLocatorException " + e.getMessage());
	                        } catch (StreamException e) {
	                             TestLog.debug("StreamException " + e.getMessageId());
	                        }
	                    }
	                    else {
	                          TestLog.debug("Mismatch in channel number : Usecase 4 failed");
	                          setResult(FAIL);
	                    }
	               }
	         }
	}

	/* During RBPlayback - Same Live (Cathup Live), Same Live should begin */
	if ( testCaseCounter == 4 ){
	       TestLog.debug("Usecase 5");
	       if (!catchUpCalled) {
	             if ((streamType == StreamType.LIVE)
	                          && (newState == StreamStateListener.STREAM_STARTED)) {
	                          try {
	                                 streamManager.getStream().setSpeed(0);
	                                 TestLog.debug("Paused the current stream");
	                                 stall(5000);
	                          } catch (InvalidParameterException e) {
	                                TestLog.debug("InvalidParameterException : " + e.getMessage());
	                          } catch (StreamException e) {
	                                TestLog.debug("StreamException : " + e.getMessageId());
	                          }
	             }
	      }

	      if ((streamType == StreamType.RB_PLAYBACK)
	                    && (newState == StreamStateListener.STREAM_STARTED)) {
	             TestLog.debug("RBPlayBack Started");

	             try {
	                    lastTunedChannelNumber = serviceSelector
	                                .getCurrentChannelNumber();
	                    TestLog.debug("lastTunedChannelNumber : "
	                                + lastTunedChannelNumber);

	                    streamManager.getStream().catchLive();
	                    TestLog.debug("catch up live ");
	                    catchUpCalled = true;
	                    stall(30000);
	             }
	             catch (IllegalArgumentException e) {
	                   TestLog.debug("IllegalArgumentException " + e.getMessage());
	             }
	             catch (StreamException e) {
	                   TestLog.debug("StreamException " + e.getMessageId());
	             }
	      }

	      if (catchUpCalled) {
                    if ((streamType == StreamType.LIVE)
	                          && (newState == StreamStateListener.STREAM_STARTED)) {
	                    try {
	                          decoderChannelnumber = ((DVBService) (streamManager
	                                        .getStream().getService()))
	                                        .getServiceChannelNumber();
	                          TestLog.debug("decoderChannelnumber : "
	                                        + decoderChannelnumber);
	                    } catch (StreamException e) {
	                          TestLog
	                                         .debug("StreamException : while getting channel number "
                                                             + e.getMessageId());
	                    }

	                    if (lastTunedChannelNumber == decoderChannelnumber) {
	                          TestLog.debug("Usecase 5 :RB playback - catchup Live success");
	                          testCaseCounter++;

	                          try{
	                              streamManager.getStream().stop();
	                              TestLog.debug("Stopped the stream");

	                              serviceSelector.tuneToChannelByIndex(0);
	                              TestLog.debug("Tuned to channel at index zero");
	                              stall(15000);
	                              TestLog.debug("Stall for 15 sec");
	                          }catch (IllegalArgumentException e) {
	                               TestLog.debug("IllegalArgumentException " + e.getMessage());
	                          } catch (ServiceNotFoundException e) {
	                               TestLog.debug("ServiceNotFoundException " + e.getMessage());
	                          } catch (InvalidLocatorException e) {
	                               TestLog.debug("InvalidLocatorException " + e.getMessage());
	                          } catch (StreamException e) {
	                               TestLog.debug("StreamException " + e.getMessageId());
	                          } catch (FeatureNotSupportedException e) {
	                               TestLog.debug("FeatureNotSupportedException " + e.getMessage());
	                          }
	                    } else {
	                          TestLog
	                                         .debug("Mismatch in channel number : Usecase 5 failed");
	                          setResult(FAIL);
	                    }
	              }
	        }
	}

	/* During RBPlayback - new  Live ,  new  Live should begin */
	if ( testCaseCounter == 5 ){
	      TestLog.debug("Usecase 5");
	       if (!tuneCalled) {
	              if ((streamType == StreamType.LIVE)
	                           && (newState == StreamStateListener.STREAM_STARTED)) {
	                   try {
	                           streamManager.getStream().setSpeed(0);
	                           TestLog.debug("Paused the current stream");
	                           stall(5000);
	                   } catch (InvalidParameterException e) {
	                           TestLog.debug("InvalidParameterException : " + e.getMessage());
	                   } catch (StreamException e) {
	                           TestLog.debug("StreamException : " + e.getMessageId());
	                   }
	             }
	      }

	      if ((streamType == StreamType.RB_PLAYBACK)
	                   && (newState == StreamStateListener.STREAM_STARTED)) {
	            TestLog.debug("RBPlayBack Started");
	            try {
	                    serviceSelector.tuneToChannelByIndex(1);
	                    TestLog.debug("Tuned to channel");
	                    lastTunedChannelNumber = serviceSelector
	                                    .getCurrentChannelNumber();
	                    tuneCalled = true;
	                    stall(30000);
	             } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessageId());
	             } catch (IllegalArgumentException e) {
	                    TestLog.debug("IllegalArgumentException : " + e.getMessage());
	             } catch (ServiceNotFoundException e) {
	                    TestLog.debug("ServiceNotFoundException : " + e.getMessage());
                    } catch (InvalidLocatorException e) {
	                    TestLog.debug("InvalidLocatorException : " + e.getMessage());
                    }
	      }

	      if (tuneCalled) {
	             if ((streamType == StreamType.LIVE)
	                          && (newState == StreamStateListener.STREAM_STARTED)) {
	                   try {
	                           decoderChannelnumber = ((DVBService) (streamManager
	                                        .getStream().getService()))
	                                        .getServiceChannelNumber();
	                           TestLog.debug("decoderChannelnumber : "
	                                        + decoderChannelnumber);
	                   } catch (StreamException e) {
	                           TestLog
	                                        .debug("StreamException : while getting channel number "
	                                                    + e.getMessageId());
	                   }

	                   if (lastTunedChannelNumber == decoderChannelnumber) {
	                          TestLog.debug("Usecase 6 :RB playback - new Live success");
	                           setResult(PASS);
	                           testCaseCounter++;
	                           stall(0);
	                   } else {
	                           TestLog
	                                        .debug("Mismatch in channel number : Usecase 6 failed");
	                           setResult(FAIL);
	                   }
	             }
	      }
	   }
	}
	public void unInit() {
	TestLog.debug("Inside uninit");
	      try {
	             streamManager.getStream().stop();
	             stall(3000);
	      } catch (StreamException e) {
	            TestLog.debug("StreamException " + e.getMessageId());
             }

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
	}
}
