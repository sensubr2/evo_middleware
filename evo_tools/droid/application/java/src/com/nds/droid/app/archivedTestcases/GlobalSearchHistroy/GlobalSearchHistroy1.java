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
 *  Task/Module Name   		:  GlobalSearchHistroy1
 *  File Name               :  GlobalSearchHistroy1.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearchHistroy;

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
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchHistoryItem;
import com.nds.epg.globalsearch.SearchHistoryList;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;

/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source ALL.                                                      *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification, save recent search query.                                   *
 * 5) get search histroy list .                                                                           *                       
 * 6) if results list is more than 0, pass the test case                                                  *   
 * 	                                                                                                      *                                                                                  
 *                                                                                                        *
 * ********************************************************************************************************/

public class GlobalSearchHistroy1 extends TestCase implements
		GlobalSearchListener {
	GlobalSearchManager gsManager = null;

	SearchHistoryList searchHistoryList = null;

	SearchHistoryItem searchHistroy = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchFilter gsFilter = null;

	GlobalSearchResultList gsReslts = null;

	SortCriteria sortCriteria = null;

	GlobalSearchResultList gsResult;

	private int searchField;

	private String languageCode;

	private int source;

	private String searchString;

	private int order;

	private int sortType;

	private long criteriaFlags;

	private TestCaseParam tcp;

	private boolean gotResults;

	private boolean histroySaved;

	private boolean historyListGot;

	private boolean status;

	private boolean historySaveInitiated;


	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchString = ParameterExtractor.getStringParamValue(tcp,
					"searchString");
			criteriaFlags = ParameterExtractor.getIntParamValue(tcp,
					"criteriaFlags");
			order = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			gsFilter.setSearchField(SearchFields.ALL_STRING_FIELDS);
			gsFilter.setSearchLanguage(languageCode);
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setSearchString(searchString);
			gsFilter.setMaxResults(GlobalSearchHistroySuite.GSH_MAX_RESULTS);
			gsFilter.setTimeLimit(GlobalSearchHistroySuite.GSH_TIME_LIMIT);
			//gsFilter.setCriteriaFlags(criteriaFlags);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			gsManager = GlobalSearchManager.getInstance();
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status == true) {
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
			stall(GlobalSearchHistroySuite.SEARCH_STALL_TIME);

		return status;
	}

	public void execute() {

		if (histroySaved) {

			try {
				searchHistoryList = gsManager.getSearchHistory();
				historyListGot = true;
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getting histroy"
						+ e.getMessageId());
				historyListGot = false;
			}
		} else {
			TestLog.debug("Histroy not saved");
		}

		if (historyListGot) {
			GlobalSearchHistroySuite.printSearchHistoryList(searchHistoryList);

			if (searchHistoryList.size() > 0) {
				TestLog.debug("We got search histroy");
				gotResults = true;
			} else {
				TestLog.debug("No  search histroy results got");
				gotResults = false;
			}
		} else {
			TestLog.debug("No  search histroy  results found");
		}
		if (gotResults) {
			setResult(PASS);
			TestLog.debug("TestCase PASS");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase FAIL");
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchHistroySuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : while disposing");
		}
	}

	public void unInit() {
		gsManager = null;
		searchHistroy = null;
		gsProvider = null;
		gsFilter = null;
		gsReslts = null;
		sortCriteria = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.debug("onGlobalSearchClose : callback");
		stall(0);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		GlobalSearchHistroySuite.printGloblaSearchStatus(status);
		stall(0);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand");

	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval");
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		GlobalSearchHistroySuite.printGloblaSearchStatus(status);
		TestLog.debug("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (historySaveInitiated == false)) {
			try {
				/*
				 * Search is success full and some results are also available.
				 * Hence save the query.
				 */
				globalSearchProvider.saveRecentSearchQuery();
				histroySaved = true;
				historySaveInitiated = true;
				stall(0);
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException: while saveing Recent Search Query"
								+ e.getMessageId());
			}
		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop");
		stall(0);

	}
}
