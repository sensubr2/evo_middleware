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
 *  File Name           	:  CableScan_023_SetSearchModeWithInvalidSearchMode.java
 *  Description				:  TC to check working of networkSearchFilter.setSearchMode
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

/* TestCase to set invalid SearchMode in NetworkSearchFilter */

public class CableScan_023_SetSearchModeWithInvalidSearchMode extends TestCase {

	private NetworkSearchFilter networkSearchFilter;

	private TestCaseParam tcp;
	
	private int searchMode = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_023_SetSearchModeWithInvalidSearchMode: Inside init");
		tcp = param;

		/* Get an instance of the search filter, which is to be used for setting 
		 * filter parameters */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		/* Get searchMode from .xml file, param extractors */
		searchMode = ParameterExtractor.getIntParamValue(tcp, "SearchMode");
		
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_023_SetSearchModeWithInvalidSearchMode: Inside execute");

		try {
			/* Trying to set the invalid searchMode */
			TestLog.debug("settin invalid SearchMode:");
			networkSearchFilter.setSearchMode(searchMode);
			TestLog.debug("Did not throw any Exception So TestCase Failed:");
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

		TestLog.debug("CableScan_023_SetSearchModeWithInvalidSearchMode: Inside uninit");
		
		/* Reinitialize the object to null*/
		networkSearchFilter = null;
		tcp = null;

	}

}
