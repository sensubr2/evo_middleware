/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RMD/Droid
 *  Task/Module Name    :  RMD(Rich Meta Data)
 *  File Name           :  RMD_023_RetrieveExtendedMDDescription.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

/*
 * Test to Retrieve Extended MetadataList
 * steps: 1) create a GSA request to get eventLocator.
 * 2) create a metadata request with eventLocator,catalogId,regionId and language
 * 3) configure the request for Extended metadata List
 * 4) send the request for contentDetails 
 * 5) In notification check Extended metadata list is got or not.
 * 6) If Extended metadata list is got pass the test case else fail.
 * 
 */
public class RMD_023_RetrieveExtendedMDDescription extends TestCase implements
		MetadataRequestListener, GlobalSearchListener {

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResult;
	private boolean recordedResult;
	private SearchResultItem gsResultsOne;
	private Content content;
	private EventLocator[] eventLocator = {null, null, null, null, null, null};
	private boolean retrieveInitiated;
	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataManager manager;
	private MetadataRequest metadataRequest;
	private String TC = " RMD_023_RetrieveExtendedMDDescription ";
	private MetadataDescriptor metadataDescriptor;
	private boolean mdResponseGot = false;
	private boolean mdReqSend = false;
	private boolean extendedDesListGot;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "Init  started");
		boolean status = false;
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setRegionId(RMDSuite.regionID);
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchField(SearchFields.TITLE);
		gsFilter.setSearchString(")JTC_test");
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);
		try {
			TestLog.debug(TC + "startSearch called");
			gsProvider.startSearch();
			/*
			 * Here we are waiting for search to be completed
			 */
			stall(RMDSuite.REQUEST_STALL_TIME);
			status = true;
		} catch (GlobalSearchException e) {
			TestLog.debug(TC
					+ " GlobalSearchException  raised: While search start "
					+ e.getMessageId());
			status = false;
		}
		TestLog.debug(TC + "Init  end");
		return status;
	}

	public void execute() {
		TestLog.debug(TC + " execute is started and  locatorGot = "
				+ eventLocator.length);
		if (eventLocator[0] != null) {
			TestLog.debug("eventLocator is got with type = "
					+ eventLocator[0].getType());
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			int[] paramArr = new int[3];
			Hashtable reqestTable = new Hashtable();

			TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID
					+ " regionID = " + RMDSuite.regionID + " eventLocator = "
					+ eventLocator[0] + " currency = " + RMDSuite.currency
					+ " ca_system_id = " + RMDSuite.ca_system_id);
			reqestTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new String(RMDSuite.catalogID));
			reqestTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					new String(RMDSuite.regionID));
			reqestTable.put(new Integer(MetadataFilterTypes.LOCATOR),
					eventLocator[0]);
			reqestTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(RMDSuite.language));

			TestLog.debug(TC + " all the filter is set hashtable size = "
					+ reqestTable.size());
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqestTable);
			TestLog.debug(TC + " requestInfo is set = " + reqestTable.size());
			try {
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST;
				paramArr[2] = MetadataPropertyType.PROPERTY_MEDIA_LIST;

				paramBag = manager.createParamBag(paramArr);
				TestLog.debug(TC + " paramBag is got and paraambag = "
						+ paramBag.toString());
				metadataRequest = manager.createMetadataRequest(requestInfo,
						paramBag);
				metadataRequest.registerMetadataRequestListener(this);
				TestLog.debug(TC + " metadata request send is called");
				metadataRequest.send();
				TestLog.debug(TC + " metadata request send is done ");
				mdReqSend = true;
				/*
				 * waiting here for the metadata response
				 */
				stall(RMDSuite.WAIT_TIME_3_SEC);
			} catch (IllegalArgumentException e) {
				TestLog.debug(TC + " IllegalArgumentException "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.debug(TC + " MetadataException " + e.getMessageId());
			}
		} else {
			TestLog.debug(TC + " eventLocator is null ");
		}
		TestLog.debug(TC + " execute end");
	}

	// will be called on metadataRequest.send
	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;
		mdResponseGot = true;
		TestLog.debug(TC + " notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
			if (reqStatus != null) {
				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					// Get the metadatadescriptor list.
					mdList = statusEvent.getDescriptorList();
					if (mdList != null) {
						TestLog.debug(TC + " notifyMetadataResponse(): Size: "
								+ mdList.size());
						if (mdList.size() > 0) {
							metadataDescriptor = (MetadataDescriptor) mdList
									.elementAt(0);
							try {
								MetadataList extDesList = (MetadataList) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST);								
								if (extDesList != null) {									
									extendedDesListGot = true;
									TestLog.debug(TC
											+ " Extended Description List = "
											+ extDesList.getTotalCount());
									TestLog.debug(TC + " extendedDesListGot = "
											+ extendedDesListGot);
									RMDSuite.printExtendedDescriptionList(extDesList);
								}

							} catch (IllegalArgumentException e) {
								TestLog.debug(TC + " IllegalArgumentException "
										+ e.getMessage());
							} catch (MetadataException e) {
								TestLog.debug(TC + " MetadataException "
										+ e.getMessageId());
							}
						}
					}
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog.debug(TC
							+ "notifyMetadataResponse FAILURE mdReqSt.getStatus: "
							+ reqStatus.getStatus());
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog.debug(TC
							+ "notifyMetadataResponse PARTIAL mdReqSt.getStatus: "
							+ reqStatus.getStatus());
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog.debug(TC
							+ "notifyMetadataResponse TIMEDOUT mdReqSt.getStatus: "
							+ reqStatus.getStatus());
					break;
				default:
					TestLog.debug(TC
							+ "notifyMetadataResponse !!! default mdReqSt.getStatus: "
							+ reqStatus.getStatus());
					break;
				}
			} else {
				TestLog.debug(TC + "reqStatus is null");
			}
		} else {
			TestLog.debug(TC + "statusEvent is null");
		}
		TestLog.debug(TC + " notifyMetadataResponse end");
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");
		boolean mdReqDestroy = false;
		try {
			if (gsFilter != null) {
				gsFilter = null;
			}
			if (gsManager != null) {
				gsManager = null;
			}
			if (metadataRequest != null) {
				metadataRequest.destroy();
				metadataRequest = null;
			}
			if (gsProvider != null) {
				gsProvider.dispose();
				gsProvider = null;
			}
			if (paramBag != null) {
				paramBag.destroy();
				paramBag = null;
			}
			mdReqDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + " MetadataException " + e.getMessage());
			e.printStackTrace();
		} catch (GlobalSearchException e) {
			TestLog.debug(TC
					+ " GlobalSearchException  raised: while disposing "
					+ e.getMessageId());
			e.printStackTrace();
		}

		/*
		 * 1.) EventLocator must not be null(GSA query should success) 2.)
		 * Metadata request send should be successful 3.) Metadata response
		 * should receive 4.) Extended metadta list should not be null 5.) Metadata
		 * request and parambag destroy should not throw any exception
		 */
		TestLog.debug(TC + " validation start");
		TestLog.debug(TC + "mdReqSend = " + mdReqSend);
		TestLog.debug(TC + "extendedDesListGot = " + extendedDesListGot);
		TestLog.debug(TC + "mdReqDestroy = " + mdReqDestroy);
		TestLog.debug(TC + "mdResponseGot = " + mdResponseGot);
		TestLog.debug(TC + " validation end");

		if ((mdReqSend == true) && (mdReqDestroy == true)
				&& (eventLocator != null) && (mdResponseGot == true)
				&& (extendedDesListGot == true)) {
			TestLog.debug(TC + " Test case will pass now");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " Test case will Fail now");
			setResult(FAIL);
		}
		eventLocator = null;
		requestInfo = null;
	}

	/*
	 * global search callback method call when search starts
	 */
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.debug(TC + " onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.debug("onGlobalSearchStart: getPage() totalResultCount is :  "
							+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(9);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.debug(TC + " onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					/*
					 * here we are waiting for retrieving the results
					 */
					stall(RMDSuite.WAIT_TIME_3_SEC);

				} catch (GlobalSearchException e) {
					TestLog.debug("onGlobalSearchStart: GlobalSearchException : while retrive page   "
							+ e.getMessageId());
				}
			} else {
				TestLog.debug("onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(TC + " onGlobalSearchClose : callback");
	}

	/*
	 * global search callback method call when search results retrieved
	 */
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(TC + " onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.debug(TC + " GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.debug(TC + " gsResult : size" + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.debug(TC + " CurrentIndex: "
						+ gsResult.getCurrentIndex());
				content = gsResultsOne.getContent();
				Event event = null;
				event = (IPEvent) content;
				String eventName = event.getEventName();
				TestLog.debug(TC + " in onGlobalSearchRetrieval eventName: "
						+ eventName);
				if(eventName.equals(")JTC_test")){
					TestLog.debug(TC + " in onGlobalSearchRetrieval eventName: "
							+ eventName+" locator at index 0 ");
					eventLocator[0] = event.getEventLocator();
				}else{
					eventLocator[i] = event.getEventLocator();	
				}
				TestLog.debug(TC
						+ " in onGlobalSearchRetrieval eventLocator is got with type = "
						+ eventLocator[i].toString());

			}
		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(TC + " onGlobalSearchStop : callback");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(TC + " onGlobalSearchError : callback");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(TC + " onGlobalSearchExpand : callback");
	}

}
