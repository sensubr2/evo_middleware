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
 *  File Name           	:  CableScan_019_SetNetworkType.java
 *  Description				:  TC to check working of networkSearchFilter.setNetworkType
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
import com.nds.epg.system.transportstream.NetworkSearchFilter;

/* TestCase to set valid NetworkType in networkSearchFilter*/

public class CableScan_012_SetNetworkType extends TestCase {

	private NetworkSearchFilter networkSearchFilter;

	private TestCaseParam tcp;

	private int networkType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_012_SetNetworkType: Inside init");
		tcp = param;
		
		/* Get an instance of the search filter, whihc is to be used for setting 
		 * filter parameters */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		/* Get NetworkType from .xml file, param extractors */
		networkType = ParameterExtractor.getIntParamValue(tcp, "NetworkType");
		
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_012_SetNetworkType: Inside execute");

		try {
			TestLog.debug("trying to set valid NetworkType and value:"
					+ networkType);
			networkSearchFilter.setNetworkType(networkType);
			TestLog.debug("did not throw any Exception So TestCase Passed:");
			setResult(PASS);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException:");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("got InvalidParameterException:");
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("CableScan_012_SetNetworkType: Inside uninit");

		/* Reinitialize the object to null */
		networkSearchFilter = null;
		tcp = null;
	}
}
