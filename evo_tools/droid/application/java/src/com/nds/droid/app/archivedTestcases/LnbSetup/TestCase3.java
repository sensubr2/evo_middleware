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
 *  File Name               :   TestCase3.java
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
import com.nds.epg.system.transportstream.DiSeqcConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;

/*TestCase to set to an valid Diseqc mode  and select transportstream to check the signallock in Diseqc configuration*/

public class TestCase3 extends TestCase {

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	DiSeqcConfig diSeqcConfig = null;

	TransportStreamManager transportStreamManager = null;

	NetworkInformationList networkInformationList = null;

	TransportStreamList transportStreamList = null;

	TransportStream transportStream = null;

	int diseqcModeToCheck = -1;

	int diseqcMode = -1;

	TestCaseParam tcp = null;

	Listener signalLockStatusListener = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("TestCase3: Inside Init");
		transportStreamManager = TransportStreamManager.getInstance();
		tcp = param;
		signalLockStatusListener = new Listener();

		return true;
	}

	public void execute() {
		TestLog.debug("TestCase3: Inside execute");

		try {

			networkInformationList = transportStreamManager
					.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);

			if (!networkInformationList.isEmpty()) {
				satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList
						.get(0);

				diSeqcConfig = satelliteNetworkInformation.getDiseqcConfig();

				diseqcModeToCheck = diSeqcConfig.getDiseqcMode();

				TestLog.debug("current Diseqc mode:" + diseqcModeToCheck);

				diseqcMode = ParameterExtractor.getIntParamValue(tcp,
						"DiseqcMode1");

				TestLog.debug("Diseqc mode to be set:" + diseqcMode);

				diSeqcConfig.setDisecqMode(diseqcMode);
				satelliteNetworkInformation.setDiseqcConfig(diSeqcConfig);

				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");

				TestLog.debug("RegisterSignalListener");
				transportStreamManager.registerSignalListener(
						TransportStreamManager.TUNER_1,
						signalLockStatusListener);
				transportStreamList = transportStreamManager
						.getTransportStreamList();
				transportStream = (TransportStream) transportStreamList
						.getCurrentElement();

				transportStreamManager.selectTransportStream(
						TransportStreamManager.TUNER_1, transportStream);

				stall(10000);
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

		} catch (TransportStreamException e) {

			TestLog.debug("TransportStreamException");
			e.printStackTrace();
			setResult(FAIL);

		} catch (Exception e) {

			TestLog.debug("General Exception");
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
				TestLog.debug("TestCase Failed");
				setResult(FAIL);
			}
		}

	}

	public void unInit() {
		TestLog.debug("TestCase3: Inside UnInit");

		try {
			transportStreamManager.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, signalLockStatusListener);
		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
		}

		satelliteNetworkInformation = null;

		diSeqcConfig = null;

		transportStreamManager = null;

		networkInformationList = null;
	}

}
