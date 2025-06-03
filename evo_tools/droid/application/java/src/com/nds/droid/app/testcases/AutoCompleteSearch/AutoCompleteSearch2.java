/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  AutoCompleteSearch
 *  File Name               :  AutoCompleteSearch2.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;

/********************************************************************************************** 
 * 1) Set following filters:																  *
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults		  *	
 * 2) start auto complete search with  null search string									  *	
 * 3) IllegalArgumentException should throw by startsearch() API to Pass test case.           *
 **********************************************************************************************/

public class AutoCompleteSearch2 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("init started");
			tcp = param;
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchString = null;
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter, this);
			TestLog.debug("init ended");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		TestLog.debug("execute started");
	
		try {
			acsProvider.startSearch(searchString);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception raised");
			exceptionRaised = true;
		} catch (GlobalSearchException e) {
			TestLog.debug("Exception raised");
			exceptionRaised = false;
		}
		if (exceptionRaised) {
			TestLog.debug("Test Case Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("Test Case Fail :IllegalArgumentException should raise");
			setResult(FAIL);
		}
		TestLog.debug("execute ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase Pass:Search Start");

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase FAIL:Search Error");
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.debug("TestCase FAIL:Search Destroyed");
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase FAIL:Search  Stop");

	}

	public void unInit() {
		TestLog.debug("Uninit start start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		searchLanguage = null;
		searchField = -1;
		source = -1;
		tcp = null;
		searchString = null;
		TestLog.debug("unInit ends");
	}
}
