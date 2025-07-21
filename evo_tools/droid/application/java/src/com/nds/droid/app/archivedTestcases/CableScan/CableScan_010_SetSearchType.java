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
 *  File Name           	:  CableScan_010_SetSearchType.java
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

/* TestCase to check working of networkSearchFilter.setSearchType by setting valid searchType */

public class CableScan_010_SetSearchType extends TestCase {

	private NetworkSearchFilter networkSearchFilter;
	private TestCaseParam tcp;
	private int searchType = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_010_SetSearchType: Inside init");

		tcp = param;
		
		/* Get an instance of the search filter, which is to be used for setting 
		 * filter parameters */
		networkSearchFilter = NetworkSearchFilter.getOtherNetworkSearchFilter();

		/* Get search Type from .xml file, param extractors */
		searchType = ParameterExtractor.getIntParamValue(tcp, "SEARCHTYPE");		
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_010_SetSearchType: Inside execute");
		try {
			TestLog.debug("Setting valid searchType for networkSearchFilter..."
					+ searchType);
			networkSearchFilter.setSearchType(searchType);

			if (networkSearchFilter.getSearchType() == searchType) {
				TestLog.debug("CableScan_010_SetSearchType: TestCase Passed:");
				setResult(PASS);
			} else {
				TestLog.debug("CableScan_010_SetSearchType: TestCase Failed:");
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException:");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("got InvalidParameterException:");
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("CableScan_010_SetSearchType: Inside uninit");

		/* Reinitialize the object to null */
		networkSearchFilter = null;
		tcp = null;
	}
}
