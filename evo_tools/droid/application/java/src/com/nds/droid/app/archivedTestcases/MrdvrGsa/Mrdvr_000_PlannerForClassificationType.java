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

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**
 * 
 * <strong>TestCase title: Start global search with different classification
 * type combination </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>create Array of DVR Filter by passing booking type , event status, and
 * classification using helper methods.</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing sort type sort order and gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result from
 * globlasearchProvider.</li>
 *<li>if global search result list is not zero pass test case.</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 * </ol>
 * </p>
 * 
 * */

public class Mrdvr_000_PlannerForClassificationType extends TestCase implements
		GlobalSearchListener {


	

	
	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();
	private long eventStatus;
	private int bookingType;
	private DVRFilter[] dvrFilters;
	private int classificationType;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() started");

		TestLog
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() MrdvrGsaSuite.deviceDiscoveryFailed "
						+ MrdvrGsaSuite.deviceDiscoveryFailed);
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {

			eventStatus = ParameterExtractor.getIntParamValue(param,
					"eventStatus");
			bookingType = ParameterExtractor.getIntParamValue(param,
					"bookingType");
			classificationType = ParameterExtractor.getIntParamValue(param,
					"classificationType");

			TestLog
					.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() bookingType "
							+ bookingType);

			TestLog
					.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() eventStatus "
							+ eventStatus);

			TestLog
					.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() classificationType "
							+ classificationType);
			gsaHelperClass = new Mrdvr_GSAHelperClass();

			/**
			 * 
			 * create array of DVRFilter
			 * */
			dvrFilters = new DVRFilter[1];

			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(bookingType,
					eventStatus, classificationType);

			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);

			if (gsProvider != null) {
				try {
					gsProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_000_PlannerForClassificationType :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				TestLog.info("Globlal search Provider null");
			}

			/**
			 *if no exception raised then wait for notification
			 * */

			if (status) {
				TestLog.info("wait for 2*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
					.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() device discovery fail");
		}
		TestLog
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			gsProvider.dispose();
			stall(60*1000);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: unInit() Started");

		
		
		gsResultList=null;
		gsProvider=null;
		gsaHelperClass=null;
		
		
		
		
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: unInit() Ended");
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
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchExpand() started");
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
				.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchRetrieval() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.info("After GsResult ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog.info("Gs Result is not null ");
			if (gsResultList.size() > 0) {
				TestLog.info("");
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
		
		
		
		
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchStart() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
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
		TestLog.info(" Mrdvr_000_PlannerForClassificationType :Retrive sucess ?? "+retrieveInitiated);
		if (((status == SearchStatus.COMPLETED )|| (status == SearchStatus.IN_PROGRESS) ) && (retrieveInitiated == false)) {
			
			try {
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info("TotalResults Fetched: " + totalResultCount);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			} catch (Exception e) {
				TestLog.debug("Exception: while getResultCount(): "
						+ e.getMessage());
			}
			TestLog.info("SEARCH COMPLETED 3 ");
			try {
				retrieveInitiated = gsaHelperClass
				.getPage(globalSearchProvider,RetrievalDirection.FIRST_PAGE);

				TestLog.info("SEARCH COMPLETED 4 ");
			} catch (Exception e) {
				TestLog.debug("Exception: while retrivePage(): "
						+ e.getMessage());
			}

			TestLog.info("SEARCH COMPLETED 2");
			TestLog
					.info(" Mrdvr_000_PlannerForClassificationType :Retrive sucess ?? after "
							+ retrieveInitiated);

			if (retrieveInitiated == true)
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
		TestLog.info("TestCase: Mrdvr_000_PlannerForClassificationType :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}
