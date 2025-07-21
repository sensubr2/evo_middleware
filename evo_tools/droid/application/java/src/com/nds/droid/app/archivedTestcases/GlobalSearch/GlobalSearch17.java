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
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  GlobalSearch17.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;


import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,criteriaFlags. *
 * 2) start global search by passing non matching string.                                                 *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) after search retrieve page  success retrieve search result.                                         *      
 * 6) retrieve search result should success without any exception.                                        *                       
 * 7) pass the test case , if no exception raised.                                                        *                                                         
 *                                                                                                        *
 * ********************************************************************************************************/
public class GlobalSearch17 extends TestCase implements GlobalSearchListener {
	GlobalSearchManager gsManeger = null;
	GlobalSearchProvider gsProvider = null;
	GlobalSearchFilter gsFilter = null;
	SortCriteria sortCriteria = null;

	private int searchField;
	private String languageCode;
	private int source;
	private String searchString;
	private TestCaseParam tcp;

	private boolean getResultIscalled;

	private boolean status;
	private int order;
	private int sortType;
	private GlobalSearchResultList gsResult;
	private boolean retrieveStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchString = "abcd";
			order = ParameterExtractor.getIntParamValue(tcp, "order");

			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");

			gsFilter.setSearchField(searchField);
			gsFilter.setSearchLanguage(languageCode);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManeger = GlobalSearchManager.getInstance();
			gsProvider = gsManeger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}
		if (status) {
			try {
				gsProvider.startSearch();
				status = true;
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : while staring search "
						+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		return status;
	}

	public void execute() {
		TestLog.debug("execute started ");
		if (getResultIscalled) {
			setResult(PASS);
			TestLog.debug("Test Case : PASS");
		} else {
			setResult(FAIL);
			TestLog.debug("Test Case: FAIL");
		}

       /*
        *  dispose search session 
        * */
		try {

			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog
					.debug("GlobalSearchException : while  closing search session"
							+ e.getMessageId());
		}
		TestLog.debug("execute Ended");
	}

	public void unInit() {
		gsManeger = null;
		gsFilter = null;
		gsProvider = null;

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback " + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback " + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info("onGlobalSearchRetrieval : callback " + status);
		try {

			gsResult = globalSearchProvider.getSearchResultList();
			TestLog.info("result called "+gsResult);
			getResultIscalled = true;
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback " + status);
		if (SearchStatus.COMPLETED == status) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback");
	}

}
