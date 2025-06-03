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
 *  File Name               :  AutoCompleteSearch4b.java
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
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchStatus;


/***************************************************************************************************
 * 1) Set following filters:																	   *		
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults			   *	
 * 2) start auto search to search from source SourceType.RECORDED & string fields other than Title *								   *	
 * 3) search should not start													                   *			
 ***************************************************************************************************/
public class AutoCompleteSearch4b extends TestCase implements
		AutoCompleteSearchListener {
	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList = null;
	AutoCompleteSearchResultItem acsResult;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean status;

	private boolean testcasePass;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch4b] Init Started");
			tcp = param;

			searchString = AutoCompleteSearchSuite.AC_FIRST_SEARCH_STRING;
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch4b] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch4b] Exception in init(): "
					+ e.getMessage());
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {

			try {
				acsProvider = gsManager.getAutoCompleteSearchProvider(
						acsFilter, this);

				searchString = searchString.toLowerCase();
				TestLog.info(" search string in lower case" + searchString);
				acsProvider.startSearch(searchString);
			}

			catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException raised:while starting search"
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status) {
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		}

		return status;
	}

	public void execute() {
		TestLog.info("[AutoCompleteSearch4b] Execute Started");

		if (testcasePass) {
			setResult(PASS);
			TestLog.info("TestCase Pass:");
		} else {
			setResult(FAIL);
			TestLog.info("TestCase Fail: ");
		}
		if (!testcasePass) {
			try {
				acsProvider.dispose();
				stall(AutoCompleteSearchSuite.AC_STALL_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException " + e.getMessageId());
			}
			TestLog.info("execute ended");
		}
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("SEARCH COMPLETED");
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase FAIL:Search  Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);

		if (status == SearchStatus.FAILED) {
			testcasePass = true;
		}

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("TestCase :Search Destroyed");

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase :Search  Stop");

		/* Stop the wait timer. */
		stall(0);
	}

	public void unInit() {
		TestLog.info("Uninit start start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		searchLanguage = null;
		searchField = -1;
		source = -1;
		tcp = null;
		searchString = null;
		TestLog.info("unInit ends");
	}

}
