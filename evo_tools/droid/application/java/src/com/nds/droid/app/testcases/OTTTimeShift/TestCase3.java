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
 *  File Name               :   TestCase3.java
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
 * Set the front end type to HYB, Check whether Associated Type is HYB or not
 **/

public class TestCase3 extends TestCase {

	private int maxFrontEnd;
	private ServiceSelector serviceSelector;
	private Service service;
	private ServiceList serviceList;
	private SignalLockListener sigLockLis;
	private TestCaseParam tcp;
	private boolean signalStatus;
	private int bouquetId;
	private TransportStream tpStream1;
	private TransportStream tpStream2;
	private SystemManager systemManager = SystemManager.getInstance();
	private SIManager siMgr = SIManager.getInstance();
	private VideoGuardManager vgManager = VideoGuardManager.getInstance();
	private TransportStreamManager tpStreamMgr = TransportStreamManager
			.getInstance();
	private ServiceListUpdateListenerImpl serviceListener;
	private boolean serviceListStatus;
	private int count;
	private int index;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside TestCase3: init()");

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
			TestLog.debug("Bouquet ID is --> " + vgManager.getBouquetID());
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

		TestLog.debug("Registering ServiceListUpdate listener:");

		siMgr
				.addServiceListUpdateListener(serviceListener = new ServiceListUpdateListenerImpl());

		stall(60000);
		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase3: execute()");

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

			TestLog.debug("service list size is ==>" + serviceList.size());

			if (!serviceList.isEmpty()) {
				TestLog.debug("Size of Service List is  = "
						+ serviceList.size());
				for (index = 0; index < serviceList.size(); index++) {
					service = (Service) serviceList.elementAt(index);

					TestLog.debug("Available mask is"
							+ service.getAvailableDeliveryTypeMask());

					if (service.getAvailableDeliveryTypeMask() == (Service.DELIVERY_TYPE_SATELLITE | Service.DELIVERY_TYPE_IP)) {

						if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
							TestLog.debug("Service is of SATELLITE Type");
							status = true;
						} else if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
							TestLog.debug("Service is of IP Type");
							status = true;
						} else {
							TestLog
									.debug("Associated type is neither SATELLITE nor IP");
							setResult(FAIL);

						}

					} else {
						TestLog.debug("Mask is not of HYBRID type");
						TestLog.debug("Mask type is --->"
								+ service.getAvailableDeliveryTypeMask());

						if (service.getAvailableDeliveryTypeMask() == Service.DELIVERY_TYPE_SATELLITE) {
							TestLog.debug("Mask type is --->"
									+ service.getAvailableDeliveryTypeMask());

							if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
								TestLog.debug("Service is of SATELLITE Type");
								status = true;
							}
						}
						if (service.getAvailableDeliveryTypeMask() == Service.DELIVERY_TYPE_IP) {
							TestLog.debug("Mask type is --->"
									+ service.getAvailableDeliveryTypeMask());

							if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
								TestLog.debug("Service is of IP Type");
								status = true;

							}
						}

					}
				}

			} else {
				TestLog.debug("Service list is empty");
				setResult(FAIL);
			}

		} else {

			TestLog
					.debug("Either Singal is not locked or service list is not updated");
			setResult(FAIL);
		}

		if (status == true) {
			setResult(PASS);
		} else {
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
		TestLog.debug("Inside TestCase3: unInit()");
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
		tpStream1 = null;
		tpStream2 = null;
		siMgr = null;
		serviceListener = null;
		serviceSelector = null;
		systemManager = null;
		serviceList = null;
		service = null;
	}

}
