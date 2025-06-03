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
 *  File Name               :   TestCase8.java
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
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;

/*  Testcase to set to an invalid lower and upper frequency and select transportstream to check the signallock in Lnb configuration  */

public class TestCase8 extends TestCase {

	NetworkInformationList networkInformationList = null;

	TransportStreamManager transportStreamManager = null;

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	TransportStreamList transportStreamList = null;

	DVBDeliveryDescriptor dvbDeliveryDescriptor = null;

	TransportStream transportStream = null;

	LNBConfig lnbConfig = null;

	int lowerOscillatorFrequency = -1;

	int upperOscillatorFrequency = -1;

	int lowerOsFrequency = -1;

	int upperOsFrequency = -1;

	int transportStreamNumber = -1;

	boolean SignalLockCheck = false;

	TestCaseParam tcp = null;

	Listener signalLockStatusListener = null;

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

				lnbConfig = satelliteNetworkInformation.getLNBConfig();
				lowerOscillatorFrequency = lnbConfig
						.getLowerOscillatorFrequency();
				upperOscillatorFrequency = lnbConfig
						.getUpperOscillatorFrequency();

				TestLog
						.debug("current lower and upper oscillatorFrequencies are:");
				TestLog.debug("LoweroscilatorFrequency:"
						+ lowerOscillatorFrequency);
				TestLog.debug("upperoscillatorFrequency:"
						+ upperOscillatorFrequency);

				lowerOsFrequency = ParameterExtractor.getIntParamValue(tcp,
						"lowerOsFrequency");
				upperOsFrequency = ParameterExtractor.getIntParamValue(tcp,
						"upperOsFrequency");
				transportStreamNumber = ParameterExtractor.getIntParamValue(
						tcp, "transportStreamNumber");

				TestLog.debug("lower and upper frequencies to be set are:"
						+ lowerOsFrequency + " and " + upperOsFrequency);

				lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency);
				lnbConfig.setUpperOscillatorFrequency(upperOsFrequency);
				satelliteNetworkInformation.setLNBConfig(lnbConfig);
				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");

				TestLog.debug("RegisterSignalListener");
				transportStreamManager.registerSignalListener(
						TransportStreamManager.TUNER_1,
						signalLockStatusListener = new Listener());
				stall(60000);
				transportStreamList = transportStreamManager
						.getTransportStreamList();
				transportStream = (TransportStream) transportStreamList
						.elementAt(transportStreamNumber);
				transportStreamManager.selectTransportStream(
						TransportStreamManager.TUNER_1, transportStream);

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

			TestLog.debug("inside listner signalLockStatusListner");
			TestLog.debug("tuner ID and lockstatus:" + tunerID + ","
					+ lockStatus);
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

		try {

			transportStreamManager.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, signalLockStatusListener);
			networkInformationList = transportStreamManager
					.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);

			if (!networkInformationList.isEmpty()) {
				satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList
						.get(0);

				lnbConfig = satelliteNetworkInformation.getLNBConfig();
				lnbConfig.setLowerOscillatorFrequency(lowerOscillatorFrequency);
				lnbConfig.setUpperOscillatorFrequency(upperOscillatorFrequency);
				satelliteNetworkInformation.setLNBConfig(lnbConfig);
				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");
			} else {
				TestLog.debug("networkInformationList is empty");
			}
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

		lnbConfig = null;

	}

}
