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
 *  File Name           	:  CableScan_022_SetSearchTypeWithInvalidSearchType.java
 *  Description				:  TC to check working of networkSearchFilter.setSearchType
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

/* TestCase to check working of networkSearchFilter.setSearchType by setting invalid searchType */

public class CableScan_022_SetSearchTypeWithInvalidSearchType extends TestCase {

	private NetworkSearchFilter networkSearchFilter;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_022_SetSearchTypeWithInvalidSearchType: Inside init");
		tcp = param;

		/* Get an instance of the search filter, which is to be used for setting 
		 * filter parameters */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_022_SetSearchTypeWithInvalidSearchType: Inside execute");

		try {
			/* Get search Type from .xml file, and then use it as argument
			 * for the setSearchType */
			TestLog.debug("Setting invalid searchType...:");
			networkSearchFilter.setSearchType(ParameterExtractor
					.getIntParamValue(tcp, "SEARCHTYPE"));
			TestLog.debug("Did not throw any Exception, so TestCase Failed:");
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException:");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("Got InvalidParameterException So TestCase Passed:");
			setResult(PASS);
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_022_SetSearchTypeWithInvalidSearchType: Inside uninit");
		
		/* Reinitialize the object to null*/
		networkSearchFilter = null;
		tcp = null;
	}
}
