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
 *  File Name               :  GlobalSearch21.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * 
 * <strong>TestCase title: Start global search, retrieve PREVIOUS_PAGE </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters , sort type sort order and
 * gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 * <li>once onGlobalSearchRetrieval call back received. <br>
 * get global search list and retrievePREVIOUS_PAGE , we should get
 * onGlobalSearchError stating status as SearchStatus.RETRIEVAL_FAILED.</li>
 *<li>while retrieving Previous page we received onGlobalSearchError call back
 * stating status as SearchStatus.RETRIEVAL_FAILED then passs the test case</li>
 *<li>if any onGlobalSearchError while starting search</li>
 *</ol>
 * </p>
 * 
 * */
public class Mrdvr_039_PlannerForPreivousPage extends TestCase implements GlobalSearchListener {

	
	private GlobalSearchProvider gsProvider = null;


	private boolean status = false;

	private boolean retrieveInitiated = false;

	private boolean retrivalSucess;

	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();


	private int totalResultCount;


	private GlobalSearchResultList gsResult;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_039_PlannerForPreivousPage :: Block: init() started");
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			/**
			 * get globlaSearchProvider from helper class method by passing sort
			 * type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(null,
				SortCriteria.SORT_ORDER_ASCENDING,
				SortCriteria.SORT_TYPE_TITLE, this,
				Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);

		try {
			/**
			 * start search on global search provider
			 * */
			gsProvider.startSearch();
			
			status = true;
		} catch (GlobalSearchException e) {
			TestLog
					.info("Global Exception In TestCase: Mrdvr_039_PlannerForPreivousPage :: Block: init()");
		}
		if (status) {
			/**
			 * if no exception raised then wait for onGlobalSearchStart call
			 * back
			 * */
		
			TestLog.info("wait for 2*60*1000 millisecond");
			stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
		}
		}
		else
		{
			TestLog
			.info("TestCase: Mrdvr_039_PlannerForPreivousPage :: Block: init()Device discovery fail");
		
		}	
		TestLog
				.info("TestCase: Mrdvr_039_PlannerForPreivousPage :: Block: init() Ended");
		
		return status;
	}

	public void execute() {

		TestLog.debug("Execute started");
		if (retrivalSucess) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase FAIL  : retrival not failed ");
			setResult(FAIL);
		}

		try {
			/**
			 *  dispose search session 
			 * **/
			gsProvider.dispose();
			stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.debug("Execute ended");
	}

	public void unInit() {

		gsProvider = null;

		gsaHelperClass = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback " + status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.debug("onGlobalSearchError : callback " + status);

		

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback " + status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback " + status);
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		if (status == SearchStatus.RETRIEVAL_SUCCESS) {
			
			
			try {

				gsResult = globalSearchProvider.getSearchResultList();
				MrdvrGsaSuite.printGlobalSearchResultList(gsResult);
				TestLog.info("search result size " + gsResult.size());

				if (gsResult.size() == 0) {
					retrivalSucess = true;
					stall(MrdvrGsaSuite.CLEAR_WAITING);
				}

			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException : while retrive next page ");
				e.printStackTrace();
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive next page "
						+ e.getMessageId());
				e.printStackTrace();
			}
			
		}
		
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.debug("onGlobalSearchStart : callback");
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		
		if (status == SearchStatus.COMPLETED && (retrieveInitiated == false)) {
			/** Retrieve previous page. */

			try {
				/**
				 * get result count
				 * */

				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.PREVIOUS_PAGE);

				TestLog
						.info(" Mrdvr_039_PlannerForPreivousPage :Retrive sucess ?? "
								+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  while getting result count "
								+ e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback " + status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
	}

}
