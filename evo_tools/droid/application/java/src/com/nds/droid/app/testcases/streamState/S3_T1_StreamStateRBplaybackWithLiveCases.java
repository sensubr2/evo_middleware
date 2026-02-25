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
                     .createServiceList(streamStateSuite.serviceFilterMask);
	     TestLog.debug("serviceList size is : " + serviceList.size());
	     if (serviceList.size() < 3) {
             TestLog.debug("List size not sufficient to run testcase");
	       return false;
	     }

	     serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
	     lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
	     TestLog.debug("Tuned to channel at index : " + streamStateSuite.indexOfRec1Service);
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
            TestLog.debug("RBPlayBack Started");
            livestarted = false;
            try {
                streamManager.getStream().stop();
                TestLog.debug("Stopped the stream");
                incrementTestCounter = true;
                stall(15000);
                TestLog.debug("Stall for 15 sec");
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
            try {
                serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
                lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
                incrementTestCounter = true;

                TestLog.debug("Tuned channel number at index : " + streamStateSuite.indexOfRec2Service + " channel number :" + lastTunedChannelNumber);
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

    if (testCaseCounter == 4) {
        TestLog.debug("testCaseCounter is 4");
        TestLog.debug("Usecase 4");
        if ((streamType == StreamType.LIVE)
                && (newState == StreamStateListener.STREAM_STARTED)) {
            try {
                streamManager.getStream().setSpeed(0);
                incrementTestCounter = true;
                TestLog.debug("Paused the current stream");
                stall(15000);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException : " + e.getMessage());
            } catch (StreamException e) {
                TestLog.debug("StreamException : " + e.getMessageId());
            }
        }
    }

    if (testCaseCounter == 5) {
        TestLog.debug("testCaseCounter is 5");
        TestLog.debug("Usecase 5");

        if ((streamType == StreamType.LIVE)
                && (newState == StreamStateListener.STREAM_STOPPED)) {
            TestLog.debug("LIVE :STREAM_STOPPED");
            livestarted = false;
            incrementTestCounter = true;
        }
    }

    if (testCaseCounter == 6) {
        TestLog.debug("testCaseCounter is 6");
        TestLog.debug("Usecase 6");

        if ((streamType == StreamType.RB_PLAYBACK)
                && (newState == StreamStateListener.STREAM_STARTED)) {
            TestLog.debug("RBPlayBack Started");
            livestarted = false;
            try {
                streamManager.getStream().stop();
                TestLog.debug("Stopped the stream");
                incrementTestCounter = true;
                stall(15000);
                TestLog.debug("Stall for 15 sec");
            } catch (StreamException e) {
                TestLog.debug("StreamException : " + e.getMessage());
            }
        }
    }

    if (testCaseCounter == 7) {
        TestLog.debug("testCaseCounter is 7");
        TestLog.debug("Usecase 7");
        if ((streamType == StreamType.RB_PLAYBACK)
                && (newState == StreamStateListener.STREAM_STOPPED)) {
            TestLog.debug("RBPlayBack Stopped");

            try {
                serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
                lastTunedChannelNumber = serviceSelector.getCurrentChannelNumber();
                incrementTestCounter = true;

                TestLog.debug("Tuned channel number at index : " + streamStateSuite.indexOfRec1Service + " channel number: " + lastTunedChannelNumber);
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

    if (testCaseCounter == 8) {
        TestLog.debug("testCaseCounter is 8");
        TestLog.debug("Usecase 8");

        if ((streamType == StreamType.LIVE)
                && (newState == StreamStateListener.STREAM_STARTED)) {
            try {
                streamManager.getStream().setSpeed(0);
                incrementTestCounter = true;
                TestLog.debug("Paused the current stream");
                stall(15000);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException : " + e.getMessage());
            } catch (StreamException e) {
                TestLog.debug("StreamException : " + e.getMessageId());
            }
        }
    }

    if (testCaseCounter == 9) {
        TestLog.debug("testCaseCounter is 9");
        TestLog.debug("Usecase 9");

        if ((streamType == StreamType.LIVE)
                && (newState == StreamStateListener.STREAM_STOPPED)) {
            TestLog.debug("LIVE :STREAM_STOPPED");
            livestarted = false;
            incrementTestCounter = true;
        }
    }

    if (testCaseCounter == 10) {
        TestLog.debug("testCaseCounter is 10");
        TestLog.debug("Usecase 10");

        if ((streamType == StreamType.RB_PLAYBACK)
                && (newState == StreamStateListener.STREAM_STARTED)) {
            TestLog.debug("RBPlayBack Started in Listener");

            try {
                streamManager.getStream().catchLive();
                TestLog.debug("catch up live ");
                catchUpCalled = true;
                livestarted = false;
                incrementTestCounter = true;
                stall(30000);
            } catch (IllegalArgumentException e) {
                TestLog.debug("IllegalArgumentException " + e.getMessage());
            } catch (StreamException e) {
                TestLog.debug("StreamException " + e.getMessageId());
            }
        }
    }

    if (testCaseCounter == 11) {
        TestLog.debug("testCaseCounter is 11");
        TestLog.debug("Usecase 11");

        if ((streamType == StreamType.RB_PLAYBACK)
                && (newState == StreamStateListener.STREAM_STOPPED)) {
            TestLog.debug("RBPlayBack Stopped");
            livestarted = false;
            incrementTestCounter = true;
        }
    }

    if (testCaseCounter == 12) {
        TestLog.debug("testCaseCounter is 12");
        TestLog.debug("Usecase 12");

        if ((streamType == StreamType.LIVE)
                && (newState == StreamStateListener.STREAM_STARTED)) {

            try {
                livestarted = true;
                decoderChannelnumber = ((DVBService) (streamManager
                        .getStream().getService()))
                        .getServiceChannelNumber();
                TestLog.debug("decoderChannelnumber : "
                        + decoderChannelnumber);
                TestLog.debug("lastTunedChannelNumber : "
                        + lastTunedChannelNumber);
            } catch (StreamException e) {
                TestLog.debug("StreamException " + e.getMessage());
            }

            if (lastTunedChannelNumber == decoderChannelnumber) {
                incrementTestCounter = true;
                setResult(PASS);
                stall(0);
            }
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
