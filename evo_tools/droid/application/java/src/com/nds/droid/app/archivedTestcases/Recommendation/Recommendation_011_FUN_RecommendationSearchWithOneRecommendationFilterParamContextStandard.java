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
 * 	 File Name			:	Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;


import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.si.event.IDVBGenre;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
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
 * <strong>Recommendation Search With One Recommendation Filter Param Context
 * Standard </strong>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get an instance of global search filter using API using Helper Class()</li>
 * <li>set source type as VOD and Search Filter as SEARCH_TYPE_RECOMMENDATION</li>
 * <li>Get an instance of recommendation RecommendationFilterParam
 * .getRecommendationFilterParam()</li>
 * <li>set panel id and recommendation type as
 * RecommendationFilterParam.CONTENT_CONTEXT_STANDARD_RECOMMENDATION <br>
 * to RecommendationFilterParam instance</li>
 * <li>Create an array of ExtendedFilterParam</li>
 * <li>add RecommendationFilterParam instance to array of ExtendedFilterParam</li>
 * <li>set ExtendedFilterParam to globalSearchfilter object using API <br>
 * gsFilter.setExtendedFilterParam(exFilterParam)</li>
 * <li>Get an instance of EventCategory using API
 * DVBEventCategory.getDVBEventCategory() by passing <br>
 * main category AS IDVBGenre.CATEGORY_MOVIE_DRAM, sub category
 * IDVBGenre.MOVIE_DRAMA_SUB_CATEGORY_DETECTIVE_THRILLER</li>
 * <li>set event category to gsFilter</li>
 * <li>get globals search provider by passing GlobalSearchFilter and
 * GlobalSearchListner</li>
 * <li>start search on globalsearchProvider wait for notification</li>
 * <li>we should get onGlobalSearchStart notification with search status as
 * COMPLETED</li>
 * <li>After getting Search Completed notification retrieve result using API <br>
 * globalSearchProvider.retrievePage(retrievalConfig) by passing retrievalConfig
 * </li>
 * <li>we should get onGlobalSearchRetrieval notification with status as
 * RETRIEVAL_SUCESS.</li>
 * <li>get result list from globalSearchProvider using API
 * globalSearchProvider.getSearchResultList()</li>
 * <li>if result list is greater than zero pass the test case else fails the
 * test case</li>
 * 
 * </ol>
 * 
 * */

public class Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard extends TestCase implements GlobalSearchListener{

	

	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private RecommendationFilterParam recsFilterParam;
	private boolean status;
	private boolean retrievalSucess;
	private GlobalSearchResultList gsResultList;
	private boolean isTestCasePass;
	private EventCategory evtCategory;
	

	
	/**
	 * 
	 * <strong>start Recommendation search wait for search complete notification </strong>
	 * 
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {

		System.out.println("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :init() started");


		gsFilter = RecommendationHelperClass.getGSFilter(SourceType.VOD,
				SearchFilter.SEARCH_TYPE_RECOMMENDATION);
		/**
		 * content keyed
		 * */
		recsFilterParam = RecommendationHelperClass.getRFParam(RecommendationHelperClass.PANEL_ID,
				RecommendationFilterParam.CONTENT_CONTEXT_STANDARD_RECOMMENDATION);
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
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :init(): wait for 2 min");

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :init() IllegalArgumentException ");
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :init() : GlobalSearchException "+e.getMessageId());
		}

		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :init() end. status is "
						+ status);
		return status;
	}

	
	/**
	 * <strong>dispose search session and wait  </strong>
	 * */
	public void execute() {

		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: execute() : start");

		try {
			
			TestLog.info("dispose search session ");
			gsProvider.dispose();
			stall(RecommendationHelperClass.GS_DISPOSE_WAITING_TIME);
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: execute() :GloblasearchException while dispose ");
		         isTestCasePass=false;
		}
		
		
		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: execute() : end");

	}
	
	/**
	 * <strong>Set the test cases result and 	de-initialize   used variable to null </strong>
	 * */
	public void unInit() {
		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: Uninit() : end");

		
		if (isTestCasePass) {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: execute() : Tese pass ");
			setResult(PASS);
		} else {

			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: execute() : Tese Fail ");
			setResult(FAIL);
		}
		gsFilter = null;
		gsProvider = null;
		gsResultList = null;
		recsFilterParam=null;

		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard: Uninit() : end");

	}


	/**
	 * <strong> notifies when  search session closed </strong>
	 * */
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}


	/**
	 * <strong> notifies when  search error  </strong>
	 * */
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		
		stall(RecommendationHelperClass.CLEAR_TIMER);
	}


	
	/**
	 * <strong> notifies when  search result expands   </strong>
	 * */
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		
	}


	/**
	 * <strong> notifies when  search  result  retrieval  success  </strong>
	 * */
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);

		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval() started");
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval(): GloblaSearchException whilr getting result "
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
						.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval(): content type is TYPE_VOD ");
						isTestCasePass = true;
						stall(RecommendationHelperClass.CLEAR_TIMER);
					} else {
						TestLog
						.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval(): content type is not TYPE_VOD ");
						isTestCasePass = false;
						break;
					}
				}
				
			} else {
				TestLog
						.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval(): GS Result list is null ");
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		} else {
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchRetrieval(): GS Result list is null ");
			stall(RecommendationHelperClass.CLEAR_TIMER);
		}		
		
		
		
	}

	/**
	 * <strong> notifies when  search  start   </strong>
	 * <h1>After getting search status SearchStatus.COMPLETED  retrieve   </h1>
	 * <li>After getting search status SearchStatus.COMPLETED     </li>
	 * 
	 * */	
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchStart() started. Search  status is ?? "
						+ status);

		if (status == SearchStatus.COMPLETED) {

			retrievalSucess = RecommendationHelperClass.getPage(RecommendationHelperClass.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog
					.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchStart() retrievalSucess "
							+ retrievalSucess);

			if (retrievalSucess) {
				stall(RecommendationHelperClass.GS_WAITING_TIME);
			} else {
				stall(RecommendationHelperClass.CLEAR_TIMER);
			}

		}

		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchStart() end");
	}


	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		RecommendationHelperClass.printGlobalSearchStatus(status);
		TestLog
				.info("Recommendation_011_FUN_RecommendationSearchWithOneRecommendationFilterParamContextStandard :onGlobalSearchStop()");
	}

}
