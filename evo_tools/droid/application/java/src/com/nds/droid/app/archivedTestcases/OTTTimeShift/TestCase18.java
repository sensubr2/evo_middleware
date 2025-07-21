/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTTimeShift
 *  File Name               :   TestCase18.java
 *  Author                  :   Neeta N
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.OTTTimeShift;

import com.nds.droid.app.helper.ParameterExtractor;

import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.RestartInfo;
import com.nds.epg.si.service.Service;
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
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Set front end type as HYB and check for Time Shift Jump functionality with
 * negative value
 **/

public class TestCase18 extends TestCase {
	private int maxFrontEnd;
	private ServiceSelector serviceSelector;
	private ServiceList serviceList;
	private SignalLockListener sigLockLis;
	private TestCaseParam tcp;
	private boolean signalStatus;
	private int bouquetId;
	private TransportStream tpStream1;
	private TransportStream tpStream2;
	private DVBService dvbService;
	private SystemManager systemManager = SystemManager.getInstance();
	private SIManager siMgr = SIManager.getInstance();
	private VideoGuardManager vgManager = VideoGuardManager.getInstance();
	private TransportStreamManager tpStreamMgr = TransportStreamManager
			.getInstance();
	private StreamManager streamManager = StreamManager.getInstance();
	private ServiceListUpdateListenerImpl serviceListener;
	private boolean serviceListStatus;
	private int count;
	private Listener stateListener;
	private streamSpeedListener streamSpeed;
	private boolean stateStatus;
	private RestartInfo restartObj;
	private boolean supportedStatus;
	private streamPositionListener streamPosition;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Entering TestCase18: init() ");

		tcp = param;

		/* read the BouquetID from xml */
		bouquetId = ParameterExtractor.getIntParamValue(tcp, "BOUQUETID", 16);
		TestLog.debug("BouquetID from xml is --->" + bouquetId);

		/* read Maximum Front End from xml */
		maxFrontEnd = ParameterExtractor.getIntParamValue(tcp,
				"MAXIMUM_FRONT_END");
		TestLog.debug("Maximum number of front end allowed is --->"
				+ maxFrontEnd);
		int[] frontEndType = new int[maxFrontEnd];

		try {

			frontEndType[count] = FrontEndType.IP;
			frontEndType[++count] = FrontEndType.SATELLITE;
			systemManager.selectFrontEndTypes(frontEndType);

			TestLog.debug("Selected Front End Type is : "
					+ systemManager.getSelectedFrontEndTypes());
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException:" + e.getMessage());
			setResult(FAIL);
		}
		try {
			vgManager.setBouquetID(bouquetId);
		} catch (VideoGuardException e) {
			TestLog.debug("VideoGuardException" + e.getMessage());
			setResult(FAIL);
		}

		try {
			tpStream1 = tpStreamMgr
					.getDefaultTransportStream(FrontEndType.SATELLITE);
			tpStream2 = tpStreamMgr.getDefaultTransportStream(FrontEndType.IP);
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException:" + e.getMessage());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		}

		try {
			TestLog.debug("Registering a Signal Lock listener:");
			tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1,
					sigLockLis = new SignalLockListener());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		}

