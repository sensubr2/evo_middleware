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
 *  File Name               :   TestCase13.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LnbSetup;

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

/*  Testcase to set to an valid orbitalposition and WestEast flag  of other satelliteNetworkInformation and select transportstream to check the signallock in Network configuration  */

public class TestCase13 extends TestCase {

	NetworkInformationList networkInformationList = null;

	TransportStreamManager transportStreamManager = null;

	SatelliteNetworkInformation satelliteNetworkInformation0 = null;

	SatelliteNetworkInformation satelliteNetworkInformation1 = null;

	SatelliteDeliveryDescriptor satelliteDeliveryDescriptor0 = null;

	SatelliteDeliveryDescriptor satelliteDeliveryDescriptor1 = null;

	TransportStreamList transportStreamList0 = null;

	TransportStreamList transportStreamList1 = null;

	TransportStream transportStream0 = null;

	TransportStream transportStream1 = null;

	TestCaseParam tcp = null;

	NetworkConfig networkConfig0 = null;

	NetworkConfig networkConfig1 = null;

	Listener signalLockStatusListener = null;

	int orbitalPositionAt0 = -1;

	int orbitalPositionAt1 = -1;

	int westEastFlagAt0 = -1;

	int weastEastFlagAt1 = -1;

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

				TestLog
						.debug("getting the information from  satelliteNetworkInformation at 1st index:");

				satelliteNetworkInformation1 = (SatelliteNetworkInformation) networkInformationList
						.get(1);
				networkConfig1 = satelliteNetworkInformation1
						.getNetworkConfig();
				transportStream1 = networkConfig1.getTransportStream();
				satelliteDeliveryDescriptor1 = (SatelliteDeliveryDescriptor) transportStream1
						.getDeliveryDescriptorEx();
				orbitalPositionAt1 = satelliteDeliveryDescriptor1
						.getOrbitalPosition();
				weastEastFlagAt1 = satelliteDeliveryDescriptor1
						.getWestEastFlag();
				TestLog
						.debug("orbitalPosition and westEast flag of  satelliteNetworkInformation at 1st index are:");
				TestLog.debug("orbitalPosition:" + orbitalPositionAt1);
				TestLog.debug("westEast flag:" + weastEastFlagAt1);

				
				TestLog
				.debug("getting the information from satelliteNetworkInformation at '0'th index:");
				satelliteNetworkInformation0 = (SatelliteNetworkInformation) networkInformationList
						.get(0);
				networkConfig0 = satelliteNetworkInformation0
						.getNetworkConfig();
				transportStream0 = networkConfig0.getTransportStream();
				satelliteDeliveryDescriptor0 = (SatelliteDeliveryDescriptor) transportStream0
						.getDeliveryDescriptorEx();
				orbitalPositionAt0 = satelliteDeliveryDescriptor0
						.getOrbitalPosition();
				westEastFlagAt0 = satelliteDeliveryDescriptor0
						.getWestEastFlag();
				TestLog
						.debug("orbitalPosition and westEast of satelliteNetworkInformation at '0'th index are:");
				TestLog.debug("orbitalPosition:" + orbitalPositionAt0);
				TestLog.debug("westEast flag:" + westEastFlagAt0);

				
				TestLog
						.debug("now setting value of orbitalPosition and westEastflag of 1st satelliteNetworkInformation to 0th satelliteNetworkInformation");
				satelliteDeliveryDescriptor0
						.setOrbitalPosition(orbitalPositionAt1);
				satelliteDeliveryDescriptor0.setWestEastFlag(weastEastFlagAt1);
				transportStream0
						.setDeliveryDescriptorEx(satelliteDeliveryDescriptor0);
				networkConfig0.setTransportStream(transportStream0);
				satelliteNetworkInformation0.setNetworkConfig(networkConfig0);
				transportStreamManager.commit(0, satelliteNetworkInformation0);
				TestLog.debug("committed");

				TestLog.debug("after commit retriving the value from satelliteNetworkInformation at '0'th index");
				networkInformationList = transportStreamManager
						.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
				satelliteNetworkInformation0 = (SatelliteNetworkInformation) networkInformationList
						.get(0);
				networkConfig0 = satelliteNetworkInformation0
						.getNetworkConfig();
				transportStream0 = networkConfig0.getTransportStream();
				satelliteDeliveryDescriptor0 = (SatelliteDeliveryDescriptor) transportStream0
						.getDeliveryDescriptorEx();
				orbitalPositionAt0 = satelliteDeliveryDescriptor0
						.getOrbitalPosition();
				westEastFlagAt0 = satelliteDeliveryDescriptor0
						.getWestEastFlag();

				TestLog
						.debug("now orbitalPosition and westEast flag at 0th satelliteNetworkInformation are:");
				TestLog.debug("orbitalPosition:" + orbitalPositionAt0);
				TestLog.debug("westEast flag:" + westEastFlagAt0);

				TestLog.debug("RegisterSignalListener");
				transportStreamManager.registerSignalListener(
						TransportStreamManager.TUNER_1,
						signalLockStatusListener = new Listener());

				transportStreamList0 = transportStreamManager
						.getTransportStreamList();
				transportStream0 = (TransportStream) transportStreamList0
						.getCurrentElement();
				transportStreamManager.selectTransportStream(
						TransportStreamManager.TUNER_1, transportStream0);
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

			if (lockStatus != TunerStatus.LOCKED) {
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

		networkInformationList = null;

		transportStreamManager = null;

		signalLockStatusListener = null;

		transportStream0 = null;

		transportStreamList0 = null;

		satelliteNetworkInformation0 = null;

		networkConfig1 = null;

		transportStream1 = null;

		transportStreamList1 = null;

		satelliteNetworkInformation1 = null;

		networkConfig1 = null;

	}

}
