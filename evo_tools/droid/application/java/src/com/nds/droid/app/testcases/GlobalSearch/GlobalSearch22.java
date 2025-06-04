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
 *  File Name               :  GlobalSearch22.java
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
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;





/***********************************************************************************************************
 * 1) set following filters:                                                                               *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria.                *
 * 2) start global search  get a result and wait for SEAERCH_COMPLTE OR SEARCH_PROGRESS .                  *             
 * 3) check for search SEAERCH_COMPLTE OR SEARCH_PROGRESS notification received.                           *
 * 4) after SEAERCH_COMPLTE OR SEARCH_PROGRESS notification, call two time retrieve  page simultaneously . *
 * 5) we should get SearchStatus.RETRIEVAL_FAILED notification to pass .                                   *      
 *                                                                                                         *
 * *********************************************************************************************************/
public class GlobalSearch22 extends TestCase implements GlobalSearchListener {

	private GlobalSearchFilter gsFilter = null;

	private SortCriteria sortCriteria = null;

	private GlobalSearchProvider gsProvider = null;

	private GlobalSearchManager gsManager = null;

	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean status = false;

	private int sortOrder;

	private int sortType;

	private boolean retrieveInitiated = false;

	private boolean exceptionRaised;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("Init started");
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
	
			source = ParameterExtractor.getIntParamValue(tcp, "source");
	
			 searchString=GlobalSearchSuite.GS_FIRST_SEARCH_STRING;
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");

			sortOrder = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setSearchField(searchField);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);

			/* Sort Filter. */
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.info("Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status == true) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		TestLog.info("init ended");
		return status;
	}

	public void execute() {

		TestLog.info("Execute started");
		if (exceptionRaised) {
			TestLog.info("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.info("TestCase FAIL");
			setResult(FAIL);
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info("Execute ended");
	}

	public void unInit() {
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		/* Update searchStarted variable to true. */
		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH INITIATED");


		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve previous page. */
			try {
				TestLog.info("retrievePage : FIRST_PAGE Intiated");
				GlobalSearchSuite.getPage(GlobalSearchSuite.PAGE_SIZE,
						RetrievalDirection.FIRST_PAGE, globalSearchProvider);
				TestLog.info("retrievePage : FIRST_PAGE called");
				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);

				retrievalConfig.setSize(GlobalSearchSuite.PAGE_SIZE);

				globalSearchProvider.retrievePage(retrievalConfig);

				TestLog.info("retrievePage : NEXT_PAGE called");
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException : while retrive previous page   "
								+ e.getMessageId());
				exceptionRaised = true;
				stall(0);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
	}

}
