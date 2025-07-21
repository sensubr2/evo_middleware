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
 * 	File Name  				: PlannerForDisalyGSResultInforamtion.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;


public class Mrdvr_036_PlannerForDisalyGSResultInforamtion extends TestCase implements
		GlobalSearchListener {




	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;

	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass;
	private int eventStatus;
	private int bookingType;
	private DVRFilter[] dvrFilters;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_022_PlannerForPartialRecodedContent :: Block: init() started");
		gsaHelperClass = new Mrdvr_GSAHelperClass();

		if (!MrdvrGsaSuite.deviceDiscoveryFailed) {
			gsaHelperClass = new Mrdvr_GSAHelperClass();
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
			 * get GlobalSearchProvider from Mrdvr_GSAHelperClass.
			 * */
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
							.info("TestCase: Mrdvr_022_PlannerForPartialRecodedContent :GlobalSearchException while starting search "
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

		}
		TestLog
				.info("TestCase: Mrdvr_022_PlannerForPartialRecodedContent :: Block: init() Ended");

		return status;

	}

	public void execute() {
		TestLog
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: execute() Started");

		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("Test case pass");
		} else {
			setResult(FAIL);
			TestLog.info("Test case fail");
		}

		try {
			gsProvider.dispose();
			stall(MrdvrGsaSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: unInit() Started");

		
		
		gsResultList=null;
		
		
		TestLog
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: unInit() Ended");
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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchClose() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchError() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchExpand() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchRetrieval() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			if (gsResultList.size() > 0) {
				TestLog.info("");
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				TestLog.info("Results Got");
				for (int i = 0; i < gsResultList.size(); i++) {
					gsResultsOne = (SearchResultItem) gsResultList.elementAt(i);

					Content content = gsResultsOne.getContent();
					TestLog.info("Content Type " + content.getSource());
					if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) content;

						try {
							if (RecordStatus.FULLY_RECORDED == xtvEvent
									.getEventRecordStatus()) {
								TestLog.info("Conttent type is fully recored");
							
								String serviceName=xtvEvent.getEventChannelName();
								int serviceNumber=xtvEvent.getEventChannelNumber();
								TestLog.info("Channel Name "+serviceName);
								TestLog.info("Channel Number "+serviceNumber);
								isTestCasePass = true;
							} else {
								TestLog.info("Content type is not  Fully recored");
								isTestCasePass = false;
								break;
							}
						} catch (BookingException e) {
							TestLog.info("BookingException : while getting record status");
						}
					} else {
						TestLog.info("Content type is not a reored");
						isTestCasePass = false;
						break;
					}
				}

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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchStart() started");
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

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			
			retrieveInitiated = gsaHelperClass
			.getPage(globalSearchProvider,RetrievalDirection.FIRST_PAGE);
			
			TestLog.info(" Mrdvr_022_PlannerForPartialSeriesRecodedContent :Retrive sucess ?? "+retrieveInitiated);
			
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
				.info("TestCase: PlannerForDisalyGSResultInforamtion :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);

	}

}

