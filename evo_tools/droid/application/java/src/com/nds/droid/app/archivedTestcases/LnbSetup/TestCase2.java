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
 *  File Name               :   TestCase2.java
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
import com.nds.epg.system.transportstream.TransportStreamManager;

/* TestCase to set to an invalid Diseqc mode in Diseqc configuration */

public class TestCase2 extends TestCase {

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	DiSeqcConfig diSeqcConfig = null;

	TransportStreamManager transportStreamManager = null;

	NetworkInformationList networkInformationList = null;

	int diseqcModeToCheck = -1;

	int diseqcMode = -1;

	boolean status = false;

	TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("TestCase2: Inside Init");
		transportStreamManager = TransportStreamManager.getInstance();

		tcp = param;

		return true;
	}

	public void execute() {
		TestLog.debug("TestCase2: Inside execute");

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
						"DiseqcMode");

				TestLog.debug("Diseqc mode to be set:" + diseqcMode);

				diSeqcConfig.setDisecqMode(diseqcMode);

				satelliteNetworkInformation.setDiseqcConfig(diSeqcConfig);

				transportStreamManager.commit(0, satelliteNetworkInformation);
				TestLog.debug("committed");
			} else {
				TestLog.debug("networkInformationList is empty");
				status = false;
			}

		} catch (PersistentStoreException e) {

			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			status = false;

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			status = true;

		} catch (Exception e) {

			TestLog.debug("General Exception");
			e.printStackTrace();
			status = false;

		}

		if (status == true) {
			TestLog.debug("TestCase Passed");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Failed");
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.debug("TestCase2: Inside UnInit");

		satelliteNetworkInformation = null;

		diSeqcConfig = null;

		transportStreamManager = null;

		networkInformationList = null;
	}

}
