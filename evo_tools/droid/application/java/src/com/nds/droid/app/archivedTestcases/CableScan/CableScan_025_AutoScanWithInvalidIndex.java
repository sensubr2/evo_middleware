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
 *  File Name           	:  CableScan_025_AutoScanWithInvalidIndex.java
 *  Description				:  TC to perform startHomeNetworkAutoSearch operation with invalid index
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* TestCase to perform startHomeNetworkAutoSearch operation with invalid index */

public class CableScan_025_AutoScanWithInvalidIndex extends TestCase {

	private TransportStreamManager transportStreamManager;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_025_AutoScanWithInvalidIndex init");
		
		/* Get an instance of the transportStreamManagaer */
		transportStreamManager = TransportStreamManager.getInstance();

		tcp = param;
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_025_AutoScanWithInvalidIndex execute");

		try {
			TestLog.debug("trying to set invalid index:"
					+ ParameterExtractor.getIntParamValue(tcp, "index"));
			transportStreamManager
					.startHomeNetworkAutoSearch(ParameterExtractor
							.getIntParamValue(tcp, "index"));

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

		TestLog.debug("CableScan_025_AutoScanWithInvalidIndex uninit");

		/* Reinitialize the objects to null*/
		transportStreamManager = null;

		tcp = null;

	}

}
