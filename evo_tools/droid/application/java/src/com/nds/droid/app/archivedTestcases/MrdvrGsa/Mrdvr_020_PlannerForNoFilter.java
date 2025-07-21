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
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrGsa    	  
 * 	File Name  				: Mrdvr_021_PlannerForCompleteRecodedContent.java             
 * 	Author  				: sunilh                 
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
 *  <strong>TestCase title: Start global search without DVR filter </strong><br>
 *  
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not. </li>
 * <li> if device discovery not failed get globlaSearchProvider from helper class method 
 *     by passing sort type sort order and gloablsearchListener.</li>
 * <li> start search on global searchProvider wait for onGlobalSearchStart call back </li>
 * <li> check search complete notification, once onGlobalSearchStart call back received. <br>
 *         get result count and retrieve First page and wait for onGlobalSearchRetrieval call back   </li>
 *<li> if onGlobalSearchRetrieval received  get global search result from globlasearchProvider.  </li>
 *<li> if global search result list is not zero pass test case.</li>
 *<li> if any onGlobalSearchError while starting search or retrieving page fail the test case. </li>
 * </ol>
 * </p>
 *  
 * */

public class Mrdvr_020_PlannerForNoFilter extends TestCase implements
		GlobalSearchListener {


	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: init() started");

		/**
		 * check weather device discovery failed or not.
		 * */
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			/**
			 * get globlaSearchProvider from helper class method   
			 * by passing sort type sort order and gloablsearchListener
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
						.info("Global Exception In TestCase: Mrdvr_020_PlannerForNoFilter :: Block: init()");
			}
			if (status) {
				TestLog.info("wait for 2*60*1000 millisecond");
				/**
				 * wait for onGlobalSearchStart call back 
				 * */
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		}
		else
		{
			TestLog
			.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: init()Device discovery fail");
		
		}	
		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: init() Ended");
		
		return status;
	}

	public void execute() {
		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			/**
			 * dispose search session 
			 * */
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: unInit() Started");

		
	
		gsResultList=null;
		gsaHelperClass=null;
		gsProvider=null;
		
		
		
		
		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: unInit() Ended");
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
		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchClose() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchError() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchExpand() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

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
		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchRetrieval() started");
		
		/**
		 * print search status 
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			/**
			 * get search result  from s global search provider 
			 * */
			gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.info("After GsResult ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog.info("Gs Result is not null ");
			if (gsResultList.size() > 0) {
				/**
				 * print search results 
				 * */
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				TestLog.info("Results Got");
				isTestCasePass = true;

			} else {
				TestLog.info("Results list is zero ");
				isTestCasePass = false;
			}
		} else {
			TestLog.info("GS result is null");
			isTestCasePass = false;
		}
		stall(MrdvrGsaSuite.CLEAR_WAITING);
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
		TestLog
				.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchStart() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if (status == SearchStatus.COMPLETED && (retrieveInitiated == false)) {
			TestLog.info("SEARCH COMPLETED ");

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
						globalSearchProvider, RetrievalDirection.FIRST_PAGE);
				TestLog
						.info(" Mrdvr_020_PlannerForNoFilter :Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}
			if (retrieveInitiated == true)
				/**
				 * wait for   onGlobalSearchRetrieval call back
				 * */
				stall(MrdvrGsaSuite.WAITING_TIME);
			else
				stall(MrdvrGsaSuite.CLEAR_WAITING);
		}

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
		TestLog.info("TestCase: Mrdvr_020_PlannerForNoFilter :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}
