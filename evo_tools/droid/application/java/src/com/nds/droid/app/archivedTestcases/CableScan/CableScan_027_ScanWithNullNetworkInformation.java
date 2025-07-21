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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  CableScan
 *  File Name           	:  CableScan_027_ScanWithNullNetworkInformation.java
 *  Description				:  TC to perform startNetworkScan operation with null networkInfoObj
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* TestCase to perform startNetworkScan operation with null networkInfo object */

public class CableScan_027_ScanWithNullNetworkInformation extends TestCase {

	private TransportStreamManager transportStreamManager;

	private NetworkSearchFilter networkSearchFilter;

	private CableNetworkInformation networkInfo;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_027_ScanWithNullNetworkInformation init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		transportStreamManager = TransportStreamManager.getInstance();
		
		/* Get CableNetworkInformation object to set network information like frequency, modulation
		 * FEC inner and outer rate so on... */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_027_ScanWithNullNetworkInformation execute");

		try {
			/* Starting the sacn operation here */
			TestLog.debug("Starting network scan operation with null networkInfoObj");
			transportStreamManager.startNetworkScan(networkSearchFilter,
					networkInfo, true);

			TestLog.debug("Did not throw any Exception, so TestCase Failed:");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("Got InvalidParameterException, so TestCase Passed:");
			setResult(PASS);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got InvalidParameterException:");
			setResult(FAIL);

		} catch (TransportStreamException e) {
			TestLog.debug("got InvalidParameterException:");
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("CableScan_027_ScanWithNullNetworkInformation uninit");

		/* Reinitialize the objects to null*/
		transportStreamManager = null;
		networkSearchFilter = null;
		networkInfo = null;
	}
}
