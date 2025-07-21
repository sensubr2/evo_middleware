/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name           			: NDS  Core Engine DROID
 *  Task/Module Name   				: XTVLivePause
 *  File Name               		: XTVLivePauseTestcase5 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVLivePause;

import java.util.NoSuchElementException;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.media.Stream;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.*;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*. Basic trick mode (all speeds) {SD and HD } 
 * 
 * STEPS
 * Tune to a channel and pause
 * Wait for few mins
 * Play on normal speed and change speeds to 4X, 8X, 16X, 30X and catch up to live at end
 * */

public class XTVLivePauseTestcase5 extends TestCase implements
		StreamStateListener, StreamSpeedListener, StreamPositionListener {
	RecordHelper recordHelper = null;
	int indexOfService;
	ServiceList serList = null;
	Stream stream = null;
	TestCaseParam tcp = null;
	StreamManager streamManager = null;
	private PVRControl pvrControl;
	boolean isOperationSucess = true;
	boolean testcasepass = false;
	boolean livestarted = false;
	int count = 0;
	int countOne = 1;
	private Service service = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[XTVLivePauseTestcase5][Init] called");
		this.tcp = param;
		streamManager = StreamManager.getInstance();

		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			// set RB depth == 0

			pvrControl.setRBDuration(0, true);

			SystemManager.getInstance().setXTVControl(pvrControl);

			ServiceSelector serSel = new ServiceSelector();
			serList = serSel.getServiceList();
			
			try {
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
				streamManager.registerListener(StreamListener.STREAM_POSITION_LISTENER,
						this);

			} catch (InvalidParameterException e1) {
				TestLog.info("[XTVLivePauseTestcase5][init()]"
						+ "caught InvalidParameterException " + e1.getMessage() + e1.getMessageId());
				e1.printStackTrace();
			}

			TestLog.info("serviceList size is : " + serList.size());

			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel, Goes
													// to StreamStateChanged for
													// LIVE
					.getIntParamValue(tcp, "Service1"));
			int channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);
			stall(80000);

		}

		catch (NoSuchElementException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught NoSuchElementException "
					+ e.getMessage());
			isOperationSucess = false;
		}

		catch (ServiceNotFoundException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught ServiceNotFoundException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught StreamException "
					+ e.getMessageId() + e.getMessage());
			isOperationSucess = false;
		} catch (FeatureNotSupportedException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught FeatureNotSupportedException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught InvalidParameterException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (PersistentStoreException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught  PersistentStoreException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught  IllegalArgumentException "
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught  InvalidLocatorException  "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.info("[XTVLivePauseTestcase5][Init] caught   exception"
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		}

		if (isOperationSucess)
			return true;
		else
			return false;

	}

	public void execute() {
		TestLog.info("[XTVLivePauseTestcase5][Execute] called");

		if (livestarted) {
			TestLog.info("live started");
			try {
				try {
					streamManager.registerListener(StreamListener.STREAM_SPEED_LISTENER,
							this);
					TestLog.info("Registered STREAM_SPEED_LISTENER");
				} catch (InvalidParameterException e1) {
					TestLog.info("[XTVLivePauseTestcase5][execute()]"
							+ "caught InvalidParameterException " + e1.getMessage() + e1.getMessageId());
					e1.printStackTrace();
				}

				stall(40000);
				streamManager.getStream().setSpeed(0); // Pause
				TestLog.info("speed------>" + streamManager.getStream().getSpeed());
				stall(80000);

				TestLog.info("The live viewing Stream Has been paused");
				TestLog.info("Live pause Waiting");

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase5][Execute()]exception caught InvalidParameterException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase5][Execute()] exception caught"
						+ "StreamException " + e.getMessageId());

				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase5][Execute()] exception" + e.getMessage());
				e.printStackTrace();

			}
		}

	}

	public void unInit() {
		TestLog.info("[XTVLivePauseTestcase5][unInit()]");
		if (testcasepass) {
			setResult(PASS);
			TestLog.info("the result has set to PASS");
		} else {
			setResult(FAIL);
			TestLog.info("the result has set to FAIL");
		}

		if (getResult() == 0) {
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
				TestLog.info("DeRegistered STREAM_STATE_LISTENER");
				StreamManager.getInstance().deRegisterListener(
						STREAM_SPEED_LISTENER, this);
				TestLog.info("DeRegistered STREAM_SPEED_LISTENER");
			} catch (InvalidParameterException e) {

				TestLog.info("[XTVLivePauseTestcase5][unInit()]exception caught InvalidParameterException"
						+ e.getMessageId() + e.getMessage());
				e.printStackTrace();
			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {

			count = count + 1; // Initially count is set to 0, here count=1
			TestLog.info("count----->" + count);
			if (count == 1) {
				livestarted = true;
				TestLog.info("liveStarted ----- >" + livestarted);
			}

			else {
				TestLog.info("[XTVLivePauseTestcase5][streamStateChanged]"
						+ "The stream has been changed to live");

				testcasepass = true;

			}
		}

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.RB_PLAYBACK)) {

			try {
				TimerManager.getInstace().setWaitTime(2 * 60 * 1000);
				TestLog.info("In RB depth");
				streamManager.getStream().setSpeed(1000); // Start on normal speed
				TestLog.info("speed------>" + streamManager.getStream().getSpeed());
				TestLog.info("-------RB playback started in normal speed");
				stall(80000);

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase5][streamStateChanged]"
						+ "InvalidParameterException caught" + e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase5][streamStateChanged]"
						+ "Stream exception caught" + e.getMessageId());
				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase5][streamStateChanged]"
						+ "exception caught" + e.getMessage());
				e.printStackTrace();
			}

		}

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.info("callBack For StreamSpeed");
		TestLog.info("streamType" + streamType + "    newSpeed" + newSpeed);
		if (newSpeed == 1000) {
			if (countOne == 1) {

				TestLog.info("Stream speed >1000");
				TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]");
				TestLog.info("Playing in RB in 4X speed");
				try {
					streamManager.getStream().setSpeed(4000); // Speed 4X
					TestLog.info("speed------>" + streamManager.getStream().getSpeed());
					stall(15000);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "InvalidParameterException caught"
							+ e.getMessageId());
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "Stream exception caught" + e.getMessageId());
					e.printStackTrace();
				}
				countOne = countOne + 1;
			}

		}
		if (newSpeed > 1000) {
			TestLog.info("IS in FF mode");
			TestLog.info("Speed------> " + newSpeed);
			if (countOne == 2) {
				TestLog.info("Stream speed >1000");
				TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]");
				TestLog.info("Playing in RB in 8X speed");
				try {
					streamManager.getStream().setSpeed(8000); // Speed 8X
					TestLog.info("speed------>" + streamManager.getStream().getSpeed());
					stall(15000);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "InvalidParameterException caught"
							+ e.getMessageId());
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "Stream exception caught" + e.getMessageId());
					e.printStackTrace();
				}
				countOne = countOne + 1;
			}
			if (countOne == 3) {
				TestLog.info("Stream speed >1000");
				TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]");
				TestLog.info("Playing in RB in 16X speed");
				try {
					streamManager.getStream().setSpeed(16000); // Speed 16X
					TestLog.info("speed------>" + streamManager.getStream().getSpeed());
					stall(15000);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "InvalidParameterException caught"
							+ e.getMessageId());
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "Stream exception caught" + e.getMessageId());
					e.printStackTrace();
				}
				countOne = countOne + 1;
			}

			if (countOne == 4) {
				TestLog.info("Stream speed >1000");
				TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]");
				TestLog.info("Playing in RB in 30X speed");
				try {
					streamManager.getStream().setSpeed(30000); // Speed 30X
					TestLog.info("speed------>" + streamManager.getStream().getSpeed());
					stall(15000);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "InvalidParameterException caught"
							+ e.getMessageId());
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
							+ "Stream exception caught" + e.getMessageId());
					e.printStackTrace();
				}
				countOne = countOne + 1;
			}

			try {
				TestLog.info("speed------>" + streamManager.getStream().getSpeed());
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase5][StreamSpeedChanged]"
						+ "Stream exception caught" + e.getMessageId());
				e.printStackTrace();
			}
		}

	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.info("Inside StreamPositionChanged");
		if ((positionOrigin == StreamPositionOrigin.END)) {
			TestLog.info("Stream positon END: Testcase passed");
			try {
				streamManager.getStream().catchLive();
				TestLog.info("catch upto live called");
			} catch (StreamException e) {

				TestLog.info("[XTVLivePauseTestcase5][streamPositionChanged]"
						+ "Stream exception caught" + e.getMessageId());
				e.printStackTrace();
			}

			stall(1000);
		}

	}

}
