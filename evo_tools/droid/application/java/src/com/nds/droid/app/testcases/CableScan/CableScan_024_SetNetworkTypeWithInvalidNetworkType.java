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
 *  File Name           	:  CableScan_024_SetNetworkTypeWithInvalidNetworkType.java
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

/* TestCase to set invalid NetworkType in NetworkSearchFilter */

public class CableScan_024_SetNetworkTypeWithInvalidNetworkType extends TestCase {

	private NetworkSearchFilter networkSearchFilter;

	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_024_SetNetworkTypeWithInvalidNetworkType: Inside init");
		tcp = param;

		/* Get an instance of the search filter, which is to be used for setting 
		 * filter parameters */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_024_SetNetworkTypeWithInvalidNetworkType: Inside execute");

		try {
			/* trying to set the invalid NetworkType */
			TestLog.debug("trying to set invalid NetworkType:");
			networkSearchFilter.setNetworkType(ParameterExtractor
					.getIntParamValue(tcp, "NetworkType"));
			TestLog.debug("did not throw any Exception So TestCase Failed:");
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException:");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("got InvalidParameterException So TestCase Passed:");
			setResult(PASS);
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_024_SetNetworkTypeWithInvalidNetworkType: Inside uninit");
		
		/* Reinitialize the objects to null*/
		networkSearchFilter = null;
		tcp = null;

	}

}
