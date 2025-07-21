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
 * 	File Name  				: Mrdvr_040a_PlannerForThreshouldValue.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;


/**
 * 
 *  <strong>TestCase title: Start global search for complete recorded events </strong><br>
 *  
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not. </li>
 * <li>get DVRFilters from helper method by passing event status as EVENT_STATUS_RECORDED_MASK 
 *      and booking type as CONTENT_BOOKING_TYPE_FILTER_EXPLICIT   </li>
 * <li> if device discovery not failed get globlaSearchProvider from helper class method 
 *     by passing, DVRFilters , sort type sort order and gloablsearchListener.</li>
 * <li> start search on global searchProvider wait for onGlobalSearchStart call back </li>
 * <li> check search complete notification, once onGlobalSearchStart call back received. <br>
 *         get result count and retrieve First page and wait for onGlobalSearchRetrieval call back   </li>
 *<li> if onGlobalSearchRetrieval received  get global search result from globlasearchProvider.  </li>
 *<li> if global search result list is not zero , check all events are complete recorded or not  </li>
 *<li> if all events are complete recorded then pass the test case else fail the test case</li>
 *<li> if any onGlobalSearchError while starting search or retrieving page fail the test case. </li>
 *</ol>
 * </p>
 *  
 * */
public class Mrdvr_040c_PlannerForThreshouldValue extends TestCase implements
		GlobalSearchListener {
	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass;
	private DVRFilter[] dvrFilters;
	private int threshouldLimit;
	private int pageSize;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: init() started");
		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			gsaHelperClass = new Mrdvr_GSAHelperClass();

			threshouldLimit = 5;/*ParameterExtractor.getIntParamValue(param,
					"threshouldLimit");*/

			TestLog
					.info("Mrdvr_040c_PlannerForThreshouldValue  threshouldLimit "
							+ threshouldLimit);

			pageSize = 15 ;//ParameterExtractor.getIntParamValue(param, "pageSize");

			TestLog.info("Mrdvr_040c_PlannerForThreshouldValue  pageSize "
					+ pageSize);

			/**
			 * 
			 * create array of DVRFilter
			 * */
			dvrFilters = new DVRFilter[1];

			dvrFilters[0] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);

			/**
			 * get globlaSearchProvider from helper class method by passing
			 * DVRFilter ,sort type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID,
					threshouldLimit);

			if (gsProvider != null) {
				try {
					/**
					 * start search on global search provider
					 * */
					gsProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				System.out.println("Globlal search Provider null");
			}

			if (status) {
				/**
				 *if no exception raised then wait for onGlobalSearchStart call
				 * back
				 * */
				System.out.println("wait for 2*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
					.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: init() device discovery fail");
		}
		TestLog
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: init() Ended");

		return status;

	}

	public void execute() {
		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			System.out.println("Test case pass");
		} else {
			setResult(FAIL);
			System.out.println("Test case fail");
		}

		try {
			/**
			 * dispose search session 
			 * */
			gsProvider.dispose();
			System.out.println("dispose called ");
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			System.out.println("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: execute() Ended");

	}

	public void unInit() {
		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: unInit() Started");

		
	
		gsResultList=null;
		gsProvider=null;
		gsResultsOne=null;
		gsaHelperClass=null;
	
		
		
		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: unInit() Ended");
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
		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchExpand() started");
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
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchRetrieval() started");

		/**
		 * print search status 
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			/**
			 * get search result list from  global search provider 
			 * */
			gsResultList = globalSearchProvider.getSearchResultList();
			System.out.println("After GsResult ");
		} catch (GlobalSearchException e) {
			System.out.println("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			System.out.println("Gs Result is not null ");
			if (gsResultList.size() > 0) {
				/**
				 * print search results 
				 * */
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				System.out.println("Results Got");
				for (int i = 0; i < gsResultList.size(); i++) {
					gsResultsOne = (SearchResultItem) gsResultList.elementAt(i);

					Content content = gsResultsOne.getContent();
					System.out.println("Content Type " + content.getSource());
					isTestCasePass = true;
					if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) content;

						try {
							int recordStatus = xtvEvent.getEventRecordStatus();
							if (RecordStatus.FULLY_RECORDED == recordStatus) {
								System.out.println("Conttent type is fully recored");
								isTestCasePass = true;
							} else {
								TestLog
										.info("Content type is not  Fully recored");
								isTestCasePass = false;
								break;
							}
						} catch (BookingException e) {
							TestLog
									.info("BookingException while getting Record status "
											+ e.getMessageId());
						}
					} else {
						System.out.println("Content type is not a reored");
						isTestCasePass = false;
						break;
					}
				}

			} else {
				System.out.println("Results list is zero ");
				isTestCasePass = false;
			}
		} else {
			System.out.println("GS result is null");
			isTestCasePass = false;
		}
		stall(0);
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
				.info("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchStart() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		if ((status == SearchStatus.COMPLETED) && (retrieveInitiated == false)) {

			System.out.println("SEARCH COMPLETED");
			try {

				/**
				 * get result count
				 * */

				totalResultCount = globalSearchProvider.getResultCount();
				System.out.println("TotalResults Fetched: " + totalResultCount);
				/**
				 * retrieve first page
				 * */

				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

				retrievalConfig.setSize(pageSize);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info("Mrdvr_GSAHelperClass : retrive sucess "
						+ retrieveInitiated);

				TestLog
						.info(" Mrdvr_040c_PlannerForThreshouldValue :Retrive sucess ?? "
								+ retrieveInitiated);

			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}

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
		System.out.println("TestCase: Mrdvr_040c_PlannerForThreshouldValue :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}
