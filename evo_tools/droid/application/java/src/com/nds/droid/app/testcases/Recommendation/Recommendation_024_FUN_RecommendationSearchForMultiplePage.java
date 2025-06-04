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
 * 	 Project Name   	:	NDS EPG Engine DROID          
 * 	 Task/Module Name 	:	RECOMMENDATION
 * 	 File Name			:	Recommendation_024_FUN_RecommendationSearchForMultiplePage.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.core.si.event.IDVBGenre;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RecommendationFilterParam;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;

/**
 * <strong>Start recommendation search For Multiple Page </strong>
 * 
 * */

public class Recommendation_024_FUN_RecommendationSearchForMultiplePage extends
		TestCase implements GlobalSearchListener {

	GlobalSearchManager gsManager = null;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private RecommendationFilterParam recsFilterParam;
	private boolean status;
	private boolean retrievalSucess;
	private GlobalSearchResultList gsResultList;
	private boolean isTestCasePass;
	private EventCategory evtCategory;
	private int totolResultCount;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {

		System.out
				.println("Recommendation_024_FUN_RecommendationSearchForMultiplePage :init() started");

		gsManager = GlobalSearchManager.getInstance();

		gsFilter = RecommendationHelperClass.getGSFilter(SourceType.VOD,
				SearchFilter.SEARCH_TYPE_RECOMMENDATION);

		recsFilterParam = RecommendationHelperClass.getRFParam(RecommendationHelperClass.PANEL_ID,
				RecommendationFilterParam.CONTENT_CONTEXT_KEYED_RECOMMENDATION);

		ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[1];
		exFilterParam[0] = recsFilterParam;

		// Set the recommendation filter with Global search filter
		gsFilter.setExtendedFilterParam(exFilterParam);

		evtCategory = DVBEventCategory.getDVBEventCategory(
				IDVBGenre.CATEGORY_MOVIE_DRAM,
				IDVBGenre.MOVIE_DRAMA_SUB_CATEGORY_DETECTIVE_THRILLER);
		gsFilter.setCategory(evtCategory);

		gsProvider = RecommendationHelperClass.getGSProvider(gsFilter, this);

		try {
			// start the search for fetching the recommendation content
			gsProvider.startSearch();
			stall(RecommendationHelperClass.GS_WAITING_TIME);
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :init(): wait for 2 min");

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :init() IllegalArgumentException ");
		} catch (Exception e) {
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :init() : General Exception ");
		}

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :init() end. status is "
						+ status);
		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: execute() : start");

		

		try {

			TestLog
			.info("dispose search session ");
			gsProvider.dispose();
			stall(RecommendationHelperClass.GS_DISPOSE_WAITING_TIME);
		} catch (GlobalSearchException e) {
			isTestCasePass=false;
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: execute() :GloblasearchException while dispose ");
		}

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: execute() : end");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {
		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: unInit() : end");

		if (isTestCasePass) {
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: unInit() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: unInit() : Tese Fail ");
			setResult(FAIL);
		}
		
		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		recsFilterParam = null;

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage: Uninit() : end");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchClose(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchError(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);

		stall(RecommendationHelperClass.CLEAR_TIMER);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchExpand(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchRetrieval
	 * (com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchRetrieval() started");

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchRetrieval(): GloblaSearchException whilr getting result "
							+ e.getMessageId());

		}

		if (gsResultList != null) {

			if (gsResultList.size() > 0) {
				RecommendationHelperClass
						.printGlobalSearchResultList(gsResultList);
				totolResultCount = totolResultCount
						- RecommendationHelperClass.PAGE_SIZE;
				if (totolResultCount > 0) {
					retrievalSucess = RecommendationHelperClass.getPage(
							RecommendationHelperClass.PAGE_SIZE,
							RetrievalDirection.NEXT_PAGE, globalSearchProvider);
					TestLog
							.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() is retrievalSucess ? "
									+ retrievalSucess);
				} else {
					TestLog.info("no result to retreive");
					isTestCasePass = true;
					stall(RecommendationHelperClass.CLEAR_TIMER);
				}

			} else {
				TestLog
						.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchRetrieval(): GS Result list is null ");
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		} else {
			TestLog
					.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchRetrieval(): GS Result list is null ");
			stall(RecommendationHelperClass.CLEAR_TIMER);
		}

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStart(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() started. Search  status is ?? "
						+ status);

		if (status == SearchStatus.COMPLETED) {

			try {
				totolResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() totolResultCount ="
								+ totolResultCount);

				if (totolResultCount > 0) {
					retrievalSucess = RecommendationHelperClass
							.getPage(RecommendationHelperClass.PAGE_SIZE,
									RetrievalDirection.FIRST_PAGE,
									globalSearchProvider);
					TestLog
							.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() is retrievalSucess ? "
									+ retrievalSucess);
				} else {
					TestLog
							.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() totolResultCount is "
									+ totolResultCount);
					stall(RecommendationHelperClass.CLEAR_TIMER);
				}

			} catch (GlobalSearchException e) {
				TestLog
						.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart(): GlobalSearchException id is: "
								+ e.getMessageId());
				e.printStackTrace();
			}

			if (retrievalSucess) {
				stall(RecommendationHelperClass.GS_WAITING_TIME);
			} else {
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		}

		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStart() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.
	 * nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_024_FUN_RecommendationSearchForMultiplePage :onGlobalSearchStop()");
	}

}
