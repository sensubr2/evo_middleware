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
package com.nds.droid.app.testcases.EPGScenarioMrdvr;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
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
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * 
 * <strong>TestCase title: Query MDM for all GSA Page Results </strong><br>
 * 
 * <li>Search for recorded contrent , get first page result  </li>
 * <li>from  result list  query MDM for each result of first page</li>
 * <li> retrive next page and query MDM for each result of Next page </li>
 * <li> After all next page complete, retive  previous page result , query for MDM  </li>
 * <li>repeat this cycle 10 times  </li>
 * 
 * 
 * 
 * 
 * 
 * */

public class EPGScenarioForMultipleMDM extends TestCase implements
		GlobalSearchListener, MetadataRequestListener {

	private GlobalSearchProvider gsProvider;
	private boolean status;
	private GlobalSearchResultList gsResultList;
	private int totalResultCount;
	private boolean retrieveInitiated;
	private boolean isTestCasePass;
	private Mrdvr_GSAHelperClass gsaHelperClass = new Mrdvr_GSAHelperClass();
	private EventLocator CONTENT_LOC;
	private MdmHelperClass mdmHelperClass = new MdmHelperClass();
	private ParamBag paramBag;
	private RequestInfo requestInfo;
	private MetadataRequest metadataRequest;
	private int gsResultCount;
	private int resultAtIndex;
	private int counter;

	private DVRFilter[] dvrFilters;
	private boolean mdmResponseReceived;
	private int pageCount;
	private int resultCount;
	private boolean previousRetreived;
	private int numberOfResponse;
	private boolean lastPageretrived;
	private boolean retrivedLastPrevious;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: init() started");

		/**
		 * check weather device discovery failed or not.
		 * */
		if (!EPGScenarioMrdvrSuite.deviceDiscoveryFailed) {

			dvrFilters = new DVRFilter[1];

			dvrFilters[0] = gsaHelperClass
					.getGSDVRFilter(
							ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT,
							ContentFilterConstants.EVENT_STATUS_RECORDED_MASK,
							Mrdvr_GSAHelperClass.INVALID);
			/**
			 * get globlaSearchProvider from helper class method by passing sort
			 * type sort order and gloablsearchListener
			 * */

			gsProvider = gsaHelperClass.getGSProvider(dvrFilters,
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
						.info("Global Exception In TestCase: EPGScenarioForMultipleMDM :: Block: init()");
			}
			if (status) {
				TestLog.info("wait for 2*60*1000 millisecond");
				/**
				 * wait for onGlobalSearchStart call back
				 * */
				stall(EPGScenarioMrdvrSuite.WAITING_TIME_FOR_GS);
			}
		} else {
			TestLog
					.info("TestCase: EPGScenarioForMultipleMDM :: Block: init()Device discovery fail");

		}
		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: init() Ended");

		return status;
	}

	public void execute() {
		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: execute() Started");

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
			stall(EPGScenarioMrdvrSuite.DISPOSE_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose "
					+ e.getMessageId());
		}

		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: execute() Ended");

	}

	public void unInit() {
		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: unInit() Started");

		gsResultList = null;
		gsaHelperClass = null;
		gsProvider = null;
		mdmHelperClass = null;
		CONTENT_LOC = null;
		metadataRequest = null;
		paramBag = null;
		requestInfo = null;

		TestLog
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: unInit() Ended");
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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchClose() started");
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);
		stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchError() started");
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);
		stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchExpand() started");
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);
		stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);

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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchRetrieval() started");

		/**
		 * print search status
		 * */
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);
		try {
			/**
			 * get result count
			 * */

			TestLog.info("onGlobalSearchRetrieval TotalResults Fetched: "
					+ totalResultCount);
			if (previousRetreived == false) {
				TestLog.info("FORWORD DIRECTION");
				totalResultCount = totalResultCount
						- Mrdvr_GSAHelperClass.PAGE_SIZE;
				pageCount++;
			} else {
				TestLog.info("BACKWORD DIRECTION");
				totalResultCount = totalResultCount
						- Mrdvr_GSAHelperClass.PAGE_SIZE;
				pageCount--;
			}

			TestLog.info("onGlobalSearchRetrieval TotalResults Fetched: "
					+ totalResultCount);
			TestLog.info("onGlobalSearchRetrieval pageCount : " + pageCount);

			gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.info("onGlobalSearchRetrieval After GsResult ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog
					.info("EPGScenarioForMultipleMDM onGlobalSearchRetrieval Gs Result is not null ");
			if (gsResultList.size() > 0) {

				gsResultCount = gsResultList.size();
				TestLog.info("EPGScenarioForMultipleMDM gsResultCount "
						+ gsResultCount);

				/**
				 * print search results
				 * */
				EPGScenarioMrdvrSuite.printGlobalSearchResultList(gsResultList);
				TestLog
						.info("EPGScenarioForMultipleMDM onGlobalSearchRetrieval Results Got gsResultCount "
								+ gsResultCount);
				paramBag = mdmHelperClass
						.getParamBag(MetadataPropertyType.PROPERTY_OBJECT_ID);
				intiateMDMQuery();
				stall(EPGScenarioMrdvrSuite.WAITING_TIME);
				TestLog
						.info("EPGScenarioForMultipleMDM onGlobalSearchRetrieval() wait for MDM  ");

			} else {
				TestLog.info("Results list is zero ");
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
				if (previousRetreived == true && pageCount == 0) {
					TestLog
							.info("retrived all pages in foraward and backword ");
					
					resultAtIndex=0;
					previousRetreived=false;
					TestLog
					.info(" onGlobalSearchRetrieval EPGScenarioForMultipleMDM counter "
							+ counter);
					if (counter < 10) {
						retrieveInitiated = gsaHelperClass.getPage(
								globalSearchProvider,
								RetrievalDirection.FIRST_PAGE);
					
						
						TestLog.info(" Cycle  completed "+counter);
						TestLog
								.info(" onGlobalSearchRetrieval EPGScenarioForMultipleMDM :Retrive FIRST_PAGE "+counter+" sucess ??"
										+ retrieveInitiated);
						
						counter++;
						TestLog
						.info(" onGlobalSearchRetrieval EPGScenarioForMultipleMDM counter "
								+ counter);
						/**
						 * wait for onGlobalSearchRetrieval call back
						 * */
						if (retrieveInitiated == true)
							stall(EPGScenarioMrdvrSuite.WAITING_TIME);
						else
							stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);

					} else if (counter == 10) {
						TestLog
								.info("  : PASS TESTCASE onGlobalSearchRetrieval EPGScenarioForMultipleMDM counter "
										+ counter);
						isTestCasePass = true;
						stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);

					}
				}
			}
		} else {
			TestLog.info("GS result is null");
			isTestCasePass = false;
		}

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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchStart() started");
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);

		if (status == SearchStatus.COMPLETED && (retrieveInitiated == false)) {
			TestLog.info("SEARCH COMPLETED ");
			try {

				/**
				 * get result count
				 * */
				totalResultCount = globalSearchProvider.getResultCount();
				resultCount = globalSearchProvider.getResultCount();
				TestLog.info("onGlobalSearchStart :TotalResults Fetched: "
						+ totalResultCount);

				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(
						globalSearchProvider, RetrievalDirection.FIRST_PAGE);
				TestLog
						.info(" onGlobalSearchStart EPGScenarioForMultipleMDM :Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException: while getResultCount(): "
						+ e.getMessage());
			}
			/**
			 * wait for onGlobalSearchRetrieval call back
			 * */
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.WAITING_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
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
				.info("TestCase: EPGScenarioForMultipleMDM :: Block: onGlobalSearchStop() started");
		EPGScenarioMrdvrSuite.printGlobalSearchStatus(status);
		stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);

	}

	/*
	 * 
	 * ****(non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.metadata.MetadataRequestListener#notifyMetadataResponse(com
	 * .nds.epg.metadata.MetadataResponseEvent)
	 */
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		Hashtable propTable = null;
		MetadataDescriptorList mdList = null;
		MetadataDescriptor metadataDescriptor = null;

		TestLog
				.info("EPGScenarioForMultipleMDM: notifyMetadataResponse(): response Status: "
						+ responseEvent.getRequestStatus().getStatus());

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {

			case MetadataRequestStatus.SUCCESS:
				// Get the metadata descriptor list.
				mdList = responseEvent.getDescriptorList();
				
				numberOfResponse++;
				TestLog
						.info("EPGScenarioForMultipleMDM: notifyMetadataResponse(): numberOfResponse  "
								+ numberOfResponse);
				if (mdList != null) {
					TestLog
							.info("EPGScenarioForMultipleMDM: notifyMetadataResponse(): Size: "
									+ mdList.size());
					int size = mdList.size();
					for (int count = 0; count < size; count++) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(count);

						try {
							propTable = metadataDescriptor
									.getProperties(paramBag.getIntParameters());
							EPGScenarioMrdvrSuite.printPropertyTable(propTable);

							TestLog.info("gsResultCount " + gsResultCount);
							TestLog.info("resultAtIndex " + resultAtIndex);
							mdmResponseReceived = true;
						} catch (MetadataException e) {
							TestLog
									.info("EPGScenarioForMultipleMDM: notifyMetadataResponse(): MetadataException: "
											+ e.getMessage());
							setResult(FAIL);
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
			default:
				TestLog
						.info("EPGScenarioForMultipleMDM: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);

				break;
			}
		}

		boolean isDestroyed = destroyMDM(responseEvent, propTable,
				metadataDescriptor, mdList, reqStatus);
		TestLog
				.info("EPGScenarioForMultipleMDM: notifyMetadataResponse() destoyed  ?? "
						+ isDestroyed);
		if (mdmResponseReceived && isDestroyed) {

			intiateMDMQuery();

			TestLog
					.info("EPGScenarioForMultipleMDM: notifyMetadataResponse() intiated MDM");
		}

	}

	private void intiateMDMQuery() {

		TestLog.info("EPGScenarioForMultipleMDM: intiateMDMQuery");
		/**
		 * 
		 * check GSA result Available query for MDM
		 * */

		TestLog
				.info("Ratna EPGScenarioForMultipleMDM: intiateMDMQuery resultAtIndex "
						+ resultAtIndex);

		TestLog
				.info("Ratna EPGScenarioForMultipleMDM: intiateMDMQuery gsResultList "
						+ gsResultList);
		TestLog
				.info("Ratna  EPGScenarioForMultipleMDM: intiateMDMQuery gsResultCount "
						+ gsResultCount);
		TestLog
				.info("Ratna  EPGScenarioForMultipleMDM: intiateMDMQuery gsResultList.size() "
						+ gsResultList.size());
		

		TestLog
		.info("Ratna  EPGScenarioForMultipleMDM: intiateMDMQuery totalResultCount "
				+ totalResultCount);

		if (gsResultList != null && gsResultList.size() > resultAtIndex) {
			SearchResultItem gsOne = (SearchResultItem) gsResultList
					.elementAt(resultAtIndex);
			resultAtIndex++;

			Content content = gsOne.getContent();

			TestLog
					.info("EPGScenarioForMultipleMDM: intiateMDMQuery(): content.getSource() "
							+ content.getSource());
			TestLog
					.info("EPGScenarioForMultipleMDM: intiateMDMQuery(): content.getOrgin() "
							+ content.getOrigin());
			if (content.getSource() == ContentSourceType.TYPE_RECORDED
					&& content.getOrigin() == ContentOriginType.HOME_NETWORK) {
				XTVEvent xtvEvent = (XTVEvent) content;
				TestLog.info("Name: " + xtvEvent.getName());
				TestLog.info("Rating: " + xtvEvent.getEventRating());
				TestLog.info("Content: " + xtvEvent.getEventContent());
				TestLog.info("Duration: " + xtvEvent.getEventDuration());
				TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
				TestLog.info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
				TestLog.info("Star Rating: " + xtvEvent.getStarRating());
				TestLog.info("Year Of Release: " + xtvEvent.getYearOfRelease());
				CONTENT_LOC = xtvEvent.getEventLocator();

				try {

					if (CONTENT_LOC != null)
						requestInfo = mdmHelperClass
								.getRequestInfo(CONTENT_LOC);
					else
						TestLog.info("Content locator is null");

					if (paramBag != null && requestInfo != null) {
						System.out
								.println("EPGScenarioForMultipleMDM :intiateMDMQuery  both are not null");
						metadataRequest = mdmHelperClass.getMetadataRequest(
								requestInfo, paramBag);
						try {
							metadataRequest
									.registerMetadataRequestListener(this);
							TestLog.info("intiateMDMQuery 2");
							metadataRequest.send();
							System.out
									.println("EPGScenarioForMultipleMDM : intiateMDMQuery() Request sent");
							stall(EPGScenarioMrdvrSuite.STALL_TIME);
							gsResultCount--;
						} catch (IllegalArgumentException e) {
							TestLog.info("IllegalArgumentException "
									+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog
									.info("intiateMDMQuery() MetadataException while sending MDM request "
											+ e.getMessageId());
							e.printStackTrace();
							stall(0);
							setResult(FAIL);
						}

					} else {
						System.out
								.println("EPGScenarioForMultipleMDM:  intiateMDMQuery() either paramBag or requestInfo null");
					}
				} catch (IllegalArgumentException e) {
					System.out
							.println(" EPGScenarioForMultipleMDM IllegalArgumentException "
									+ e.getMessage());
				}

			}

			stall(EPGScenarioMrdvrSuite.WAITING_TIME);
		} else if (gsResultList != null && gsResultList.size() == resultAtIndex
				&& totalResultCount >= Mrdvr_GSAHelperClass.PAGE_SIZE
				&& previousRetreived == false) {
			/**
			 * if GSA result list is zero retrieve next page and total result
			 * count greater than page retrieve next page
			 */
			retreiveNextPage();
			
			/*try {

				*//**
				 * get result count
				 *//*
				int ResultCount = gsProvider.getResultCount();
				TestLog.info("intiateMDMQuery TotalResults Fetched: "
						+ ResultCount);

				*//**
				 * retrieve first page
				 * *//*
				retrieveInitiated = gsaHelperClass.getPage(gsProvider,
						RetrievalDirection.NEXT_PAGE);
				resultAtIndex = 0;
				TestLog
						.info(" EPGScenarioForMultipleMDM : intiateMDMQuery Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException: intiateMDMQuery while getResultCount(): "
								+ e.getMessage());
			}
			*//**
			 * wait for onGlobalSearchRetrieval call back
			 * *//*
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.STALL_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);*/
		} else if (gsResultList != null && gsResultList.size() == resultAtIndex
				&& totalResultCount != 0
				&& totalResultCount < Mrdvr_GSAHelperClass.PAGE_SIZE
				&& previousRetreived == false && lastPageretrived==false) {

			/**
			 * if GSA result list is zero and total result count is less than
			 * page size retrieve next page
			 */
			try {

				/**
				* get result count
				 */
				int ResultCount = gsProvider.getResultCount();
				TestLog.info("intiateMDMQuery TotalResults Fetched: "
						+ ResultCount);

				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(gsProvider,
						RetrievalDirection.NEXT_PAGE);
				
				lastPageretrived=true;
				resultAtIndex = 0;
				TestLog
						.info(" EPGScenarioForMultipleMDM : intiateMDMQuery Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException: intiateMDMQuery while getResultCount(): "
								+ e.getMessage());
			}
			/**
			* wait for onGlobalSearchRetrieval call back
			*/
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.STALL_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
		} else if (gsResultList != null && gsResultList.size() == resultAtIndex
				&& totalResultCount <= 0 && previousRetreived == false
				&& pageCount > 0 ) {

			TestLog
					.info(": All Results MDM are requested and  totalResultCount "
							+ totalResultCount);
			/*
			 * isTestCasePass=true; stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
			 */

			/**
			 * retrieve previous page
			 * */
			retrieveInitiated = gsaHelperClass.getPage(gsProvider,
					RetrievalDirection.PREVIOUS_PAGE);
			resultAtIndex = 0;
			totalResultCount = 0;
			totalResultCount = resultCount;
			previousRetreived = true;
			TestLog.info(" intiateMDM() totalResultCount " + totalResultCount);
			TestLog
					.info(" EPGScenarioForMultipleMDM : intiateMDMQuery Retrive sucess ?? "
							+ retrieveInitiated);

			/**
			 * wait for onGlobalSearchRetrieval call back
			 * */
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.STALL_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
		} else if (gsResultList != null && gsResultList.size() == resultAtIndex
				&& totalResultCount >= Mrdvr_GSAHelperClass.PAGE_SIZE
				&& previousRetreived == true && pageCount != (pageCount - 1)) {
			/**
			 * if GSA result list is zero retrieve next page and total result
			 * count greater than page retrieve next page
			 */
			try {

				/**
				 * get result count
				 */
				int resultCount = gsProvider.getResultCount();
				TestLog.info("intiateMDMQuery TotalResults Fetched: "
						+ resultCount);

				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(gsProvider,
						RetrievalDirection.PREVIOUS_PAGE);
				resultAtIndex = 0;
				TestLog
						.info(" EPGScenarioForMultipleMDM : intiateMDMQuery Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException: intiateMDMQuery while getResultCount(): "
								+ e.getMessage());
			}
			/**
			 * wait for onGlobalSearchRetrieval call back
			 * */
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.STALL_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
		} else if (gsResultList != null && gsResultList.size() == 0
				&& totalResultCount != 0
				&& totalResultCount < Mrdvr_GSAHelperClass.PAGE_SIZE
				&& previousRetreived == true && retrivedLastPrevious==false) {

			/**
			 * if GSA result list is zero and total result count is less than
			 * page size retrieve next page
			 */
			try {

				/**
				 * get result count
				 */
				int ResultCount = gsProvider.getResultCount();
				TestLog.info("intiateMDMQuery TotalResults Fetched: last page "
						+ ResultCount);

				/**
				 * retrieve first page
				 * */
				retrieveInitiated = gsaHelperClass.getPage(gsProvider,
						RetrievalDirection.PREVIOUS_PAGE);
				retrivedLastPrevious=true;
				
				resultAtIndex = 0;
				TestLog
						.info(" EPGScenarioForMultipleMDM : intiateMDMQuery Retrive sucess ?? "
								+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException: intiateMDMQuery while getResultCount(): "
								+ e.getMessage());
			}
			/**
			 * wait for onGlobalSearchRetrieval call back
			 * */
			if (retrieveInitiated == true)
				stall(EPGScenarioMrdvrSuite.STALL_TIME);
			else
				stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);
		} else {
			stall(0);
			TestLog.info("intiateMDMQuery() clear waiting  ");
		}

		TestLog.info("intiateMDMQuery() end");

	}

	private boolean destroyMDM(MetadataResponseEvent responseEvent,
			Hashtable propTable, MetadataDescriptor metadataDescriptor,
			MetadataDescriptorList mdList, MetadataRequestStatus reqStatus) {
		boolean status = false;

		TestLog
				.info("EPGScenarioForMultipleMDM: destroyMDM(): Destroying response");
		responseEvent.destroy();
		TestLog
				.info("EPGScenarioForMultipleMDM: destroyMDM(): response destroyed");
		try {
			metadataRequest.destroy();
			TestLog
					.info("EPGScenarioForMultipleMDM: destroyMDM(): metadatarequest destroyed");
			System.gc();
			TestLog.info("EPGScenarioForMultipleMDM: destroyMDM(): GC called");
			status = true;
		} catch (MetadataException e) {
			TestLog
					.info("EPGScenarioForMultipleMDM: destroyMDM(): MetadataException while destroying "
							+ e.getMessageId());
			status = false;
		}
		propTable = null;
		mdList = null;
		metadataDescriptor = null;
		reqStatus = null;

		return status;
	}

	private void retreiveNextPage() {

	
		 TestLog.info("EPGScenarioForMultipleMDM retreiveNextPage");
		try {

			/**
			 * get result count
			 */
			int ResultCount = gsProvider.getResultCount();
			TestLog
					.info("retreiveNextPage() TotalResults Fetched: "
							+ ResultCount);

			/**
			 * retrieve first page
			 * */
			retrieveInitiated = gsaHelperClass.getPage(gsProvider,
					RetrievalDirection.NEXT_PAGE);
			resultAtIndex = 0;
			TestLog
					.info(" EPGScenarioForMultipleMDM : retreiveNextPage() Retrive sucess ?? "
							+ retrieveInitiated);
		} catch (GlobalSearchException e) {
			TestLog
					.info("GlobalSearchException: retreiveNextPage() while getResultCount(): "
							+ e.getMessage());
		}
		/**
		 * wait for onGlobalSearchRetrieval call back
		 * */
		if (retrieveInitiated == true)
			stall(EPGScenarioMrdvrSuite.STALL_TIME);
		else
			stall(EPGScenarioMrdvrSuite.CLEAR_WAITING);

	
		 TestLog.info("EPGScenarioForMultipleMDM retreiveNextPage() end ");
	}
	
	
}
