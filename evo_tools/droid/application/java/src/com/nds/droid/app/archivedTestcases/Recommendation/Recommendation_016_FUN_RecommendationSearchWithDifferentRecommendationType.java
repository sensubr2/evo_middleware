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
 * 	 File Name			:	Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;

/**
 * <strong>Start recommendation search with Different Recommendation Type </strong>
 * */

public class Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType
		extends TestCase implements GlobalSearchListener {

	GlobalSearchManager gsManager = null;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private RecommendationFilterParam recsFilterParamOne;
	private boolean status;
	private boolean retrievalSucess;
	private GlobalSearchResultList gsResultList;
	private boolean isTestCasePass;
	private int recommendationType;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {

		gsManager = GlobalSearchManager.getInstance();

		gsFilter = RecommendationHelperClass.getGSFilter(SourceType.VOD,
				SearchFilter.SEARCH_TYPE_RECOMMENDATION);

		TestLog

				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init() started");

		recommendationType = ParameterExtractor.getIntParamValue(param,
				"recommendationType");

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init() recommendationType "
						+ recommendationType);

		


		recsFilterParamOne = RecommendationHelperClass.getRFParam(1,
				recommendationType);

		ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[1];
		exFilterParam[0] = recsFilterParamOne;
		
		
		// Set the recommendation filter with Global search filter
		gsFilter.setExtendedFilterParam(exFilterParam);

		gsProvider = RecommendationHelperClass.getGSProvider(gsFilter, this);
		try {
			// start the search for fetching the recommendation content
			gsProvider.startSearch();
			stall(RecommendationHelperClass.GS_WAITING_TIME);
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init(): wait for 2 min");

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init() IllegalArgumentException ");
		} catch (Exception e) {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init() : General Exception ");
		}

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :init() end. status is "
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
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: execute() : start");

		
		try {
			gsProvider.dispose();
			stall(RecommendationHelperClass.GS_DISPOSE_WAITING_TIME);
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: execute() :GloblasearchException while dispose ");
			isTestCasePass=false;
		}

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: execute() : end");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: Uninit() : end");

		if (isTestCasePass) {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: execute() : Tese Fail ");
			setResult(FAIL);
		}

		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		recsFilterParamOne = null;

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType: Uninit() : end");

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
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval() started");

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval(): GloblaSearchException whilr getting result ");
			stall(RecommendationHelperClass.CLEAR_TIMER);
		}

		if (gsResultList != null) {

			if (gsResultList.size() > 0) {
				RecommendationHelperClass
						.printGlobalSearchResultList(gsResultList);

				for (int i = 0; i < gsResultList.size(); i++) {
					SearchResultItem gsResultsOne = (SearchResultItem) gsResultList
							.elementAt(i);
					Content content = gsResultsOne.getContent();
					TestLog.info("Content Type " + content.getSource());
					if (content.getSource() == ContentSourceType.TYPE_VOD) {
						TestLog
								.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval(): content type is VOD ");
						isTestCasePass = true;
						stall(RecommendationHelperClass.CLEAR_TIMER);
					} else {
						TestLog
								.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval(): content type is not VOD ");
						isTestCasePass = false;
						break;
					}
				}

			} else {
				TestLog
						.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval(): GS Result list is null ");
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		} else {
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchRetrieval(): GS Result list is null ");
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
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchStart() started. Search  status is ?? "
						+ status);

		if (status == SearchStatus.COMPLETED) {

			retrievalSucess = RecommendationHelperClass.getPage(RecommendationHelperClass.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog
					.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchStart() retrievalSucess "
							+ retrievalSucess);

			if (retrievalSucess) {
				stall(RecommendationHelperClass.GS_WAITING_TIME);
			} else {
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		}

		TestLog
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchStart() end");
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
				.info("Recommendation_016_FUN_RecommendationSearchWithDifferentRecommendationType :onGlobalSearchStop()");
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}

}
