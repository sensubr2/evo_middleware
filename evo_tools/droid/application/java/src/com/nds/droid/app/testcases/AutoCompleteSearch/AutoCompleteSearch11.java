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
 *  File Name               :  AutoCompleteSearch11.java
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


/***************************************************************************************************
 * 1) Set following filters:																	   *		
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults			   *	
 * 2) start auto complete  search .																   *	
 * 3) wait for search completed notification .													   *			
 * 4) check for search complete notification received 											   *	
 * 5) dispose the session, wait for Dispose success  notification.   						       *	
 * 6) After dispose success , try to get search  result,                                           *	
 * 7) GlobalSEarchExcepiton should throw while retrieving search.                                  *												   *	  
 ***************************************************************************************************/

public class AutoCompleteSearch11 extends TestCase implements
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
	private boolean dispose;
	private boolean disposeSucess;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("[AutoCompleteSearch11] Init Started");
			tcp = param;
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchString = ParameterExtractor.getStringParamValue(tcp,
					"searchString");
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter,
					this);
			TestLog.debug("[AutoCompleteSearch11] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.debug("[AutoCompleteSearch11] Exception in init(): "
					+ e.getMessage());
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				acsProvider.startSearch(searchString);

			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException raised "
						+ e.getMessageId());
				status = false;

			}
		}
		/* Start the timer only if the status == true. */
		if (status)
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		TestLog.debug("[AutoCompleteSearch11] Init Ended");
		return status;
	}

	public void execute() {
		TestLog.debug("[AutoCompleteSearch11] Execute Started");
		if (disposeSucess) {
			try {
				acsProvider.getSearchResultList();
				TestLog.debug(" search  result after search disposed");
			} catch (GlobalSearchException e) {
				exceptionRaised = true;
				TestLog
						.debug("GlobalSearchException: while getting search result "
								+ e.getMessageId());
			}
		}
		if (exceptionRaised) {
			TestLog.debug("Test Case Pass: NO result found");
			setResult(PASS);
		} else {
			TestLog.debug("Test Case Fail: search session not disposed  ");
			setResult(FAIL);
		}
		TestLog.debug("[AutoCompleteSearch11] Execute Ended");

	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("onSearchStart " + status);
		try {
			acsProvider.dispose();
			dispose = true;
			TestLog.debug("search session disposed");
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException: while disposing "
					+ e.getMessageId());
			dispose = false;
		}

		if (dispose) {
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
			disposeSucess = true;
		}

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("TestCase FAIL:Search  Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
		disposeSucess = false;
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {

		disposeSucess = true;
		stall(0);
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("TestCase FAIL:Search  Stop");
		stall(0);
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
