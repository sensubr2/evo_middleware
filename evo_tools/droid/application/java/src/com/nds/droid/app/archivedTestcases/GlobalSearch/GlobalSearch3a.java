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
 *  File Name               :  GlobalSearch3a.java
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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,audio language.*
 * 2) start global search to search from source SourceType.BROADCAST and filter audio language.           *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  source type what we have passed to filter                                            *
 *     else pass test case.                                                                               *   
 * 7) if both are matching then test case is pass.	                                                      *                                                                                  *
 * ********************************************************************************************************/
public class GlobalSearch3a extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	private String searchString;

	private int source;

	private String languageCode;

	private int searchField;

	private int sortType;

	private int order;

	private TestCaseParam tcp;

	private boolean broadcastResult;

	private SearchResultItem gsResultsOne;

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveStatus;

	private boolean retrieveInitiated;

	private String audioLang;

	private String regionId;

	private String subLang;

	private String countryOfProduction;

	private String broadcasterName;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchString = GlobalSearchSuite.SEARCH_STRING_FOR_BROADCAST;
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");

			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			order = ParameterExtractor.getIntParamValue(tcp, "order");

			gsFilter.setSearchField(searchField);
			gsFilter.setSearchLanguage(languageCode);
			gsFilter.setSource(source);
			gsFilter.setSearchString(searchString);
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);

			TestLog.debug("sequenceId " + sequenceId);

			if (sequenceId.equals("audiolanguage")) {
				audioLang = ParameterExtractor.getStringParamValue(tcp,
						"audioLang");
				TestLog.debug("audioLang " + audioLang);
				gsFilter.setAudioLanguage(audioLang);
			} else if (sequenceId.equals("regionId")) {
				regionId = ParameterExtractor.getStringParamValue(tcp,
						"regionId");
				TestLog.debug("regionId " + regionId);
				gsFilter.setRegionId(regionId);
			} else if (sequenceId.equals("subLang")) {
				subLang = ParameterExtractor
						.getStringParamValue(tcp, "subLang");
				TestLog.debug("subLang " + subLang);
				gsFilter.setSubtitleLanguage(subLang);
			} else if (sequenceId.equals("countryOfProduction")) {
				countryOfProduction = ParameterExtractor.getStringParamValue(
						tcp, "countryOfProduction");
				gsFilter.setCountryOfProduction(countryOfProduction);
				TestLog.debug("countryOfProduction " + countryOfProduction);
			} else if (sequenceId.equals("broadcasterName")) {
				broadcasterName = ParameterExtractor.getStringParamValue(tcp,
						"broadcasterName");
				TestLog.debug("broadcasterName " + broadcasterName);
				gsFilter.setCountryOfProduction(broadcasterName);
			}

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
			TestLog.info("[AutoCompleteSearch2] Init Ended: timeLimit: "
					+ GlobalSearchSuite.GS_TIME_LIMIT + " maxResults: "
					+ GlobalSearchSuite.GS_MAX_RESULTS + " searchField: "
					+ searchField + " searchLanguage: " + " source: " + source
					+ " searchString: " + searchString);
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}
		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {

				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		}

		TestLog.debug("init ended");
		return status;
	}

	public void execute() {

		TestLog.debug("Execute started");
		if (broadcastResult) {
			TestLog.debug("TestCase Pass:");
			setResult(PASS);
			stall(0);
		} else {
			TestLog.debug("TestCase FAIL");
			setResult(FAIL);
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.debug("Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback" + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback" + status);

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback" + status);
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : sucess" + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			broadcastResult = true;
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : while getting results: "
					+ e.getMessageId());
			broadcastResult = false;
		}
		if (broadcastResult) {
			while (gsResult.hasMoreElements()) {
				gsResultsOne = (SearchResultItem) gsResult.next();
				TestLog.debug("CurrentIndex: " + gsResult.getCurrentIndex());

				GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				if (source == sourceOfResults) {
					broadcastResult = true;
					TestLog.debug("Results Got");
				} else {
					broadcastResult = false;
					TestLog.debug("NO broudcast results");
					break;
				}
			}
		}
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated=true;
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
		TestLog.debug("onGlobalSearchStop : callback" + status);
		stall(0);
	}

}
