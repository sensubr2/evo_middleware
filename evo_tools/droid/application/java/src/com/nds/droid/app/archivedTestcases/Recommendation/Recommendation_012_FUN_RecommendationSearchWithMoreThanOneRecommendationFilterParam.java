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
 * 	 File Name			:	Recommendation_0112_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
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
 * <strong>Start recommendation search with more than one recommendation  </strong>
 * 
 */

public class Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam extends TestCase implements GlobalSearchListener{

	
	GlobalSearchManager gsManager=null;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private RecommendationFilterParam recsFilterParamOne;
	private boolean status;
	private boolean retrievalSucess;
	private GlobalSearchResultList gsResultList;
	private boolean isTestCasePass;
	private RecommendationFilterParam recsFilterParamTwo;
	private RecommendationFilterParam recsFilterParamThree;
	private RecommendationFilterParam recsFilterParamFour;
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String, com.nds.droid.framework.testapp.TestCaseParam)
	 */
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :init() started");

		gsManager = GlobalSearchManager.getInstance();

		gsFilter = RecommendationHelperClass.getGSFilter(SourceType.PDL,
				SearchFilter.SEARCH_TYPE_RECOMMENDATION);

		recsFilterParamOne = RecommendationHelperClass
				.getRFParam(
						1,
						RecommendationFilterParam.CONTENT_CONTEXT_KEYED_RECOMMENDATION);

		recsFilterParamTwo = RecommendationHelperClass.getRFParam(RecommendationHelperClass.PANEL_ID,
				RecommendationFilterParam.CONTENT_CONTEXT_STANDARD_RECOMMENDATION);

		recsFilterParamThree = RecommendationHelperClass.getRFParam(RecommendationHelperClass.PANEL_ID,
				RecommendationFilterParam.CONTENT_PREFERENCE_KEYED_RECOMMENDATION);

		recsFilterParamFour = RecommendationHelperClass.getRFParam(RecommendationHelperClass.PANEL_ID,
				RecommendationFilterParam.CONTENT_PREFERENCE_STANDARD_RECOMMENDATION);

		ExtendedFilterParam[] exFilterParam = new ExtendedFilterParam[4];
		exFilterParam[0] = recsFilterParamOne;
		exFilterParam[1] = recsFilterParamTwo;
		exFilterParam[2] = recsFilterParamThree;
		exFilterParam[2] = recsFilterParamFour;		
		
		// Set the recommendation filter with Global search filter
		gsFilter.setExtendedFilterParam(exFilterParam);

		gsProvider = RecommendationHelperClass.getGSProvider(gsFilter, this);
		try {
			// start the search for fetching the recommendation content
			gsProvider.startSearch();
			stall(RecommendationHelperClass.GS_WAITING_TIME);
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :init(): wait for 2 min");

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :init() IllegalArgumentException ");
		} catch (Exception e) {
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :init() : General Exception ");
		}

		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :init() end. status is "
						+ status);
		return status;
	}

	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {

		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: execute() : start");


	
		
		try {
			gsProvider.dispose();
			stall(RecommendationHelperClass.GS_WAITING_TIME);
		} catch (GlobalSearchException e) {
			isTestCasePass=false;
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: execute() :GloblasearchException while dispose ");
		}
		 
		
		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: execute() : end");

	}
	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	
	public void unInit() {
		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: Uninit() : end");
		if (isTestCasePass) {
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: execute() : Tese Fail ");
			setResult(FAIL);
		}
		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		recsFilterParamOne = null;
		recsFilterParamTwo = null;
		recsFilterParamThree = null;
		recsFilterParamFour = null;
		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam: Uninit() : end");

	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchClose(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		stall(RecommendationHelperClass.CLEAR_TIMER);
		
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchError(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchExpand(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchRetrieval(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);

		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval() started");
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval(): GloblaSearchException whilr getting result ");
          stall(RecommendationHelperClass.CLEAR_TIMER);
		}

		if (gsResultList != null) {

			if (gsResultList.size() > 0) {
				RecommendationHelperClass
						.printGlobalSearchResultList(gsResultList);

				for (int i = 0; i < gsResultList.size(); i++) {
					SearchResultItem gsResultsOne = (SearchResultItem) gsResultList.elementAt(i);
					Content content = gsResultsOne.getContent();
					TestLog.info("Content Type " + content.getSource());
					if (content.getSource() == ContentSourceType.TYPE_PDL) {
						TestLog
						.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval(): content type is PDL ");
						isTestCasePass = true;
					} else {
						TestLog
						.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval(): content type is not PDL ");
						isTestCasePass = false;
						break;
					}
				}
				
			} else {
				TestLog
						.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval(): GS Result list is null ");
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		} else {
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchRetrieval(): GS Result list is null ");
			stall(RecommendationHelperClass.CLEAR_TIMER);
		}		
		
		
		
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStart(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchStart() started. Search  status is ?? "
						+ status);

		if (status == SearchStatus.COMPLETED) {

			retrievalSucess = RecommendationHelperClass.getPage(RecommendationHelperClass.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog
					.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchStart() retrievalSucess "
							+ retrievalSucess);

			if (retrievalSucess) {
				stall(RecommendationHelperClass.GS_WAITING_TIME);
			} else {
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		}

		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchStart() end");
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_012_FUN_RecommendationSearchWithMoreThanOneRecommendationFilterParam :onGlobalSearchStop()");
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}

}
