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
 *  File Name               :  AutoCompleteSearch1.java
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
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.DiskEvent;


/*********************************************************************************************** 
 * 1) Set following filters:                                                                   *
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults        *
 * 2) Start Auto Complete Search with  valid search string                                     *
 * 3) wait for search completed notification .                                                 * 
 * 4) Once search completed notification got pass test case.                                   *  
 *                                                                                             *
 ***********************************************************************************************
 **/
public class AutoCompleteSearch1 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchString;
	private boolean status;

	private boolean searchCompleted;
	private DiskEvent firstEvent;
	private int catalogueId;
	private int classificationId;
	private String regionId;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch1] Init Started");
			tcp = param;
			searchString = AutoCompleteSearchSuite.AC_FIRST_SEARCH_STRING;
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			source = ParameterExtractor.getIntParamValue(tcp, "source");

			catalogueId = ParameterExtractor.getIntParamValue(tcp, "catalogueId");
			classificationId = ParameterExtractor.getIntParamValue(tcp, "classificationId");
			regionId = ParameterExtractor.getStringParamValue(tcp,
			"regionId");
	
			
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(source);
			
			
			
			
			if ((source == SourceType.ALL) || ((source & SourceType.RECORDED) != SourceType.RECORDED))
			{
				acsFilter.setCatalogueId(catalogueId);
				acsFilter.setClassificationId(classificationId);
				acsFilter.setRegionId(regionId);
			}
			else
			{
			    // No need of setting these filters if source is not SourceType.RECORDED .
			}
			
			
			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch2] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch1] Exception in init(): "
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

				acsProvider.startSearch(searchString);

			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException raised");
				status = false;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: startSearch(): "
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
		TestLog.info("[AutoCompleteSearch1] Execute Started");
		if (searchCompleted) {
			TestLog.info("[AutoCompleteSearch1] PASS");
			setResult(PASS);
		} else {
			TestLog.info("[AutoCompleteSearch1] FAIL. Search not Initiated.");
			setResult(FAIL);
		}

		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException: dispose(): "
					+ e.getMessageId());
		}

		TestLog.info("[AutoCompleteSearch1] Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("SEARCH COMPLETED");
		searchCompleted = true;
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("onSearchError: Search Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("onSearchDestroy: Search Session Destroyed ");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase :Search  Stop ");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
		/* Stop the wait timer. */
		stall(0);
	}

	public void unInit() {
		TestLog.info("Uninit  start");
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
