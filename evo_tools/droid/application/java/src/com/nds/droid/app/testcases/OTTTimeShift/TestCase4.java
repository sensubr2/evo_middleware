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
 *  File Name               :   TestCase4.java
 *  Author                  :   Neeta N
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTTimeShift;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.RestartInfo;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Set the front end type to SAT, Check for restartInfo(),isSupported() and the
 * getDepth().
 **/

public class TestCase4 extends TestCase {
	private int maxFrontEnd;
	private ServiceSelector serviceSelector;
	private Service service;
	private ServiceList serviceList;
	private SignalLockListener sigLockLis;
	private TestCaseParam tcp;
	private boolean signalStatus;
	private int bouquetId;
	private TransportStream tpStream;
	private SystemManager systemManager = SystemManager.getInstance();
	private SIManager siMgr = SIManager.getInstance();
	private VideoGuardManager vgManager = VideoGuardManager.getInstance();
	private TransportStreamManager tpStreamMgr = TransportStreamManager
			.getInstance();
	private ServiceListUpdateListenerImpl serviceListener;
	private boolean serviceListStatus;
	private RestartInfo restartObj;
	private boolean supportedStatus;
	private int index;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase4: init() ");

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

			frontEndType[0] = FrontEndType.SATELLITE;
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
			tpStream = tpStreamMgr
					.getDefaultTransportStream(FrontEndType.SATELLITE);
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
					tpStream);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:" + e.getMessage());
			setResult(FAIL);
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException: " + e.getMessage());
			setResult(FAIL);
		}

		TestLog.debug("Registering ServiceListUpdate listener:");
		siMgr
				.addServiceListUpdateListener(serviceListener = new ServiceListUpdateListenerImpl());

		stall(30000);
		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase4: execute()");

		if (signalStatus && serviceListStatus) {

			try {
				serviceSelector = new ServiceSelector();
				serviceList = serviceSelector
						.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessage());
				setResult(FAIL);
			} catch (InvalidServiceFilterException e) {
				TestLog.debug("InvalidServiceFilterException" + e.getMessage());
				setResult(FAIL);
			}

			TestLog.debug("ServiceList size is --->" + serviceList.size());

			if (!serviceList.isEmpty()) {

				for (index = 0; index < serviceList.size(); index++) {
					service = (Service) serviceList.elementAt(index);
					TestLog.debug("associated type is of--->"
							+ service.getAssociatedDeliveryType());

					if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
						restartObj = service.getRestartInfo();
						TestLog.debug("Obj of Restart information has -->"
								+ restartObj);
						if (restartObj == null) {
							TestLog.debug("Restart information is NULL");
							setResult(FAIL);
							break;
						} else {

							supportedStatus = restartObj.isSupported();
							TestLog.debug("supported status is ==>"
									+ supportedStatus);

							if (supportedStatus && restartObj.getDepth() > 0) {
								setResult(FAIL);
								break;
							} else {
								if (restartObj.getDepth() == 0) {
									TestLog.debug("Depth is --->"
											+ restartObj.getDepth());
									setResult(PASS);
								} else {
									TestLog.debug("Depth is morethan zero");
									setResult(FAIL);
								}

							}

						}
					} else {
						TestLog
								.debug("Associated type is not of SATELLITE type");
						setResult(FAIL);
						break;
					}

				}
			} else {

				TestLog.debug("service list is empty");
				setResult(FAIL);
			}
		} else {

			TestLog
					.debug("Either Singal is not locked or service list is not updated");
			setResult(FAIL);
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

			} else {
				TestLog.debug("Service list update is failure");
				serviceListStatus = false;
			}

		}
	}

	public void unInit() {
		TestLog.debug("Inside TestCase4: unInit()");
		try {
			tpStreamMgr.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, sigLockLis);
			siMgr.removeServiceListUpdateListener(serviceListener);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException-->" + e.getMessage());
		}
		tpStreamMgr = null;
		systemManager = null;
		sigLockLis = null;
		serviceSelector = null;
		serviceList = null;
		vgManager = null;
		tpStream = null;
		siMgr = null;
		serviceListener = null;
		serviceSelector = null;
		systemManager = null;
		serviceList = null;
		service = null;

	}

}
