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
 *  File Name               :   TestCase6.java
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
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* TestCase to set to an invalid lower and upper frequency in Lnb configuration*/

public class TestCase6 extends TestCase {

	NetworkInformationList networkInformationList = null;

	TransportStreamManager transportStreamManager = null;

	SatelliteNetworkInformation satelliteNetworkInformation = null;

	LNBConfig lnbConfig = null;

	int lowerOscillatorFrequency = -1;

	int upperOscillatorFrequency = -1;

	int lowerOsFrequency = -1;

	int upperOsFrequency = -1;

	TestCaseParam tcp = null;

	boolean status = false;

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
				TestLog.debug("lower and upper frequencies to be set are:"
						+ lowerOsFrequency + " and " + upperOsFrequency);

				lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency);
				lnbConfig.setUpperOscillatorFrequency(upperOsFrequency);
				satelliteNetworkInformation.setLNBConfig(lnbConfig);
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

			TestLog.debug("GeneralException");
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

		TestLog.debug("Inside uninit");

		networkInformationList = null;

		transportStreamManager = null;

		satelliteNetworkInformation = null;

		lnbConfig = null;

	}

}
