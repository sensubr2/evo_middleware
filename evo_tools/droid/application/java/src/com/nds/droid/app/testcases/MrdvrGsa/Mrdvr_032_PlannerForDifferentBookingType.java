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
 * 	File Name  				: Mrdvr_032_PlannerForDifferentBookingType.java             
 * 	Author  				: SunilH                 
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
 * <strong>TestCase title: Start global search for Different Booking Type 
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>get DVRFilters from helper method by passing booking type</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters ,  sort type sort order
 * and gloablsearchListener.</li>
 * <li>start search on global searchProvider wait for onGlobalSearchStart call
 * back</li>
 * <li>check search complete notification, once onGlobalSearchStart call back
 * received. <br>
 * get result count and retrieve First page and wait for onGlobalSearchRetrieval
 * call back</li>
 *<li>if onGlobalSearchRetrieval received get global search result from
 * globlasearchProvider.</li>
 *<li>if global search result list is not zero , check all events are complete
 * recorded and series or not</li>
 *<li>if all events are complete recorded and series then pass the test case
 * else fail the test case</li>
 *<li>if any onGlobalSearchError while starting search or retrieving page fail
 * the test case.</li>
 *</ol>
 * </p>
 * 
 * */
public class Mrdvr_032_PlannerForDifferentBookingType  extends TestCase implements
		GlobalSearchListener {



	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private boolean isTestCasePass;
	private int bookingType;
	private TestCaseParam tcp;
	private String sequenceName;
	private Mrdvr_GSAHelperClass gsaHelperClass;
	private DVRFilter[] dvrFilters;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: init() started "+sequenceId);

		/**
		 * booking type read from Mrdvr_032_PlannerForDiffrentBookingType.xml
		 * */
		bookingType = ParameterExtractor.getIntParamValue(param, "bookingType");
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: init() bookingType "
						+ bookingType);

		gsaHelperClass = new Mrdvr_GSAHelperClass();

		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			gsaHelperClass = new Mrdvr_GSAHelperClass();
			/**
			 * 
			 * create array of DVRFilter
			 * */
			dvrFilters = new DVRFilter[1];
			dvrFilters[0] = gsaHelperClass.getGSDVRFilter(bookingType,
					Mrdvr_GSAHelperClass.LONG_INVALID, Mrdvr_GSAHelperClass.INVALID);
			/**
			 * get globlaSearchProvider from helper class method by passing
			 * DVRFilter ,sort type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, Mrdvr_GSAHelperClass.INVALID);
			if (gsProvider != null) {
				try {
					/**
					 * start search on global search provider
					 * */
					gsProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :GlobalSearchException while starting search "
									+ e.getMessageId());
				}

			} else {
				TestLog.info("Globlal search Provider null");
			}

		
			if (status) {
				/**
				 * if no exception raised then wait for onGlobalSearchStart call
				 * back
				 * */
				TestLog.info("wait for 2*60*1000 millisecond");
				stall(MrdvrGsaSuite.WAITING_TIME_FOR_GS);
			}
		} else {

		}
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: init() Ended");

		return status;

	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			/**
			 * 
			 * dispose search session 
			 * **/
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: unInit() Started");


		gsResultList=null;
		gsProvider=null;	
		gsaHelperClass=null;
		
		

		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: unInit() Ended");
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
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: onGlobalSearchExpand() started");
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

		/**
		 *print search status
		 * 
		 **/
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		isTestCasePass = gsaHelperClass.checkForBookingType(
				globalSearchProvider, dvrFilters);
		stall(MrdvrGsaSuite.CLEAR_WAITING);
		TestLog
				.info("Mrdvr_032_PlannerForDiffrentBookingType onGlobalSearchRetrieval() isTestCasePass ??"
						+ isTestCasePass);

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
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: onGlobalSearchStart() started");
		/**
		 *print search status
		 * 
		 **/
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if (((status == SearchStatus.COMPLETED))&& (retrieveInitiated == false)) {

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
						.info(" Mrdvr_022_PlannerForPartialSeriesRecodedContent :Retrive sucess ?? "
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
		TestLog
				.info("TestCase: Mrdvr_032_PlannerForDiffrentBookingType :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}
