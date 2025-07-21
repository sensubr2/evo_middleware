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
 *  File Name               :  GlobalSearch24.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.core.content.Content;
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
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.Event;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVManager;



/***************************************************************************************************
 * 1) Set following filters:																	   *		
 * 		SourceType ,SearchField , SearchLanguage , SearchString , TimeLimt , MaxResults			   *	
 * 2) start auto search to search from source SourceType.VOD     								   *	
 * 3) wait for search completed notification .													   *			
 * 4) check for search complete notification received 											   *	
 * 5) retrieve  results ,from the list of suggestion pick 1 auto completed result and start the GS *	
 *    																							   *	
 * 												                                                   *	  
 ***************************************************************************************************/

public class GlobalSearch24 extends TestCase implements
		AutoCompleteSearchListener, GlobalSearchListener {

	AutoCompleteSearchFilter acsFilter = null;
	AutoCompleteSearchProvider acsProvider = null;
	GlobalSearchManager gsManager = null;
	AutoCompleteSearchResultList acsResultList = null;
	AutoCompleteSearchResultItem acsResult;
	private String searchLanguage;
	private int timeLimitForACS;
	private int maxResults;
	private TestCaseParam tcp;
	private String searchStringForACS;
	private boolean status;
	private int timeLimitForGS;
	private int source;
	private int searchField;
	private int maxEventNumber;
	private GlobalSearchFilter gsFilter;
	private int sortOrder;
	private int sortType;
	private SortCriteria sortCriteria;
	private String searchStringForGS;
	private GlobalSearchProvider gsProvider;
	private boolean retrieveInitiated;
	private GlobalSearchResultList gsResult;
	private boolean resultGotForGS;

	private SearchResultItem gsResultsOne;
	private boolean globalSearchIntiated;
	private Content content;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("[GlobalSearch24] Init Started");
			tcp = param;
					gsManager = GlobalSearchManager.getInstance();
			searchLanguage = ParameterExtractor.getStringParamValue(tcp,
					"searchLanguage");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchFieldForACS");
			source = ParameterExtractor.getIntParamValue(tcp, "sourceForACS");
			timeLimitForACS = ParameterExtractor.getIntParamValue(tcp,
					"timeLimitForACS");
			maxResults = ParameterExtractor.getIntParamValue(tcp, "maxResults");
			// auto complete search filter object
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();

			acsFilter.setTimeLimit(timeLimitForACS);
			acsFilter.setMaxResults(maxResults);
			acsFilter.setSearchField(searchField);
			acsFilter.setSearchLanguage(searchLanguage);
			acsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);

			// global search filter object
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			timeLimitForGS = ParameterExtractor.getIntParamValue(tcp,
					"timeLimitForGS");
			source = ParameterExtractor.getIntParamValue(tcp, "sourceForGS");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchFieldForGS");

			maxEventNumber = ParameterExtractor.getIntParamValue(tcp,
					"maxEventNumber");
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			gsFilter.setMaxResults(maxEventNumber);
			gsFilter.setSearchLanguage(searchLanguage);
			gsFilter.setSearchField(searchField);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setTimeLimit(timeLimitForGS);

			/* Sort Filter. */
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);

			TestLog.info("[GlobalSearch24] Init Ended: timeLimit: "
					+ timeLimitForACS + " maxResults: " + maxResults
					+ " searchField: " + searchField
					+ " searchLanguageForACS: " + searchLanguage + " source: "
					+ source + " searchString: " + searchStringForACS);

			TestLog.info("[GlobalSearch24] Init Ended: timeLimitForGS: "
					+ timeLimitForGS + " maxEventNumber: " + maxEventNumber
					+ " searchFieldForGS: " + searchField
					+ " searchLanguageForGS: " + searchLanguage
					+ " sourceForGS: " + source);

			status = true;
		} catch (Exception e) {
			TestLog
					.info("[GlobalSearch24] Exception in init(): "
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
				acsProvider.startSearch(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException raised:while starting search"
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status)
			stall(50000);

		return status;
	}

	public void execute() {
		TestLog.info("[GlobalSearch24] Execute Started");

		if (globalSearchIntiated) {
			if (retrieveInitiated) {

				if (resultGotForGS) {
					setResult(PASS);
					TestLog.info("TestCase Pass:");
				} else {
					setResult(FAIL);
					TestLog.info("TestCase Fail:");
				}

			} else {
				TestLog
						.debug("Global search started retrive page  not success");
			}

		} else {
			TestLog.debug("Global Search Not intiated : search fail ");
		}
		/* Dispose the session as its no more in use. */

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
		TestLog.info("Uninit start start");
		acsFilter = null;
		acsProvider = null;
		gsManager = null;
		gsProvider = null;
		gsResult = null;
		gsResultsOne = null;
		searchLanguage = null;
		searchField = -1;
		timeLimitForACS = -1;
		source = -1;
		maxResults = -1;
		tcp = null;
		searchStringForACS = null;
		TestLog.info("unInit ends");
	}

	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status) {
		TestLog.info("Search Destroyed --- " + status);

	}

	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {

		TestLog.info("TestCase FAIL:Search  Error");
		TestLog.info("Search  Error status " + status);
        GlobalSearchSuite.printGlobalSearchErroStatus(status);
	}

	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("SEARCH COMPLETED");

		try {
			acsResultList = autoCompleteProvider.getSearchResultList();
			if (acsResultList != null) {
				if (acsResultList.size() > 0) {

					TestLog.info("Auto complete search result size "+acsResultList.size());
					AutoCompleteSearchResultItem searchOne = (AutoCompleteSearchResultItem) acsResultList
							.elementAt(0);
					searchStringForGS = searchOne.getAutoCompletedString();
					TestLog.info("searchStringForGS " + searchStringForGS);
					gsFilter.setSearchString(searchStringForGS);
					/* get global search provider */
					gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
							sortCriteria, this);
					gsProvider.startSearch();
					stall(500000);
				}else
				{
					TestLog.info("Auto complete search result is zero");
				}
			}

		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : NO results found"
					+ e.getMessageId());

		}
	}

	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status) {
		TestLog.info("TestCase FAIL:Search  Stop");

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback");
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			TestLog.debug("results got ");
			resultGotForGS = true;
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : while getting results"
					+ e.getMessageId());
		}

		if (resultGotForGS == true) {
			if (gsResult != null) {
				if (gsResult.size() > 0) {
					while (gsResult.hasMoreElements()) {
						gsResultsOne = (SearchResultItem) gsResult.next();
						TestLog.debug("CurrentIndex: "
								+ gsResult.getCurrentIndex());
						GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);
						content = gsResultsOne.getContent();
						Event event = (Event) content;
						String name = event.getEventName();

						TestLog.debug("Name of event " + name);

						if (name.equals(searchStringForGS)) {
							resultGotForGS = true;
							TestLog.debug("Results Got");
						} else {
							resultGotForGS = false;
							TestLog.debug("Results Not Got of same source");
							break;
						}
					}
				} else {
					TestLog
							.debug("results not found : size is less then zero  ");
				}
			} else {
				TestLog.debug("Gs result is null ");
			}
		} else {
			TestLog.debug("getSearchResultList() failed   ");

		}
		/* Got the retrieve success notification. Stop the timer. */
		stall(0);

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		/* Update searchStarted variable to true. */
		globalSearchIntiated = true;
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
		TestLog.debug("onGlobalSearchStop : callback");
	}

}
