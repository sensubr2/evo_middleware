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
 *  File Name               :  AutoCompleteSearch12.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SourceType;



/***************************************************************************************************
 * 1) Set following filters:																	   *		
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults			   *	
 * 2) start  First auto complete search 														   *
 * 3) then Immediately start new Auto complete search, before getting the notification.			   *	
 * 3) wait for search completed notification .													   *			
 * 4) check for search complete notification received 											   *	
 * 5) retrieve  results if result is not available then Pass test case ,						   *	
 *    because  search Complete notification we got.												   *			
 * 6) if results is more than 0,from result list get search string and compare with second search  *
 *      string 																					   *   
 * 7) if both are matching then test case is pass.												   *	  
 ***************************************************************************************************/



public class AutoCompleteSearch12 extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	private String searchString;
	private boolean status;
	private String newSearchString;
	private AutoCompleteSearchResultList acsResultList;
	private boolean resultsGot;

	private boolean searchCompleted;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch12] Init Started");
			searchString = AutoCompleteSearchSuite.AC_FIRST_SEARCH_STRING;
			newSearchString = AutoCompleteSearchSuite.AC_SECOND_SEARCH_STRING;

			 
			
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();

			acsFilter.setTimeLimit(AutoCompleteSearchSuite.AC_TIME_LIMIT);
			acsFilter.setMaxResults(AutoCompleteSearchSuite.AC_MAX_RESULT);
			acsFilter.setSearchField(SearchFields.ALL_STRING_FIELDS);
			acsFilter.setSearchLanguage(ISO639Lang.English);
			acsFilter.setSource(SourceType.ALL);

			gsManager = GlobalSearchManager.getInstance();
			TestLog.info("[AutoCompleteSearch12] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ SearchFields.ALL_STRING_FIELDS + " searchLanguage: "
					+ ISO639Lang.English + " source: " + SourceType.ALL
					+ " searchString: " + searchString + "newSearchString  "
					+ newSearchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch12] Exception in init(): "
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
				acsProvider.startSearch(newSearchString);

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
		TestLog.info("[AutoCompleteSearch12] Execute Started");
		if (searchCompleted) {
			if (resultsGot) {
				TestLog.info("[AutoCompleteSearch12] acsResultList.size() "
						+ acsResultList.size());
				if (acsResultList != null && acsResultList.size() > 0) {

					AutoCompleteSearchResultItem acResult = (AutoCompleteSearchResultItem) acsResultList
							.next();

					String searchedString = acResult.getAutoCompletedString();
					searchedString = searchedString.toLowerCase();
					newSearchString = newSearchString.toLowerCase();
					TestLog.info(" new search string in lower case"
							+ newSearchString);
					if (searchedString.equals(newSearchString)) {
						TestLog.info("[AutoCompleteSearch12] PASS");
						setResult(PASS);
					} else {
						TestLog
								.info("[AutoCompleteSearch12] FAIL. Search string is not matching  searchedString  "
										+ searchedString
										+ "  acResult.getAutoCompletedString() "
										+ acResult.getAutoCompletedString());
						setResult(FAIL);

					}

				} else {
					TestLog
							.info("[AutoCompleteSearch12] ACS RESULTS LIST IS LESS THAN ZERO");
					// setResult(PASS);
				}

			} else {
				TestLog
						.info("[AutoCompleteSearch12] ACS RESULTS STILL NOT GOT");

			}
		} else {
			TestLog.info("[AutoCompleteSearch12] FAIL. Search not Initiated.");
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

		TestLog.info("[AutoCompleteSearch12] Execute Ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("SEARCH COMPLETED AutoCompleteSearch12 " + status);
		try {
			searchCompleted = true;
			TestLog.info("retrive result intiated ");
			acsResultList = autoCompleteProvider.getSearchResultList();
			TestLog.info("retrive result completed ");
			resultsGot = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : NO results found"
					+ e.getMessageId());
			resultsGot = false;
		}

		/* Stop the wait timer. */
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("TestCase FAIL:Search  Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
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
		TestLog.info("Uninit  start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		searchString = null;
		TestLog.info("unInit ends");
	}
}
