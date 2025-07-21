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
 *  File Name               :  AutoCompleteSearch9a.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;

/************************************************************************************************************************************************* 
 * 1) Set following filters:																													 *	
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults															 *	
 * 2) start  Auto search to search from  All source by passing search string in upper case.     					                             *             
 * 3) wait for search completed notification .																									 *	
 * 4) check for search complete notification received.after search completed notification received                                               *                   
 * 5) retrieve  results ,start second  Auto search to search from  All source by passing  same search string in lower case available .           *  
 * 6) check for search complete notification received 																							 *
 * 7) retrieve results of second search.     																									 *			
 * 8) both search  results should be equal to pass test case.  																				     *					
 *   																																			 *				
 *************************************************************************************************************************************************/

public class AutoCompleteSearch9a extends TestCase implements
		AutoCompleteSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList1 = null;
	AutoCompleteSearchResultList acsResultList2 = null;
	AutoCompleteSearchResultItem acsResult;
	private String searchLanguage;
	private int searchField;
	private int source;
	private TestCaseParam tcp;
	private String searchStringOne;
	private String searchStringTwo;
	private boolean list1Got;
	private boolean status;
	private boolean list2Got;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("[AutoCompleteSearch9a] Init Started");
			tcp = param;

			searchStringOne = AutoCompleteSearchSuite.AC_FIRST_SEARCH_STRING;
			searchStringOne = searchStringOne.toUpperCase();
			searchStringTwo = searchStringOne.toLowerCase();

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
			TestLog.info("[AutoCompleteSearch9a] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchStringOne: "
					+ searchStringOne + " searchStringTwo: " + searchStringTwo);
			status = true;
		} catch (Exception e) {
			TestLog.debug("[AutoCompleteSearch9a] Exception in init(): "
					+ e.getMessage());
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			acsProvider = gsManager.getAutoCompleteSearchProvider(acsFilter,
					this);
			try {

				acsProvider.startSearch(searchStringOne);
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException raised:while starting search"
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status)
			stall(AutoCompleteSearchSuite.AC_STALL_TIME);

		return status;
	}

	public void execute() {
		TestLog.debug("[AutoCompleteSearch9a] Execute Started");
		boolean result = false;

		if (list1Got && list2Got) {
			/* Display the results acquired. */
			AutoCompleteSearchSuite.printAutoCompleteResultList(acsResultList1);
			AutoCompleteSearchSuite.printAutoCompleteResultList(acsResultList2);
			result = AutoCompleteSearchSuite.compare(acsResultList1,
					acsResultList2);
		}

		if (result) {
			setResult(PASS);
			TestLog.debug("TestCase Pass:");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail: No event");
		}
		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		TestLog.debug("execute ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.debug("SEARCH COMPLETED");

		if (list1Got == false) {
			try {
				acsResultList1 = autoCompleteProvider.getSearchResultList();
				list1Got = true;
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : NO results found"
						+ e.getMessageId());
				list1Got = false;
			}

			/* Start a new search with the same search string but in upper case. */
			try {

				autoCompleteProvider.startSearch(searchStringTwo);
				stall(AutoCompleteSearchSuite.AC_STALL_TIME);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug("IllegalArgumentException raised:while starting search"
								+ e.getMessage());
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException raised:while starting search"
								+ e.getMessageId());
			}
		} else {
			try {
				acsResultList2 = autoCompleteProvider.getSearchResultList();
				list2Got = true;
				stall(0);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : NO results found"
						+ e.getMessageId());
			}
		}

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase FAIL:Search  Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);

		/* Stop the wait timer. */
		stall(0);

	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.debug("TestCase :Search Destroyed" + status);

		/* Stop the wait timer. */
		stall(0);

	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.debug("TestCase :Search  Stop");

		/* Stop the wait timer. */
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
		searchStringOne = null;
		TestLog.debug("unInit ends");
	}

}
