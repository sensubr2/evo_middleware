package com.nds.droid.app.testcases.GlobalSearch;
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
 *  File Name               :  GlobalSearch27n.java
 *  Author                  :  ABHOY G
 *
 **********************************************************************************/
import com.nds.core.content.Content;
import com.nds.core.epg.globalsearch.SearchResultItemImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;

/**********************************************************************************
 * <strong>Testcase Description: </strong>Testcase to start global search and
 * validate the result set retrieved.
 * 
 * <p>
 * <strong>Default Filters:</strong><br>
 * Source - SourceType.ALL <br>
 * CatalogueId - Suite Defined <br>
 * ClassificationId - Suite Defined <br>
 * RegionId - Suite Defined <br>
 * Sort - Type: TITLE & Order: ASCENDING <br>
 * </p>
 * 
 * <p>
 * Filter being tested: setLocator()
 * </p>
 * 
 * @author abhoyg
 * 
 **********************************************************************************/
public class GlobalSearch27n extends TestCase implements GlobalSearchListener {
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchManager gsManager;
	private GlobalSearchResultList gsResultList;
	private SearchResultItemImpl gsResultsOne;
	private RetrievalConfig retrievalConfig;
	private TestCaseParam tcp;
	private boolean isResultValid;
	private boolean status;
	private boolean retrieveInitiated;
	private int totalResultCount;
	private int onid;
	private int sid;
	private int tsid;
	private Locator svcLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;

			onid = ParameterExtractor.getIntParamValue(tcp, "onid");
			sid = ParameterExtractor.getIntParamValue(tcp, "sid");
			tsid = ParameterExtractor.getIntParamValue(tcp, "tsid");
			svcLocator = new DVBServiceLocatorImpl(Locator.LOCATOR_TYPE_DVB_SERVICE, sid, tsid, onid);
			Locator locatorArray[]= new Locator[1];
			locatorArray[0]=svcLocator;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSource(GlobalSearchSuite.source);
			gsFilter.setCatalogueId(GlobalSearchSuite.catalogueId);
			gsFilter.setClassificationId(GlobalSearchSuite.classificationId);
			gsFilter.setRegionId(GlobalSearchSuite.regionId);
			gsFilter.setLocators(locatorArray);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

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
		if (status) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException  raised: While search start "
						+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		}

		TestLog.info("init ended");
		return status;
	}

	public void execute() {
		TestLog.info("Execute started");
		if (isResultValid) {
			TestLog.info("TestCase Pass:");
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
		gsResultList = null;
		gsResultsOne = null;
		retrievalConfig = null;
		tcp = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback" + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback" + status);

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback" + status);
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : sucess" + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			GlobalSearchSuite.printGlobalSearchResultList(gsResultList);
			
			if (gsResultList.size() > 0) {
				while (gsResultList.hasMoreElements()) {
					gsResultsOne = (SearchResultItemImpl) gsResultList.next();
	
					Content content = gsResultsOne.getContent();
					Event event = (Event)content;
					EventLocator evtLoc = event.getEventLocator();
					DVBEventLocator dvbEvtLoc = (DVBEventLocator)evtLoc;
					ServiceLocator svcLoc;
					try {
						svcLoc = dvbEvtLoc.getServiceLocator();
						if (svcLoc.compareLocator(svcLocator)) {
							isResultValid = true;
							TestLog.info("Results Got");
						} else {
							isResultValid = false;
							TestLog.info("Unknown result");
							break;
						}
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException");
					}
					
				}
			} else {
				isResultValid = true;
			}
		}
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
			try {
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				retrievalConfig = new RetrievalConfig();
				retrievalConfig
						.setDirection(RetrievalDirection.FIRST_PAGE);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive page   "
						+ e.getMessageId());
			}

			if (retrieveInitiated == true)
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			else
				stall(0);
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback" + status);
		stall(0);
	}
}
