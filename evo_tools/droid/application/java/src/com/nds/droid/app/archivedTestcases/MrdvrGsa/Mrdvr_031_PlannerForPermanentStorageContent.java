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
 * 	File Name  				: Mrdvr_031_PlannerForPermanentStorageContent.java             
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
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * 
 * <strong>TestCase title: Start global search for Permanent Storage Content
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>check weather device discovery failed or not.</li>
 * <li>get DVRFilters from helper method by passing event status as
 * EVENT_STATUS_RECORDED_MASK and booking type as
 * CONTENT_BOOKING_TYPE_FILTER_EXPLICIT</li>
 * <li>if device discovery not failed get globlaSearchProvider from helper class
 * method by passing, DVRFilters , ContentResidentStatus  , sort type sort order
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
public class Mrdvr_031_PlannerForPermanentStorageContent extends TestCase implements
 GlobalSearchListener {

	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass;

	private int storageType;
	private DVRFilter[] dvrFilters;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: init() started");
		gsaHelperClass = new Mrdvr_GSAHelperClass();

		 /**
		  * read storage type from Mrdvr_031_PlannerForPermanentStorageContent.xml
		  * */
		storageType = ParameterExtractor.getIntParamValue(param, "storageType");
		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: init() storageType "
						+ storageType);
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
			 * get globlaSearchProvider from helper class method by passing
			 * DVRFilter ,sort type sort order and gloablsearchListener
			 * */
			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
					SortCriteria.SORT_ORDER_ASCENDING,
					SortCriteria.SORT_TYPE_TITLE, this,
					Mrdvr_GSAHelperClass.INVALID, storageType);
			if (gsProvider != null) {
				try {
					/**
					 * start search on global search provider
					 * */
					gsProvider.startSearch();
					status = true;
				} catch (GlobalSearchException e) {
					TestLog
							.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :GlobalSearchException while starting search "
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: execute() Started");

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

		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: unInit() Started");

		gsResultList = null;
		gsProvider = null;
		gsResultsOne = null;
		gsaHelperClass = null;

		TestLog
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: unInit() Ended");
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchClose() started");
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchError() started");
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchExpand() started");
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchRetrieval() started");
		/**
		 * print search status
		 * */
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		try {
			
			/**
			 * get search result list from  global search provider
			 * */
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			if (gsResultList.size() > 0) {
				TestLog.info("Results Got list size " + gsResultList.size());
				/**
				 * print search results
				 * */
				MrdvrGsaSuite.printGlobalSearchResultList(gsResultList);
				for (int i = 0; i < gsResultList.size(); i++) {
					gsResultsOne = (SearchResultItem) gsResultList.elementAt(i);

					Content content = gsResultsOne.getContent();
					TestLog.info("Content Type " + content.getSource());
					if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) content;

						try {

							TestLog.info("Disk storage type "
									+ xtvEvent.getEventDiskStoreType());

							if (storageType == GlobalSearchFilter.ENABLE) {
								if (DiskStoreType.RESIDENT == xtvEvent
										.getEventDiskStoreType()) {
									TestLog.info("DiskStoreType is RESIDENT");
									isTestCasePass = true;
								} else {
									TestLog
											.info("DiskStoreType in not RESIDENT");
									isTestCasePass = false;
									break;
								}
							} else if (storageType == GlobalSearchFilter.DISABLE) {
								if (DiskStoreType.NON_RESIDENT == xtvEvent
										.getEventDiskStoreType()) {
									TestLog
											.info("DiskStoreType is NON_RESIDENT");
									isTestCasePass = true;
								} else {
									TestLog
											.info("DiskStoreType in not NON_RESIDENT");
									isTestCasePass = false;
									break;
								}
							} else {
								TestLog.info(" no DiskStoreType ");

							}

						} catch (BookingException e) {
							TestLog
									.info("BookingException : while getting Event disk store type");
						}
					} else {
						TestLog.info("Content type is not a recorede");
						isTestCasePass = false;
						break;
					}
				}
			} else
				TestLog.info("GS result size zero");
		} else
			TestLog.info("GS result null");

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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchStart() started");
		
		/**
		 *print search status  
		 *
		 **/
		MrdvrGsaSuite.printGlobalSearchStatus(status);

		if ((status == SearchStatus.COMPLETED) && (retrieveInitiated == false)) {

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
						.info(" Mrdvr_031_PlannerForPermanentStorageContent :Retrive sucess ?? "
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
				.info("TestCase: Mrdvr_031_PlannerForPermanentStorageContent :: Block: onGlobalSearchStop() started");
		MrdvrGsaSuite.printGlobalSearchStatus(status);
		stall(MrdvrGsaSuite.CLEAR_WAITING);

	}

}