		try {
			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1,
					tpStream1);
			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1,
					tpStream2);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException: " + e.getMessage());
			setResult(FAIL);
		}

		stall(60000);
		return true;

	}

	public void execute() {

		TestLog.debug("Inside TestCase18:execute()");
		if (stateStatus) {

			try {

				TestLog.debug("Registering StreamSpeedListener:");
				streamManager.registerListener(
						StreamListener.STREAM_SPEED_LISTENER,
						streamSpeed = new streamSpeedListener());

				if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
					TestLog.debug("Setting speed as 0");
					streamManager.getStream().setSpeed(0);
					TestLog.debug("Stall for 3 minutes");
					stall(3 * 60 * 1000);
				}
				if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {

					try {

						TestLog
								.debug("Stream is Started and Stream Type is Live");
						TestLog.debug("Registering StreamPositionListener:");
						streamManager.registerListener(
								StreamListener.STREAM_POSITION_LISTENER,
								streamPosition = new streamPositionListener());
						TestLog.debug("Setting a position");
						streamManager.getStream().setPosition(
								StreamPositionOrigin.BEGINING, -1000);
						TestLog.debug("Stall for 3 more minutes");
						stall(3 * 60 * 1000);
					} catch (InvalidParameterException e) {
						TestLog.debug(" InvalidParameterException "
								+ e.getMessage());
						setResult(FAIL);
					} catch (StreamException e) {
						TestLog.debug("StreamException " + e.getMessageId());
						setResult(FAIL);
					}

				}
			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException " + e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
				setResult(FAIL);
			}

		} else {

			TestLog.debug("Stream State Status is :" + stateStatus);
			setResult(FAIL);
		}

	}

	private class streamPositionListener implements StreamPositionListener {

		public void streamPositionChanged(int positionOrigin, int positionOffset) {
			TestLog.debug("Inside StreamPosition Callback");
			TestLog.debug("position origin : " + positionOrigin
					+ " and position offset : " + positionOffset);

			try {
				TestLog.debug("StreamType is -->"
						+ streamManager.getStream().getType());
				if ((streamManager.getStream().getType() == StreamType.LIVE)
						&& (positionOrigin == StreamPositionOrigin.CURRENT)
						&& (positionOffset == -1000)) {
					TestLog.debug("Stream Type is LIVE");
					setResult(PASS);
					stall(0);
				} else {
					TestLog.debug("Stream Type is not LIVE");
					setResult(FAIL);
				}
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException :" + e.getMessage());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException: " + e.getMessage());
				setResult(FAIL);

			}
		}
	}

	private class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Inside StreamState Callback");
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {

				TestLog.debug("Stream is started and stream type is LIVE");
				stateStatus = true;

			} else {

				TestLog.debug("Stream is not started or stream is not live");
				TestLog.debug("Stream type is-->" + streamType
						+ "New state is -->" + newState);
			}

		}

	}

	private class streamSpeedListener implements StreamSpeedListener {

		public void streamSpeedChanged(int streamType, int newSpeed) {
			TestLog.debug("Inside StreamSpeed CallBack");

			try {
				if (streamType == StreamType.RB_PLAYBACK) {
					TestLog.debug("Currently Tuned service is for SATELLITE: ");
					if (newSpeed == 0) {
						TestLog.debug("Paused for SAT service");

						TestLog.debug("Setting speed to -1000");
						streamManager.getStream().setSpeed(-1000);
						TestLog.debug("Stall for 2 more minutes");
						stall(2 * 60 * 1000);

					}

					if (newSpeed == -1000
							&& streamType == StreamType.RB_PLAYBACK) {
						TestLog.debug("Rewinding service belongs to SATELLITE");
						setResult(PASS);
						stall(0);
					} else {
						TestLog
								.debug("New speed is not -1000 or stream type is not RB_PLAYBACK");
						setResult(FAIL);
					}

				}

			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException " + e.getMessage());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
				setResult(FAIL);
			}

		}
	}

	private class SignalLockListener implements SignalLockStatusListener {
		public void signalLockStatus(int tunerID, int lockStatus) {

			TestLog.debug("Got Signal Lock Status call back for the Tuner ID: "
					+ tunerID);
			if (lockStatus == TunerStatus.NOT_LOCKED) {
				TestLog.debug("Signal is Not locked");
				signalStatus = false;
			} else if (lockStatus == TunerStatus.LOCKED) {
				TestLog.debug("Signal is Locked");
				signalStatus = true;

				TestLog.debug("Registering ServiceListUpdate listener:");

				siMgr
						.addServiceListUpdateListener(serviceListener = new ServiceListUpdateListenerImpl());

				stall(90000);

			} else {
				TestLog.debug("No Signal !!!");
			}
		}
	}

	private class ServiceListUpdateListenerImpl implements
			ServiceListUpdateListener {

		public void notifyServiceListUpdate(ServiceListUpdateEvent event) {

			TestLog
					.debug("***Inside ServiceListUpdateEventRecieved callback***");
			TestLog.debug("ServiceListUpdateEvent's Source : "
					+ event.getSource());
			TestLog.debug("ServiceListUpdateEvent's Status : "
					+ event.getStatus());
			if ((event.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK)
					&& (event.getStatus() == ServiceListUpdateEvent.STATUS_SUCCESS)) {
				TestLog.debug("Service list update is success");
				serviceListStatus = true;

				if (signalStatus && serviceListStatus) {

					try {
						serviceSelector = new ServiceSelector();
						serviceList = serviceSelector
								.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
					} catch (InvalidParameterException e) {
						TestLog.debug("InvalidParameterException"
								+ e.getMessage());
						setResult(FAIL);
					} catch (InvalidServiceFilterException e) {
						TestLog.debug("InvalidServiceFilterException"
								+ e.getMessage());
						setResult(FAIL);
					}

					TestLog.debug("ServiceList size is --->"
							+ serviceList.size());

					if (!serviceList.isEmpty()) {

						dvbService = (DVBService) serviceList
								.getCurrentElement();

						if (dvbService.getAvailableDeliveryTypeMask() == (Service.DELIVERY_TYPE_SATELLITE | Service.DELIVERY_TYPE_IP)) {

							if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
								TestLog.debug("Associated Type is SATELLITE ");
								tuneToSatService();
							} else if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
								TestLog.debug("Associated Type is IP ");
								tuneToIpService();
							} else {

								TestLog
										.debug("Associated type is neither SATELLITE nor IP");
								setResult(FAIL);
							}

						} else {
							TestLog
									.debug(" Service mask is not of Hybrid Type");
							TestLog.debug("Associated type is of --->"
									+ dvbService.getAssociatedDeliveryType());
							if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
								TestLog.debug("Associated Type is SATELLITE ");
								tuneToSatService();
							}

							if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
								TestLog.debug("Associated Type is IP ");
								tuneToIpService();
							}

						}

					}

					TestLog.debug("Tuned to Channel by it's channel number :");
					stall(4 * 60 * 1000);
					TestLog.debug("Stall for 4 minutes");

				}

				else {
					TestLog
							.debug("Either Singal is not locked or service list is not updated");
					setResult(FAIL);

				}

			} else {
				TestLog.debug("Service list update is failure");
				serviceListStatus = false;
			}

		}

		public void tuneToSatService() {

			try {
				TestLog.debug("Registering the StreamState listener:");
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER,
						stateListener = new Listener());
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessage());
				setResult(FAIL);
			}

			TestLog.debug("Channel number is : "
					+ dvbService.getServiceChannelNumber());
			TestLog.debug("Tuning to channel by channel number :");
			try {

				serviceSelector.tuneToChannel(dvbService
						.getServiceChannelNumber());

			} catch (ServiceNotFoundException e) {
				TestLog.debug("ServiceNotFoundException" + e.getMessage());
				setResult(FAIL);
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException" + e.getMessage());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException" + e.getMessage());
				setResult(FAIL);
			}
			TestLog.debug("Stall for 4 minutes");
			stall(4 * 60 * 1000);

		}

		public void tuneToIpService() {

			restartObj = dvbService.getRestartInfo();
			TestLog.debug("Obj of Restart inoformation has -->" + restartObj);

			if (restartObj == null) {
				TestLog.debug("Restart object is NULL");
				setResult(FAIL);
			}

			supportedStatus = restartObj.isSupported();
			TestLog.debug("supported status is ==>" + supportedStatus);

			if (supportedStatus) {
				TestLog.debug("Depth is --->" + restartObj.getDepth());

				if ((restartObj.getDepth()) > 0) {

					try {
						TestLog.debug("Registering the StreamState listener:");
						streamManager.registerListener(
								StreamListener.STREAM_STATE_LISTENER,
								stateListener = new Listener());

					} catch (InvalidParameterException e) {
						TestLog.debug("InvalidParameterException"
								+ e.getMessage());
						setResult(FAIL);
					}

					TestLog.debug("Channel number is : "
							+ dvbService.getServiceChannelNumber());
					TestLog.debug("Tuning to channel by channel number :");
					try {
						serviceSelector.tuneToChannel(dvbService
								.getServiceChannelNumber());

					} catch (ServiceNotFoundException e) {
						TestLog.debug("ServiceNotFoundException"
								+ e.getMessage());
						setResult(FAIL);
					} catch (InvalidLocatorException e) {
						TestLog.debug("InvalidLocatorException"
								+ e.getMessage());
						setResult(FAIL);
					} catch (StreamException e) {
						TestLog.debug("StreamException" + e.getMessage());
						setResult(FAIL);
					}

					stall(4 * 60 * 1000);
					TestLog.debug("Stall for 4 minutes");

				} else {
					TestLog.debug("Restart debugrmation is null");
					setResult(FAIL);
				}
			}
		}

	}

	public void unInit() {
		TestLog.debug("Inside TestCase18: unInit()");
		try {
			tpStreamMgr.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, sigLockLis);
			siMgr.removeServiceListUpdateListener(serviceListener);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, stateListener);
			streamManager.deRegisterListener(
					StreamSpeedListener.STREAM_SPEED_LISTENER, streamSpeed);
			streamManager.deRegisterListener(
					StreamSpeedListener.STREAM_POSITION_LISTENER,
					streamPosition);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException-->" + e.getMessage());
		}
		tpStreamMgr = null;
		systemManager = null;
		sigLockLis = null;
		serviceSelector = null;
		serviceList = null;
		vgManager = null;
		tpStream1 = null;
		tpStream2 = null;
		siMgr = null;
		serviceListener = null;
		serviceSelector = null;
		systemManager = null;
		serviceList = null;
		streamPosition = null;
		stateListener = null;
		streamSpeed = null;
		streamPosition = null;

	}

}
