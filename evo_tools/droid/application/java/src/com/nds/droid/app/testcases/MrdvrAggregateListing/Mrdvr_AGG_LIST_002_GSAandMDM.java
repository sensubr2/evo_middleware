package com.nds.droid.app.testcases.MrdvrAggregateListing;

import java.util.Hashtable;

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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.xtvsi.XTVEventLocator;

public class Mrdvr_AGG_LIST_002_GSAandMDM extends TestCase implements GlobalSearchListener, MetadataRequestListener{

	private static int STALL_GLOBAL_SEARCH = 30 * 60 * 1000;
	private static int STALL_CLEAR = 0;
	private int STALL_SEARCH_RESULT_RETRIEVAL = 2*60*1000;
	private int STALL_MDM_REQUEST = 60*1000;

	private GlobalSearchProvider globalSearchProvider = null;
	private XTVEventLocator xtvEventLocator = null;
	
	private MetadataRequest metadataRequest =null;
	private MetadataResponseEvent metadataResponse = null;
		
	private int totalCount = 0;
	private int count = 0;

	private boolean retrieveInitiated = false;

	private boolean isTestCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		GlobalSearchManager globalSearchManager = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;
		DVRFilter[] dvrFilters = null;
		DVRFilter dvrFilter1 = null;
		DVRFilter dvrFilter2 = null;
		boolean isSearchStarted = false;

		globalSearchManager = GlobalSearchManager.getInstance();
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		globalSearchFilter.setSource(SourceType.RECORDED);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		dvrFilters = new DVRFilter[2];
		
		dvrFilter1 = DVRFilter.getDVRFilter();
		dvrFilter2 = DVRFilter.getDVRFilter();
		
		TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] Setting DVR filters ");

		dvrFilters[0] = dvrFilter1;
		dvrFilter1.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilter1.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
		
		dvrFilters[1] = dvrFilter2;
		dvrFilter2.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilter2.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		
		TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] Setting DVR filters to  globalSearchFilter");
		globalSearchFilter.setDVRFilters(dvrFilters);
		
		globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, this);
		try {
			globalSearchProvider.startSearch();
			isSearchStarted = true;
			stall(STALL_GLOBAL_SEARCH);
			TestLog.info("search start ");
		} catch (GlobalSearchException e) {
			TestLog.info("[Mrdvr_AGG_LIST_002_GSAandMDM][init()] GlobalSearchException : "
					+ e.getMessageId() + " : " + e.getMessage());
		}

		return isSearchStarted;
	}

	public void execute() {
		if (isTestCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	
		try {
			TestLog
					.info("[Mrdvr_AGG_LIST_002_GSAandMDM][execute()] Dispose global search provider");
			globalSearchProvider.dispose();
			stall(10 * 1000);
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_002_GSAandMDM][execute()] GlobalSearchException while dispose(): "+ e.getMessageId());
		}
		
	}

	public void unInit() {
		
		globalSearchProvider = null;
		xtvEventLocator = null;
		metadataRequest =null;
		metadataResponse = null;
		
	}

	public void onGlobalSearchClose(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Status : "
				+ status);
		stall(0);
	}

	public void onGlobalSearchError(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "
				+ status);
		stall(0);
	}

	public void onGlobalSearchExpand(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Status : "
				+ status);
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");

		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;
		
		MetadataManager metadataManager = null;
		RequestInfo requestInfo = null;
		Hashtable hashtable = null;
		ParamBag paramBag = null;
		int[] paramArr = null;
		
		TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status is "
				+ status);
		try {
			
			globalSearchResultList = globalSearchProvider
					.getSearchResultList();

			if (globalSearchResultList != null) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Global search Result Size : "
						+ globalSearchResultList.size());

				metadataManager = MetadataManager.getInstance();
				requestInfo = metadataManager.createRequestInfo();
				paramArr = new int[1];
				paramArr[0] = MetadataPropertyType.PROPERTY_RECORDED_SIZE;
				paramBag = metadataManager.createParamBag(paramArr);
				
				searchResultItem = (SearchResultItem) globalSearchResultList
				.elementAt(0);
				//MrdvrAggregateListingSuite.printGlobalSearchResult(searchResultItem);

				if (searchResultItem != null) {
			
					xtvEventLocator = MrdvrAggregateListingSuite.getXtvLocatorFromGlobalSearchResult(searchResultItem);
					//isTestCasePassed = true;


					boolean validateResult = MrdvrAggregateListingSuite
							.validateResult(searchResultItem,
									MrdvrAggregateListingSuite.INVALID);
					TestLog.info("validateResult "+validateResult);
					if (validateResult) {

						isTestCasePassed = true;
					}
				
					hashtable = new Hashtable();
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Filling HAsh Table");
					hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), xtvEventLocator);
					
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Set Request Data");
					requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Create Metadata Request");
	    			metadataRequest = metadataManager.createMetadataRequest(requestInfo,paramBag);
	    			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Register Listener");
	    			metadataRequest.registerMetadataRequestListener(this);
	    			
	    			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Send MDM search request");
	    			metadataRequest.send();
	    			
				}
				
			} else {
				isTestCasePassed = false;
			}
			stall(STALL_MDM_REQUEST);
		
		} catch (GlobalSearchException e) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  GlobalSearchException : "
					+ e.getMessageId() + " : " + e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  IllegalArgumentException : " + e.getMessage());
		} catch (MetadataException e) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  MetadataException : "
					+ e.getMessageId() + " : " + e.getMessage());
		}
		
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
	}

	public void onGlobalSearchStart(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Inside onGlobalSearchStart()");

		RetrievalConfig retrievalConfig = null;
		
		TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchStart()] Status is "
				+ status);

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				totalCount = globalSearchProvider.getResultCount();
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Total Result Count : "
						+ totalCount);
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] GlobalSearchException : "
						+ e.getMessageId() + " : " + e.getMessage());
			}

			if (retrieveInitiated == true) {
				stall(STALL_SEARCH_RESULT_RETRIEVAL);
			} else {
				stall(STALL_CLEAR);
			}
		}
	}

	public void onGlobalSearchStop(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchStop()] Status is "
				+ status);
		stall(0);
	}
	
	public void destroyMDMSession(){
		TestLog.info(" [Mrdvr_AGG_LIST_002_GSAandMDM][destroyMDMSession()] Inside destroyMDMSession()");
		try {
									
			if (metadataRequest != null) {
				TestLog.info(" [Mrdvr_AGG_LIST_002_GSAandMDM][destroyMDMSession()] Destroying metadata request");
				metadataRequest.destroy();
			}
				
			if (metadataResponse != null) {
				TestLog.info(" [Mrdvr_AGG_LIST_002_GSAandMDM][destroyMDMSession()] Destroying metadata response");
				metadataResponse.destroy();
			}
			
			metadataRequest = null;
			metadataResponse = null;
			/*metadataManager = null;
			requestInfo = null;
			paramArr = null;
			paramBag = null;*/
		//	hashtable = null;
			
			System.gc();
			
		} catch (MetadataException e) {
			TestLog.info("[Mrdvr_AGG_LIST_002_GSAandMDM][destroyMDMSession()] MetadataException : " +e.getMessageId()+" : "+e.getMessage());
		}
		TestLog.info(" [Mrdvr_AGG_LIST_002_GSAandMDM][destroyMDMSession()] Exit from destroyMDMSession()");
	}
	
	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Inside notifyMetadataResponse()");
		
		MetadataRequestStatus metadataRequestStatus = null;
		MetadataDescriptorList metadataDescriptorList = null;
		MetadataDescriptor metadataDescriptor = null;
		Long recordedSize = null;
		
		TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] statusEvent: "	+ statusEvent);
		metadataResponse = statusEvent;

		if (statusEvent != null) {
			metadataRequestStatus = statusEvent.getRequestStatus();
			TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]  Request Status: "+ metadataRequestStatus.getStatus());
		}

		if (metadataRequestStatus != null) {
			switch (metadataRequestStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				metadataDescriptorList = statusEvent.getDescriptorList();

				if (metadataDescriptorList != null) {
					TestLog	.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Size: " + metadataDescriptorList.size());
					if (metadataDescriptorList.size() > 0) {
						
						try {
						
							for(int index=0; index<metadataDescriptorList.size(); index++){
								
								metadataDescriptor = (MetadataDescriptor) metadataDescriptorList.elementAt(index);


								recordedSize = (Long) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_RECORDED_SIZE);
								if (recordedSize != null) {
									TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Record Size : "+recordedSize.longValue());
									isTestCasePassed = true;
									
									destroyMDMSession();
																
								} else {
									isTestCasePassed = false;
								}
									
							}
							
							/*if(index1 <= globalSearchResultList.size() ){
							
								TestLog
										.info("[Mrdvr_AGG_LIST_002_GSAandMDM][notifyMetadataResponse()] Index : "+index1);
								searchResultItem = (SearchResultItem) globalSearchResultList.elementAt(index1);
								
								//MrdvrAggregateListingSuite.printGlobalSearchResult(searchResultItem);

								if (searchResultItem != null) {
							
									content = searchResultItem.getContent();
									xtvEventLocator = MrdvrAggregateListingSuite.getXtvLocatorFromGlobalSearchResult(searchResultItem);
									//isTestCasePassed = true;
									
									metadataManager = MetadataManager.getInstance();
									requestInfo = metadataManager.createRequestInfo();
									paramArr = new int[1];
									paramArr[0] = MetadataPropertyType.PROPERTY_RECORDED_SIZE;
									paramBag = metadataManager.createParamBag(paramArr);
									
									hashtable = new Hashtable();
									TestLog.info("[StreamStateListenerImpl][onGlobalSearchRetrieval()] : Filling HAsh Table");
									hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), xtvEventLocator);
									
									TestLog.info("[StreamStateListenerImpl][onGlobalSearchRetrieval()] : Set Request Data");
									requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
									TestLog.info("[StreamStateListenerImpl][onGlobalSearchRetrieval()] : Create Metadata Request");
					    			metadataRequest = metadataManager.createMetadataRequest(requestInfo,paramBag);
					    			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Register Listener");
					    			metadataRequest.registerMetadataRequestListener(metadataRequestListener);
					    			TestLog.info("[StreamStateListenerImpl][notifyMetadataResponse()] Send MDM search request");
					    			metadataRequest.send();
					    			
								}
								
								index1++;
							}*/
								
						} catch (IllegalArgumentException e) {
							TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] IllegalArgumentException " + e.getMessage());
							isTestCasePassed = false;
						} catch (MetadataException e) {
							TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] MetadataException "+ e.getMessageId()+" : "+e.getMessage());
							isTestCasePassed = false;
						}
						
						TestLog.info("[StreamStateListenerImpl][notifyMetadataResponse()] Waiting for MDM Response");
						stall(STALL_MDM_REQUEST);
						
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				
				isTestCasePassed = false;
				break;
			}
		}
		TestLog
				.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}
	
}