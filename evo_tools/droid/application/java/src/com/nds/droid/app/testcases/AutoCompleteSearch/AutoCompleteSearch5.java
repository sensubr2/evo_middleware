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
 *  File Name               :  AutoCompleteSearch5.java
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



/***************************************************************************************************
 * 1) Set following filters: SourceType ,SearchField , SearchLanguage ,
 * SearchString , TimeLimt , MaxResults 
 * 2) start auto search to search from source SourceType.PDL .  
 * 3) wait for search completed notification .  
 * 4) check for search complete notification received 
 * 5) retrieve results if result is not available then Pass test case , because search Complete
 * notification we got. 
 * 6) if results is more than 0 , from result list get a source of the result 
 *  and search string and compare with searching and
 * source type what we have passed to filter.
 * 7) if both are matching then test case is pass. 
 ***************************************************************************************************/
public class AutoCompleteSearch5 extends TestCase implements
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
	private boolean isTestCasePass;
	private boolean status;
	private boolean searchIntiated;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[AutoCompleteSearch5] Init Started");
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
			TestLog.info("[AutoCompleteSearch5] Init Ended: timeLimit: "
					+ AutoCompleteSearchSuite.AC_TIME_LIMIT + " maxResults: "
					+ AutoCompleteSearchSuite.AC_MAX_RESULT + " searchField: "
					+ searchField + " searchLanguage: " + searchLanguage
					+ " source: " + source + " searchString: " + searchString);
			status = true;
		} catch (Exception e) {
			TestLog.info("[AutoCompleteSearch5] Exception in init(): "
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
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException raised:while starting search"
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
		TestLog.info("[AutoCompleteSearch5] Execute Started");
		
		if (searchIntiated) {
			TestLog.info("  search intiated  ");
		} else {
			TestLog.info("  search not intiated  ");
		}
		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("TestCase Pass:");
		} else {
			setResult(FAIL);
			TestLog.info("AutoCompleteSearch5 Fail: ");
		}

		/* Dispose the session as its no more in use. */
		try {
			acsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		stall(AutoCompleteSearchSuite.AC_STALL_TIME);
		TestLog.info("execute ended");
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("SEARCH COMPLETED");
		searchIntiated = true;
		String resultSearchString = null;
		try {
			acsResultList = autoCompleteProvider.getSearchResultList();
			isTestCasePass = true;

			
				TestLog.info("[AutoCompleteSearch5] acsResultList   "
						+ acsResultList.size());
				for (int i = 0; i < acsResultList.size(); i++) {
					acsResult = (AutoCompleteSearchResultItem) acsResultList
							.elementAt(i);

					/* Display the results acquired. */
					AutoCompleteSearchSuite.printAutoCompleteResult(acsResult);

					/* Check the result should be from PDL server. */

					TestLog.info("[AutoCompleteSearch5]  result source "
							+ acsResult.getResultSource());
					TestLog.info("[AutoCompleteSearch5]  resultSearchString "
							+ resultSearchString);

					boolean sourceMatch = AutoCompleteSearchSuite
							.compareSourceType(acsResult.getResultSource(),
									source);
					boolean stringMatch = AutoCompleteSearchSuite
							.compareSearchString(searchString,
									resultSearchString);

					TestLog.info("[AutoCompleteSearch5]  sourceMatch "
							+ sourceMatch);
					TestLog.info("[AutoCompleteSearch5]  stringmatch "
							+ stringMatch);

					boolean flag = resultSearchString.equals(searchString);

					TestLog.debug(" flag " + flag);

					resultSearchString = acsResult.getAutoCompletedString();

					if (sourceMatch && stringMatch) {
						isTestCasePass = true;
					} else {
						isTestCasePass = false;
						break;
					}

				}
		

		
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : NO results found"
					+ e.getMessageId());
			isTestCasePass = false;
		}
		stall(0);
	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase FAIL:Search  Error");
		AutoCompleteSearchSuite.printAutoCompleteSearchStatus(status);
		stall(0);

	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("Search Destroyed --- " + status);
		stall(0);

	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase FAIL:Search  Stop");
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
