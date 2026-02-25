package com.nds.droid.app.testcases.streamState;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.core.FeatureNotSupportedException;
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
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/**
 * TestCase for verifying Revie Buffer (RB) Playback trick modes.
 * This single test case can handle:
 * 1. Forward playback and speed change verification.
 * 2. Rewind playback, speed change, and Beginning-Of-File (BOF) verification.
 * 3. Fast-Forward playback, speed change, and End-Of-File (EOF) verification.
 *
 * The specific mode is determined by a TestCaseParam "trickMode" in the init() method.
 * Expected values for "trickMode": "FORWARD", "REWIND_BOF", "FF_EOF".
 */
public class S3_T3_StreamStateRBplaybackWithTrickModeCases extends TestCase implements
        StreamStateListener, StreamSpeedListener, StreamPositionListener {


    private ServiceSelector serviceSelector;
    private StreamManager streamManager;
    private ServiceList serviceList;

    private int expectedSpeed;
    private int currentTrickMode;

    private boolean liveStarted = false;
    private boolean trickModeActionInitiated = false;
    private boolean streamSpeedChangedCorrectly = false;
    private boolean testCaseConcluded = false;
    private boolean targetPositionMet = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("init: sequenceId=" + sequenceId);
        serviceSelector = new ServiceSelector();
        streamManager = StreamManager.getInstance();

            currentTrickMode = 0;
            TestLog.debug("Current Trick Mode: " + currentTrickMode);
            expectedSpeed = streamStateSuite.FORWARD;

           TestLog.debug("Expected speed for " + currentTrickMode + ": " + expectedSpeed);

	     try {
	             streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
	             serviceList = serviceSelector.createServiceList(streamStateSuite.serviceFilterMask);
	             TestLog.debug("serviceList size is : " + serviceList.size());

	             if (serviceList.size() > 0) {
	                  serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
	                  TestLog.debug("Tuned to channel at index " + streamStateSuite.indexOfRec1Service +  ". Stalling for 15s for live stream to start.");
	                  stall(EventListHelper.WAIT_FOR_CHANGE);
	             } else {
	                 TestLog.debug("No services found. Cannot proceed.");
	                 return false;
	             }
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
	     } catch (InvalidParameterException e) {
	          TestLog.debug("InvalidParameterException " + e.getMessage());
	     } catch (InvalidServiceFilterException e) {
	          TestLog.debug("InvalidServiceFilterException " + e.getMessage());
	     }
		        return true;
	}

    public void execute() {
        TestLog.debug("Inside execute for mode: " + currentTrickMode);
        if (testCaseConcluded) {
            TestLog.debug("Test case already concluded. Skipping execute.");
            return;
        }

        if (liveStarted) {
            try {
                TestLog.debug("Pausing the current stream to initiate RB Playback.");
                streamManager.getStream().setSpeed(0); // Pause to trigger RB Playback
                stall(EventListHelper.WAIT_FOR_CHANGE); // Stall to allow pause and RB transition
            } catch (InvalidParameterException e) {
                TestLog.debug("Execute: InvalidParameterException while pausing: " + e.getMessage());
                setResult(FAIL); // Fail if we can't pause
                testCaseConcluded = true;
            } catch (StreamException e) {
                TestLog.debug("Execute: StreamException while pausing: " + e.getMessageId());
                setResult(FAIL);
                testCaseConcluded = true;
            }
        } else {
            TestLog.debug("Live stream not started by the time execute() was called. RB Playback might not trigger as expected.");
            // Depending on strictness, could set FAIL here or wait for timeout.
            // For now, let it proceed and likely timeout if RB_PLAYBACK never starts.
        }
        TestLog.debug("Execute ends.");
    }

    public void streamStateChanged(int streamType, int newState) {
	 if (testCaseConcluded) return;

	TestLog.debug("streamStateChanged: type=" + streamType + ", newState=" + newState + " for mode: " + currentTrickMode);

	 if ( currentTrickMode == 0 ) /*Usecase 1 RB playback with Forward*/
	 {
	        if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED) {
	            TestLog.debug("Live stream started.");
	            liveStarted = true;
	        } else if (streamType == StreamType.RB_PLAYBACK && newState == StreamStateListener.STREAM_STARTED) {
	            TestLog.debug("RB Playback Started for mode: " + currentTrickMode);
	            try {
	                    streamManager.registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
	                    TestLog.debug("STREAM_SPEED_LISTENER registered.");
	                    streamManager.registerListener(StreamListener.STREAM_POSITION_LISTENER, this);

	                    TestLog.debug("Setting stream speed to: " + expectedSpeed + " for " + currentTrickMode);
	                    streamManager.getStream().setSpeed(expectedSpeed);
	                    stall(EventListHelper.WAIT_FOR_CHANGE);

	                    trickModeActionInitiated = true;
	                    TestLog.debug("Trick mode action initiated. Stalling to observe events...");
	            } catch (StreamException e) {
	                TestLog.debug("RB_PLAYBACK Started: StreamException: " + e.getMessageId());
	                setResult(FAIL); testCaseConcluded = true;
	            }
	            catch (InvalidParameterException e) {
	              TestLog.debug("InvalidParameterException : " + e.getMessage());
	              setResult(FAIL); testCaseConcluded = true;
	            }
	       }
	   }

	   if ( currentTrickMode == 2 ) /*Usecase 3  RB playback with Reverse*/
	   {
	       if (streamType == StreamType.RB_PLAYBACK  && newState == StreamStateListener.STREAM_STOPPED) {
	                 try {
	                        serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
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

	        if (streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED) {
	                  TestLog.debug("Live stream started.");
	                  try {
	                        TestLog.debug("Pausing the current stream to initiate RB Playback.");
	                        streamManager.getStream().setSpeed(0); // Pause to trigger RB Playback
	                        stall(EventListHelper.WAIT_FOR_CHANGE);
                         } catch (InvalidParameterException e) {
                               TestLog.debug("Execute: InvalidParameterException while pausing: " + e.getMessage());
                               setResult(FAIL); // Fail if we can't pause
                         } catch (StreamException e) {
                               TestLog.debug("Execute: StreamException while pausing: " + e.getMessageId());
                               setResult(FAIL);
                         }
	          }

                if (streamType == StreamType.RB_PLAYBACK  && newState == StreamStateListener.STREAM_STARTED) {
	             TestLog.debug("RB playback started");
	             try {
	                        TestLog.debug("Setting Reverse speed");
	                        expectedSpeed = streamStateSuite.REVERSE;
	                        streamManager.getStream().setSpeed(expectedSpeed);
                               trickModeActionInitiated = true;
	                        stall(EventListHelper.WAIT_FOR_CHANGE);
	                        TestLog.debug("RB Playback Started for mode: " + currentTrickMode);
	                        TestLog.debug("Wait for notify");
                    } catch (InvalidParameterException e) {
                          TestLog.debug("Execute: InvalidParameterException while pausing: " + e.getMessage());
                          setResult(FAIL); // Fail if we can't pause
                    } catch (StreamException e) {
                          TestLog.debug("Execute: StreamException while pausing: " + e.getMessageId());
                          setResult(FAIL);
                    }
	          }
	   	}
	 }

    public void streamSpeedChanged(int streamType, int newSpeed) {
        if (testCaseConcluded) return;

        TestLog.debug("streamSpeedChanged: type=" + streamType + ", newSpeed=" + newSpeed +
                      " (expected=" + expectedSpeed + ") for mode: " + currentTrickMode);

      if (currentTrickMode == 0) {
        if (streamType == StreamType.RB_PLAYBACK) {
            if (newSpeed == expectedSpeed) {
                TestLog.debug("Correct playback speed reported: " + newSpeed);

                    if (trickModeActionInitiated) {
			TestLog.debug("Usecase 1 - Forward test Pass");
		       trickModeActionInitiated = false;
                         try {
	                        TestLog.debug("Pausing the current stream to initiate RB Playback.");
	                        currentTrickMode++;
	                        streamManager.getStream().setSpeed(0); // Pause to trigger RB Playback
	                        stall(EventListHelper.WAIT_FOR_CHANGE);
                         } catch (InvalidParameterException e) {
                               TestLog.debug("Execute: InvalidParameterException while pausing: " + e.getMessage());
                               setResult(FAIL); // Fail if we can't pause
                         } catch (StreamException e) {
                               TestLog.debug("Execute: StreamException while pausing: " + e.getMessageId());
                               setResult(FAIL);
                         }
                   }

                    }
                }
                // For REWIND_BOF and FAST_FORWARD_EOF, streamPositionChanged will handle the PASS/FAIL.
            else { // newSpeed != tedSpeed
                if (trickModeActionInitiated) {
                    if (currentTrickMode == 0) {
                        // Mimicking original 29e: if forward was initiated and a different speed is reported,.
	                 TestLog.debug("Expected Speed not received: " + newSpeed + ", expected: " + expectedSpeed);
                        testCaseConcluded = true;
	                 setResult(FAIL);
                        stall(0);
                    }
                    // For REWIND_BOF/FF_EOF, an incorrect speed means streamSpeedChangedCorrectly remains false or becomes false.
                    // streamPositionChanged will then fail the test.
                    streamSpeedChangedCorrectly = false;
                }
            }
      }
	if ( currentTrickMode == 1 ) /*Usecase 2  RB playback with Fast Forward*/
	  {
	     if (streamType == StreamType.RB_PLAYBACK  && newSpeed == 0) {
	             try {
	                        TestLog.debug("Setting Fast Forward speed");
	                        expectedSpeed = streamStateSuite.FASTFORWARD;
	                        streamManager.getStream().setSpeed(expectedSpeed);
                               trickModeActionInitiated = true;
	                        stall(EventListHelper.WAIT_FOR_CHANGE);
	                        TestLog.debug("RB Playback Started for mode: " + currentTrickMode);
	                        TestLog.debug("Wait for notify");
                    } catch (InvalidParameterException e) {
                          TestLog.debug("Execute: InvalidParameterException while pausing: " + e.getMessage());
                          setResult(FAIL); // Fail if we can't pause
                    } catch (StreamException e) {
                          TestLog.debug("Execute: StreamException while pausing: " + e.getMessageId());
                          setResult(FAIL);
                    }
	     }
	     if (trickModeActionInitiated ){
	       if ((streamType == StreamType.RB_PLAYBACK) && (newSpeed == expectedSpeed)) {
	             streamSpeedChangedCorrectly = true;
              }
	     }
	 }

	if (currentTrickMode == 2)
	{
	     if (trickModeActionInitiated ){
	       if ((streamType == StreamType.RB_PLAYBACK) && (newSpeed == expectedSpeed)) {
	             streamSpeedChangedCorrectly = true;
              }
	     }
	}

    }
    public void streamPositionChanged(int positionOrigin, int positionOffset) {
        if (testCaseConcluded) return;
        if (currentTrickMode == 0) return; // Not relevant for FORWARD mode

        TestLog.debug("streamPositionChanged: origin=" + positionOrigin + ", offset=" + positionOffset +
                      " for mode: " + currentTrickMode +
                      ", trickModeActionInitiated=" + trickModeActionInitiated +
                      ", streamSpeedChangedCorrectly=" + streamSpeedChangedCorrectly);

        if (streamSpeedChangedCorrectly) {
	        if (currentTrickMode == 1) {
                if (positionOrigin == StreamPositionOrigin.END && positionOffset == 0) {
                    TestLog.debug("EOF condition met for FAST_FORWARD_EOF.");
			TestLog.debug("Usecase 2 - Fast Forward test Pass");
	              trickModeActionInitiated = false;
	              try {
	                       streamManager.getStream().stop();
	                       currentTrickMode++;
	                       streamSpeedChangedCorrectly = false;
	                       TestLog.debug("Stopped the stream");
	                       stall(EventListHelper.WAIT_FOR_CHANGE);

	              } catch (StreamException e) {
	                    TestLog.debug("StreamException : " + e.getMessage());
	              } catch (IllegalArgumentException e) {
	                    TestLog.debug("IllegalArgumentException : " + e.getMessage());
	              }
                   }
              }
              if (currentTrickMode == 2) {
                if (positionOrigin == StreamPositionOrigin.BEGINING && positionOffset == 0) {
                     TestLog.debug("BOF condition met for REWIND_BOF.");
	              TestLog.debug("Usecase 3 - Reverse test Pass");
	              targetPositionMet = true;
                }
            }
          }

                if (targetPositionMet) {
	              TestLog.debug("TestCase  : PASS - Correct speed and target position met.");
	              testCaseConcluded = true;
	              setResult(PASS);
                } else {
                    TestLog.debug("Correct speed, but position (" + positionOrigin + "," + positionOffset + ") is not target BOF.");
                    setResult(FAIL);
                }
        }

    public void unInit() {
        TestLog.debug("Inside unInit for mode: " + currentTrickMode);
        try {
            if (streamManager != null) {
                streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
                streamManager.deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this);
                if (currentTrickMode == 1 || currentTrickMode == 2) {
                    streamManager.deRegisterListener(StreamListener.STREAM_POSITION_LISTENER, this);
                }
            }
        } catch (InvalidParameterException e) {
            TestLog.debug("Uninit: InvalidParameterException during de-registration: " + e.getMessage());
        }

        serviceSelector = null;
        streamManager = null;
        serviceList = null;
        TestLog.debug("unInit completed.");
    }
}
