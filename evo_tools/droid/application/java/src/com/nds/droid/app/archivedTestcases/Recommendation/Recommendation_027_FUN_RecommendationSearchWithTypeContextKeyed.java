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
 * 	 File Name			:	Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.si.event.IDVBGenre;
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
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;

/**
 * <strong>Start recommendation search with Type Context Keyed </strong>
 * 
 * */

public class Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed extends TestCase implements GlobalSearchListener{

	
	GlobalSearchManager gsManager=null;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private RecommendationFilterParam recsFilterParam;
	private boolean status;
	private boolean retrievalSucess;
	private GlobalSearchResultList gsResultList;
	private boolean isTestCasePass;
	private EventCategory evtCategory;
	private int sourceType;
	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String, com.nds.droid.framework.testapp.TestCaseParam)
	 */
	
	public boolean init(String sequenceId, TestCaseParam param) {

		System.out.println("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init() started");

		gsManager = GlobalSearchManager.getInstance();

		
		sourceType = ParameterExtractor.getIntParamValue(param, "sourceType");

		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init(): source Type "
						+ sourceType);

		gsFilter = RecommendationHelperClass.getGSFilter(sourceType,
				SearchFilter.SEARCH_TYPE_RECOMMENDATION);
		
		System.out
				.println("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed.init() - TIMEOUT " + gsFilter.getTimeLimit());

		
		/**
		 *Time window to base recommended content on.
		 *This only applies to content of source “ltv”.
	     * */
		if (sourceType == SourceType.BROADCAST) {
			gsFilter.setStartTime(1);
			gsFilter.setEndTime(2);
		}
		
		/**
		 * content keyed
		 * */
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
		
		System.out.println("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed.init() - TIMEOUT2 " + gsFilter.getTimeLimit());
		
		gsProvider = RecommendationHelperClass.getGSProvider(gsFilter, this);
		
		System.out.println("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed.init() - TIMEOUT3 " + gsFilter.getTimeLimit());
		
		try {
			// start the search for fetching the recommendation content
			gsProvider.startSearch();
			stall(RecommendationHelperClass.GS_WAITING_TIME);
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init(): wait for 2 min");

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init() IllegalArgumentException ");
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init() : GlobalSearchException "+e.getMessageId());
		}

		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :init() end. status is "
						+ status);
		return status;
	}

	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {

		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: execute() : start");


		
		 

		try {
			
			System.out.println("dispose search session ");
			gsProvider.dispose();
			stall(RecommendationHelperClass.GS_DISPOSE_WAITING_TIME);
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: execute() :GloblasearchException while dispose ");
		         isTestCasePass=false;
		}
		
		
		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: execute() : end");

	}
	
	/* (non-Javadoc)
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	
	public void unInit() {
		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: Uninit() : end");

		
		if (isTestCasePass) {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: execute() : Tese Fail ");
			setResult(FAIL);
		}
		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		recsFilterParam=null;

		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed: Uninit() : end");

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
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval() started");
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval(): GloblaSearchException whilr getting result "
							+ e.getMessageId());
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
					if (content.getSource() == ContentSourceType.TYPE_VOD) {
						TestLog
						.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval(): content type is TYPE_VOD ");
						isTestCasePass = true;
						stall(RecommendationHelperClass.CLEAR_TIMER);
					} else {
						TestLog
						.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval(): content type is not TYPE_VOD ");
						isTestCasePass = false;
						break;
					}
				}
				
			} else {
				TestLog
						.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval(): GS Result list is null ");
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		} else {
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchRetrieval(): GS Result list is null ");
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
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchStart() started. Search  status is ?? "
						+ status);

		if (status == SearchStatus.COMPLETED) {

			retrievalSucess = RecommendationHelperClass.getPage(RecommendationHelperClass.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog
					.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchStart() retrievalSucess "
							+ retrievalSucess);

			if (retrievalSucess) {
				stall(RecommendationHelperClass.GS_WAITING_TIME);
			} else {
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		}

		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchStart() end");
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_027_FUN_RecommendationSearchWithTypeContextKeyed :onGlobalSearchStop()");
	}

}
