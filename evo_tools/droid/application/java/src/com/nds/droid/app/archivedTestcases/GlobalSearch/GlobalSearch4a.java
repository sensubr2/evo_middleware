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
 *  File Name               :  GlobalSearch4a.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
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
import com.nds.epg.si.event.DVBEvent;


import com.nds.epg.xtvsi.XTVEvent;

/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.RECORDED and search fields TITLE .             *
 *        i.e  Start Global Search with search fields as titles and get the search results.               *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  source type what we have passed to filter                                            *
 *     else pass test case.                                                                               *   
 * 7) if source is  matching then test case is pass.	                                                  *                                                                                  *
 *                                                                                                        *
 * ********************************************************************************************************/


public class GlobalSearch4a extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean recordedResult;

	private SearchResultItem gsResultsOne;

	private int sourceOfResults;

	private boolean status = false;

	private boolean retrieveInitiated = false;

	private String language;

	private boolean resultGot;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("Init started");
			tcp = param;

			searchString = GlobalSearchSuite.GS_FIRST_SEARCH_STRING;

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			language = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setSearchLanguage(GSAContantsforTestcases.LANGUAGE_ENGLISH);
			gsFilter.setSearchField(GSAContantsforTestcases.SEARCH_FIELD_TITLE);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_RECORDED);
			gsFilter.setSearchString(GlobalSearchSuite.GS_FIRST_SEARCH_STRING_RECORDED);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);

			/* Sort Filter. */
			sortCriteria = new SortCriteria();

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;

			TestLog.info("[GLobasearch4a] Init Ended: timeLimit: "
					+ GlobalSearchSuite.GS_TIME_LIMIT + " maxResults: "
					+ GlobalSearchSuite.GS_MAX_RESULTS + " searchField: "
					+ searchField + " searchLanguage: " + " source: " + source
					+ " searchString: " + searchString);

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
		if (resultGot) {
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
		TestLog.info("onGlobalSearchError : callback " + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {

			showMessage("GS results size " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());
				GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);
				Content content = gsResultsOne.getContent();
				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					TestLog.info(" ContentSourceType.TYPE_BROADCAST "
							+ ContentSourceType.TYPE_BROADCAST);
					DVBEvent dvbEvent = (DVBEvent) content;
					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());

					String dvbEventName = dvbEvent.getEventName();
					if (dvbEventName.equals(searchString)) {
						resultGot = true;
						TestLog.info("TestCAse PASS");
					} else {
						setResult(FAIL);
						TestLog.info("TestCAse FAIL");
						break;
					}

					break;

				case ContentSourceType.TYPE_RECORDED:
					TestLog.info(" ContentSourceType.TYPE_RECORDED "
							+ ContentSourceType.TYPE_RECORDED);
					XTVEvent xtvEvent = (XTVEvent) content;
					showMessage("Name: " + xtvEvent.getName());
					
					
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					String xtvEventName = xtvEvent.getName();
					

					sourceOfResults = gsResultsOne.getContent().getSource();
					TestLog.info("sourceOfResults: " + sourceOfResults);
					TestLog.info("source: " + source);

					boolean stringEqual = GlobalSearchSuite
							.compareSearchString(searchString, xtvEventName);

					boolean sourceEqual = GlobalSearchSuite.compareSourceType(
							sourceOfResults, source);

					TestLog.info(" stringEqual " + stringEqual
							+ " sourceEqual " + sourceEqual);

					if (sourceEqual && (sourceEqual || stringEqual)) {
						resultGot = true;
						TestLog.debug(" result got  ");
					} else {
						recordedResult = false;
						break;
					}
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			}
		}
		/* Got the retrieve success notification. Stop the timer. */
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info("onGlobalSearchStart : callback "+status);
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
		TestLog.info("onGlobalSearchStop : callback");
	}

}
