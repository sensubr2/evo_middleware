/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.streamState
 *  File Name               :   StreamState_044_RB_Split.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */



package com.nds.droid.app.testcases.streamState;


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
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * </strong> <Strong><h1>Test Suite for Stream State to record 3 events</h1></Strong><br>
 * Note:- Event duration should be 10 min and start guard time and end guard time should be 0
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create pvrControl instance</li>
 * <li>create streamManager instance</li>
 * <li>set RB depth 15min and start guard time and end guard time to 0</li>
 * <li>Register STREAM_STATE_LISTENER,STREAM_SPEED_LISTENER,STREAM_POSITION_LISTENER listener </li>
 * <li> Tune to a channel set the stream speed zero</li>
 * <li> wait for 30 min </li>
 * <li> Then Fast Forward to End Of The File</li>
 * <li> Fast Rewind to reach Start of the file</li>
 * <li> Change the channel</li>
  *</ol>
 *</p>
 */



public class StreamState_044_RB_Split extends TestCase implements
 StreamSpeedListener, StreamStateListener,
StreamPositionListener{

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean streamSpeedChanged;
	private PVRControl pvrControl;
	private boolean checkVal;
	private boolean waitVal;
	private boolean checkPosVal;
	private boolean catchLive;
	private String className = "StreamState_044_RB_Split";
	private boolean resultStatus;
	private static final int rbDeppth = 15*60*1000;
	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();
		

		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			pvrControl.setRBRecordDeferStartTime(0);
			
			pvrControl.setRecordGuardTime(0, 1);
			//set RB Depth 15min
			pvrControl.setRBDuration(rbDeppth, true);
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.info(className+ "serviceList size is : " + serviceList.size());

			if (serviceList.size() > 0) {

				serviceSelector.tuneToChannelByIndex(1);
				streamManager.registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
				streamManager.registerListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
				TestLog.info(className+ "Tuned to channel at index one");
				//waiting for stream State call back
				stall(streamStateSuite.STALL_30_SEC);
			}
		} catch (IllegalArgumentException e) {
			TestLog.info(className+ "IllegalArgumentException " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info(className+ "ServiceNotFoundException " + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info(className+ "InvalidLocatorException " + e.getMessage());
		} catch (StreamException e) {
			TestLog.info(className+ "StreamException " + e.getMessageId());
		} catch (FeatureNotSupportedException e) {
			TestLog.info(className+ "FeatureNotSupportedException " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info(className+ "InvalidParameterException " + e.getMessage());
		} catch (InvalidServiceFilterException e) {
			TestLog.info(className+ "InvalidServiceFilterException " + e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog.info(className+ "PersistentStoreException " + e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.info(className+ "Inside execute");

		
			try {
				showMessage("Fast Forwarding....");
				streamManager.getStream().setSpeed(streamStateSuite.FASTFORWARD);
				TestLog.info(className+ "4000 fast the current stream");
				//Fast forwarding for 2o min to reach end of the file
				stall(streamStateSuite.STALL_20_MIN);
			} catch (InvalidParameterException e) {
				TestLog.info(className+ "InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.info(className+ "StreamException : " + e.getMessageId());
			}
		 
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(className+ "[streamstateChanged]  streamType : " + streamType + " newState : " + newState +"catchLive::"+catchLive);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED) && !waitVal) {
			

			try {
				TestLog.info(className+ "Setting Speed to Zero");
				streamManager.getStream().setSpeed(0);
				//Waiting for stream speed change notification
				stall(streamStateSuite.STALL_30_SEC);
			} catch (InvalidParameterException e) {
				TestLog.info(className+ "InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.info(className+ "StreamException : " + e.getMessageId());
			}
			
		}
		TestLog.info(className+ "[streamstateChanged]  streamType : " + streamType + " newState : " + newState);
		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED) && catchLive) {
			try {
				streamManager.deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info(className+ "InvalidParameterException "+e.getMessageId());
				
			}
			TestLog.info(className+ "Catching LIVE");
			try {
				serviceSelector.tuneToChannelByIndex(2);
				TestLog.info("PASSED");
				resultStatus = true;
				//Waiting for stream state change notification
				stall(streamStateSuite.STALL_30_SEC);
			} catch (InvalidLocatorException e) {
				e.printStackTrace();
			} catch (StreamException e) {
				e.printStackTrace();
			} catch (ServiceNotFoundException e) {
				e.printStackTrace();
			}
		}
		

	}

	public void unInit() {
		TestLog.info(className+ "Inside uninit");

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		serviceSelector = null;
		streamManager = null;
		serviceList = null;
		pvrControl = null;

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.info(className+ " streamSpeedChanged : streamType : " + streamType
				+ "and newSpeed : " + newSpeed);
		if (newSpeed == 0 && streamType == StreamType.RB_PLAYBACK) {
			TestLog.info(className+ "PAUSED ");
			showMessage("Waiting For 30 min for RB split to happen");
			waitVal = true;
			//Waiting For 30 min for RB split to happen
			stall(streamStateSuite.STALL_30_MIN);
		}
		if (newSpeed == 4000 && streamType == StreamType.RB_PLAYBACK) {
			TestLog.info(className+ "PLAYBACK FORWARD ");
			streamSpeedChanged = true;
		}
		if (newSpeed == 1000 && checkPosVal) {
			checkPosVal = false;
			try {
				showMessage("Fast Rewinding....");
				checkVal = true;
				streamManager.getStream().setSpeed(streamStateSuite.REVERSE);
				TestLog.info(className+ "-2000 Back the current stream");
				//Rewinding for 2o min to reach start of the file
				stall(streamStateSuite.STALL_20_MIN);
			} catch (InvalidParameterException e) {
				TestLog.info(className+ "InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.info(className+ "StreamException : " + e.getMessageId());
			}
			
			
		}

	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.info(className
				+ "Inside streamPositionChanged : positionOrigin : "
				+ positionOrigin + "and positionOffset : " + positionOffset);

		if (streamSpeedChanged) {

			if ((positionOrigin == StreamPositionOrigin.END)) {

				if (!checkVal) {
					TestLog.info(className + "position Origin is FILE END ");
					try {
						checkPosVal = true;
						streamManager.getStream().setSpeed(streamStateSuite.PLAY);
						stall(streamStateSuite.STALL_30_SEC);

					} catch (StreamException e) {
						TestLog.info(className+ "StreamException "+e.getMessageId());
					} catch (InvalidParameterException e) {
						TestLog.info(className+ "StreamException "+e.getMessageId());
					}
				}

			}
			if (checkVal) {
				if ((positionOrigin == StreamPositionOrigin.BEGINING)) {

					TestLog.info(className + "position Origin is FILE START ");
					try {
						catchLive = true;

						streamManager.deRegisterListener(
								StreamListener.STREAM_POSITION_LISTENER, this);
						streamManager.deRegisterListener(
								StreamListener.STREAM_SPEED_LISTENER, this);
						streamManager.getStream().catchLive();
						//waiting for stream state call back
						stall(streamStateSuite.STALL_30_SEC);

					} catch (StreamException e) {
						TestLog.info(className+ "StreamException "+e.getMessageId());
					} catch (InvalidParameterException e) {
						TestLog.info(className+ "StreamException "+e.getMessageId());
					}

				}

			}

		}

	}


	
	
}
