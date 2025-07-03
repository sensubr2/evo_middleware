/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   LNB SetUp
 *  File Name               :   TestCase12.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LnbSetup;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;

/*  Testcase to set to an valid orbitalposition and WestEast flag  and select transportstream to check the signallock in Network configuration  */

public class TestCase12 extends TestCase {

	NetworkInformationList networkInformationList = null;

	TransportStreamManager transportStreamManager = null;

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	SatelliteDeliveryDescriptor satelliteDeliveryDescriptor = null;

	TransportStreamList transportStreamList = null;

	TransportStream transportStream = null;

	TestCaseParam tcp = null;

	NetworkConfig networkConfig = null;

	Listener signalLockStatusListener = null;

	int orbitalPosition = -1;

	int orbitalPositionXml = -1;

	int westEastFlag = -1;

	int weastEastFlagXml = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		transportStreamManager = TransportStreamManager.getInstance();
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");

		try {

			networkInformationList = transportStreamManager
					.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);

			if (!networkInformationList.isEmpty()) {
				satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList
						.get(0);

				networkConfig = satelliteNetworkInformation.getNetworkConfig();
				transportStream = networkConfig.getTransportStream();
				satelliteDeliveryDescriptor = (SatelliteDeliveryDescriptor) transportStream
						.getDeliveryDescriptorEx();
				orbitalPosition = satelliteDeliveryDescriptor
						.getOrbitalPosition();
				westEastFlag = satelliteDeliveryDescriptor.getWestEastFlag();

				TestLog.debug("current orbitalPosition and westEast flag are:");
				TestLog.debug("orbitalPosition:" + orbitalPosition);
				TestLog.debug("westEast flag:" + westEastFlag);

				orbitalPositionXml = ParameterExtractor.getIntParamValue(tcp,
						"orbitalPositionXml");
				weastEastFlagXml = ParameterExtractor.getIntParamValue(tcp,
						"weastEastFlagXml");
				TestLog
						.debug("orbitalPosition and westEast flag  to be set are:"
								+ orbitalPositionXml
								+ " and "
								+ weastEastFlagXml);

				satelliteDeliveryDescriptor
						.setOrbitalPosition(orbitalPositionXml);
				satelliteDeliveryDescriptor.setWestEastFlag(weastEastFlagXml);
				transportStream
						.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
				networkConfig.setTransportStream(transportStream);
				satelliteNetworkInformation.setNetworkConfig(networkConfig);
				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");

				TestLog.debug("RegisterSignalListener");
				transportStreamManager.registerSignalListener(
						TransportStreamManager.TUNER_1,
						signalLockStatusListener = new Listener());

				transportStreamList = transportStreamManager
						.getTransportStreamList();
				transportStream = (TransportStream) transportStreamList
						.getCurrentElement();
				transportStreamManager.selectTransportStream(
						TransportStreamManager.TUNER_1, transportStream);
				stall(40000);

			} else {
				TestLog.debug("networkInformationList is empty");
				setResult(FAIL);
			}

		} catch (PersistentStoreException e) {

			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (Exception e) {

			TestLog.debug("GeneralException");
			e.printStackTrace();
			setResult(FAIL);
		}

	}

	public class Listener implements SignalLockStatusListener {

		public void signalLockStatus(int tunerID, int lockStatus) {

			if (lockStatus == TunerStatus.LOCKED) {
				TestLog.debug("TestCase Passed");
				setResult(PASS);
				stall(0);
			} else {
				TestLog.debug("TestCase failed");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Inside uninit");

		try {
			transportStreamManager.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, signalLockStatusListener);
		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
		}

		networkInformationList = null;

		transportStreamManager = null;

		signalLockStatusListener = null;

		transportStream = null;

		transportStreamList = null;

		satelliteNetworkInformation = null;

		networkConfig = null;

	}

}
