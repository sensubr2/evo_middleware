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
 *  File Name               :   TestCase9.java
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
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* Testcase to set to an valid orbitalposition and westeast flag in network configuration */

public class TestCase9 extends TestCase {

	NetworkInformationList networkInformationList = null;

	TransportStreamManager transportStreamManager = null;

	TransportStream transportStream = null;

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	NetworkConfig networkConfig = null;

	SatelliteDeliveryDescriptor satelliteDeliveryDescriptor = null;

	int orbitalPosition = -1;

	int WestEastFlag = -1;

	int orbitalPositionToSet = -1;

	int WestEastFlagToSet = -1;

	TestCaseParam tcp = null;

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
				WestEastFlag = satelliteDeliveryDescriptor.getWestEastFlag();

				TestLog.debug("current orbitalPosition and WestEastFlag are:"
						+ orbitalPosition + " and " + WestEastFlag);

				orbitalPositionToSet = ParameterExtractor.getIntParamValue(tcp,
						"orbitalPosition");
				WestEastFlagToSet = ParameterExtractor.getIntParamValue(tcp,
						"westEastflag");
				TestLog
						.debug("the orbitalposiotion and westeastFlag to be set are:"
								+ orbitalPositionToSet
								+ " and "
								+ WestEastFlagToSet);

				satelliteDeliveryDescriptor
						.setOrbitalPosition(orbitalPositionToSet);
				satelliteDeliveryDescriptor.setWestEastFlag(WestEastFlagToSet);
				transportStream
						.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
				networkConfig.setTransportStream(transportStream);
				satelliteNetworkInformation.setNetworkConfig(networkConfig);

				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");

				TestLog
						.debug("verifying whether it is committed the changes or not");
				networkInformationList = transportStreamManager
						.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);

				if (!networkInformationList.isEmpty()) {
					satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList
							.get(0);
					networkConfig = satelliteNetworkInformation
							.getNetworkConfig();
					transportStream = networkConfig.getTransportStream();
					satelliteDeliveryDescriptor = (SatelliteDeliveryDescriptor) transportStream
							.getDeliveryDescriptorEx();
					orbitalPosition = satelliteDeliveryDescriptor
							.getOrbitalPosition();
					WestEastFlag = satelliteDeliveryDescriptor
							.getWestEastFlag();
				} else {
					TestLog
							.debug("after commit networkInformationList is empty");
					orbitalPosition = -1;
					WestEastFlag = -1;
				}

				if (orbitalPosition == orbitalPositionToSet
						&& WestEastFlag == WestEastFlagToSet) {
					TestLog.debug("TestCase Passed");
					setResult(PASS);
				} else {
					TestLog.debug("TestCase Failed");
					setResult(FAIL);
				}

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

	public void unInit() {

		TestLog.debug("Inside Unint");

		networkInformationList = null;

		transportStreamManager = null;

		satelliteNetworkInformation = null;

		transportStream = null;

		networkConfig = null;

		satelliteDeliveryDescriptor = null;

		tcp = null;

	}

}
