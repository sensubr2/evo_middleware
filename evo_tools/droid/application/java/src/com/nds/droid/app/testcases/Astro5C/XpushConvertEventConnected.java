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
 *  Task/Module Name   		:  UnifiedCatalogue
 *  File Name               :  XpushConvertEventConnected.java
 *  Author                  :  Chandrababu K
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.metadata.RelatedMaterial;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.PDL.                                      	  *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  source type what we have passed to filter                                            *
 *     else pass test case.                                                                               *   
 * 7) if source is  matching then test case is pass.	                                                  *                                                                                  *
 *                                                                                                        *
 * ********************************************************************************************************/

public class XpushConvertEventConnected extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;

	private MetadataDescriptor metadataDescriptor;
	private MetadataList relatedMaterialList;
	private RelatedMaterial relatedMaterial;
	MetadataResponseEvent metadataResponse;
	private int[] paramArr;


	XTVManager xtvManager = null;
	EventList eventList = null;
	EventLocator eventLocator = null;
	XTVEventLocator xtvEventLocator;
	DiskEvent diskEvent = null;
	ResourceConflictManager resourceConflictManager = ResourceConflictManager.getInstance();
	
	
	int REQUEST_STALL_TIME = 5000;
	int searchStallTime = 50000;
	
	
	GlobalSearchFilter globalSearchFilter = null;
	GlobalSearchProvider globalSearchProvider = null;
	GlobalSearchManager globalSearchManager = null;
	GlobalSearchResultList globalSearchResultList = null;
	SearchResultItem searchResultItem = null;
	GlobalSearchListenerImpl listener = new GlobalSearchListenerImpl();
	RetrievalConfig retrievalConfig;
	SortCriteria sortCriteria = null;
	IPEvent ipEvent = null;
	
	String searchString;
	String language;
	
	int languageType;
	int source;
	int searchField;
	int sourceOfResults;
	int sortOrder;
	int sortType;
	
	boolean isResults;
	boolean isResults1;
	boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[XpushConvertEventConnected][init()] Inside init()");
		//tcp = param;
		
		try {
			
			/*TestLog.info("[XpushConvertEventConnected][init()] Get inputs");
			searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
			source = ParameterExtractor.getIntParamValue(tcp, "Source");
			language = ParameterExtractor.getStringParamValue(tcp,"Language");
			languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
			searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
			sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");*/
			
			TestLog.info("[XpushConvertEventConnected][init()] Get globalSearchManager");
			globalSearchManager = GlobalSearchManager.getInstance();
			
			TestLog.info("[XpushConvertEventConnected][init()] Get globalSearchFilter");
			globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
			
			TestLog.info("[XpushConvertEventConnected][init()] Set input to globalSearchFilter");
			globalSearchFilter.setMaxResults(1000);
			globalSearchFilter.setRegionId("24802");
			globalSearchFilter.setCatalogueId(2);
			globalSearchFilter.setSearchField(SearchFields.TITLE);
			//globalSearchFilter.setLanguage(languageType,language);
			globalSearchFilter.setSource(4);
			globalSearchFilter.setSearchString("Prestige");
			globalSearchFilter.setTimeLimit(50000);

			TestLog.info("[XpushConvertEventConnected][init()] Create and set sortCriteria");
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
			
			TestLog.info("[XpushConvertEventConnected][init()] Get globalSearchProvider");
			globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter,sortCriteria, listener);
			status = true;
			
			/*TestLog.info("[XpushConvertEventConnected] Init Ended: timeLimit: "
					+ GlobalSearchSuite.GS_TIME_LIMIT + " maxResults: "
					+ GlobalSearchSuite.GS_MAX_RESULTS + " searchField: "
					+ searchField + " searchLanguage: " + " source: " + source
					+ " searchString: " + searchString);*/

		} catch (Exception e) {
			TestLog.info("[XpushConvertEventConnected][init()] Exception :"+e.getMessage());
			status = false;
		}


		if (status) {
			try {
				TestLog.info("[XpushConvertEventConnected][init()] Start Search");
				globalSearchProvider.startSearch();

			} catch (GlobalSearchException e) {
				TestLog.info("[XpushConvertEventConnected][init()] Start Search failed. Exception : "+e.getMessage());
				status = false;
			}
		}

		
		if (status == true){
			TestLog.info("[XpushConvertEventConnected][init()] Start Stall");
			stall(searchStallTime);
		}
			
		TestLog.info("[XpushConvertEventConnected][init()] Exit from init()");
		return status;
	}

	public void execute() {

		TestLog.info("[XpushConvertEventConnected][execute()] Inside execute()");
		
		try {
			TestLog.info("[XpushConvertEventConnected][execute()] Dispose results");
			globalSearchProvider.dispose();
			TestLog.info("[XpushConvertEventConnected][execute()] Stall for dispose");
			stall(searchStallTime);
		} catch (GlobalSearchException e) {
			TestLog.info("[XpushConvertEventConnected][execute()] Dispose failed. Exception : "+e.getMessage());
		}
		
		TestLog.info("[XpushConvertEventConnected][execute()] Exit from execute()");
	}

	public void unInit() {
		TestLog.info("[XpushConvertEventConnected][unInit()] Inside unInit()");
		
		globalSearchFilter = null;
		sortCriteria = null;
		globalSearchProvider = null;
		globalSearchManager = null;
		
		try {
			if (metadataRequest != null)
				metadataRequest.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			manager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponse = null;
			relatedMaterialList = null;

			System.gc();
		} catch (MetadataException e) {
			TestLog.info("RMDTestCase50: uninit: MetadataException "
					+ e.getMessageId());
		}
		
		TestLog.info("[XpushConvertEventConnected][unInit()] Exit from unInit()");
	}



	public class GlobalSearchListenerImpl implements GlobalSearchListener{

		public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] callback");
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Stall for close");
			stall(0);
		}

		public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Inside onGlobalSearchError()");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "+status);


			switch (status) {
			case SearchStatus.FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Failed");
				break;
			case SearchStatus.INTERRUPTED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Interrupted");
				break;
			case SearchStatus.TIMEDOUT:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Timeout");
				break;
			case SearchStatus.TIMEDOUT_STOP_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Timeout stop failed");
				break;
			case SearchStatus.DISPOSE_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Dispose failed");
				break;
			case SearchStatus.RETRIEVAL_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Retrival failed");
				break;
			case SearchStatus.RETRIEVAL_INSUFFICIENT:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Retrival insufficient");
				break;
			case SearchStatus.STOP_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Stop failed");
				break;
			case SearchStatus.EXPAND_RESULT_FAILED:
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()]  Search Expand result failed");
				break;
			}
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Stall for error");
			stall(0);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Exit from onGlobalSearchError()");
		}

		public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
				int status) {
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for expand");
			stall(0);
		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status : "+status);
			
			try {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList");
				globalSearchResultList = globalSearchProvider.getSearchResultList();
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Size : "+globalSearchResultList.size());
				isResults = true;
			} catch (GlobalSearchException e) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get globalSearchResultList failed. Exception : "+e.getMessage());
				isResults = false;
			}

			if (isResults) {
				
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Size : "+globalSearchResultList.size());
				for (int index = 0; index < globalSearchResultList.size(); index++) {
					
				
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Get searchResultItem");
					searchResultItem = (SearchResultItem) globalSearchResultList.elementAt(index);
					
					printGlobalSearchResult(searchResultItem);
				
				}
			}
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Stall for Retrieval");
			stall(0);
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
		}

		public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,int status) {
			
			boolean isRetrievePage = false;
			int globalSeachPageRetrieveStall = 50000;
			int count = -1;

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Inside onGlobalSearchStart()");

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Status : "+status);
			
			if (status == SearchStatus.IN_PROGRESS) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search in progress");

			}
			if (status == SearchStatus.INITIATED) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search initiated");

			}
			if (status == SearchStatus.COMPLETED) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Search completed");

			}
			if ((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED)) {

				try {
					count = globalSearchProvider.getResultCount();
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Result Count : "+count);
				} catch (GlobalSearchException e1) {
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Get Result Count fialed. Exception :  "+e1.getMessage());
				}
				
				if(count == 0){
					isResults1 = true;
				}
				if(count > 0){
					
					try {
						
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] RetrievePage First Page");
						//globalSearchProvider.setPageSize(90);
						retrievalConfig = new RetrievalConfig();
						retrievalConfig
								.setDirection(RetrievalDirection.FIRST_PAGE);

						globalSearchProvider.retrievePage(retrievalConfig);
						isRetrievePage = true;
						
					} catch (GlobalSearchException e) {
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] RetrievePage First Page failed. Exception :"+e.getMessage());
						isRetrievePage = false;
					}
					
				} else {
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Result are empty. Count : "+count);
				}
				

				if (isRetrievePage == true){
					TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Stall for RetrievePage First Page");
					stall(globalSeachPageRetrieveStall);
				}
					
			}

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Exit from onGlobalSearchStart()");
		}

		
		public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,int status) {

			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] callback");
			
			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Stall for stop");
			stall(0);
		}
	}
	
	public void printGlobalSearchResult(SearchResultItem sri){
		String contentid;
		TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Inside printGlobalSearchResult()");
		if (sri != null) {
			TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Is Collapsed: " + sri.isCollapsed());
			TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Result Attributes: " + sri.getAttributes());
			TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Relevency Score: " + sri.getRelevancyScore());
			TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Content: " + sri.getContent());

			Content content = sri.getContent();
			
			if ((content != null) && (sri.isCollapsed() != true)) {
				TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Content Source: " + content.getSource());

				 if((content.getSource() == ContentSourceType.TYPE_VOD) || (content.getSource() == ContentSourceType.TYPE_PDL)){
					 					
					ipEvent = (IPEvent) content;
					contentid = Integer.toHexString(ipEvent.getEventProgramID());
					TestLog.info("[GSAandRMD][printGlobalSearchResult()] Program Id : "+contentid);
					TestLog.info("[GSAandRMD][printGlobalSearchResult()] Asset Id : "+ipEvent.getAssetID());
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Name:  "+ ipEvent.getEventName());
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Rating: "+ ipEvent.getEventRating());
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Content: "+ ipEvent.getEventContent());
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Duration: "+ ipEvent.getEventDuration());
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Start Time: "+ ipEvent.getEventStartTime());
					stall(1*1000);
					try {
						TestLog
								.info("[XpushConvertEventConnected][printGlobalSearchResult()] MDM search started");
						manager = MetadataManager.getInstance();
						requestInfo = manager.createRequestInfo();
						
						hashtable = new Hashtable();
						
						hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), new String("24802"));//regionid
						hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID), new String("2"));//catalogid
						hashtable.put(new Integer(MetadataFilterTypes.CONTENT_ID),new String("programid://"+contentid));
						hashtable.put(new Integer(MetadataFilterTypes.CONTENT_INSTANCE_ID),new String("programid://"+contentid));
						

						paramArr = new int[1];
						paramArr[0] = MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST;
						paramBag = manager.createParamBag(paramArr);

						requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
						
						status = true;
					} catch (IllegalArgumentException e) {
						TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] IllegalArgumentException " + e.getMessage());
					} catch (MetadataException e1) {
						TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] MetadataException " + e1.getMessage());
					}

					TestLog
							.info("[XpushConvertEventConnected][printGlobalSearchResult()] Send MDM search request");
					try {
						metadataRequest = manager.createMetadataRequest(requestInfo,
								paramBag);
						metadataRequest.registerMetadataRequestListener(this);
						metadataRequest.send();
						stall(REQUEST_STALL_TIME);
					} catch (IllegalArgumentException e) {
						TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] IllegalArgumentException " + e.getMessage());
						setResult(FAIL);
					} catch (MetadataException e) {
						TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] MetadataException " + e.getMessageId());
						setResult(FAIL);
					}
					
				}else {
					TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Source "+ content.getSource());
				}
			} else {
				TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Invalid Content "+ content +" or isCollapsed : "+sri.isCollapsed());
			}
		} else {
			TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Invalid SearchItem : "+ sri);
		}
	
		TestLog.info("[XpushConvertEventConnected][printGlobalSearchResult()] Exit from printGlobalSearchResult()");
	}
	
	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;
		Locator locator = null;

		TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] statusEvent: "
				+ statusEvent);
		metadataResponse = statusEvent;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				mdList = statusEvent.getDescriptorList();

				if (mdList != null) {
					TestLog
							.info("[XpushConvertEventConnected][notifyMetadataResponse()] Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						
						for(int index=0; index<mdList.size(); index++){
							
							metadataDescriptor = (MetadataDescriptor) mdList.elementAt(index);

							try {
								relatedMaterialList = (MetadataList) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST);
								if (relatedMaterialList != null) {
									
									TestLog.info("ListSize: " + relatedMaterialList.size());
									if (relatedMaterialList.size() > 0) {
										for (int count = 0; count < relatedMaterialList.size(); count++) {
											TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] RelatedMaterial Item[" + count + "]--->");
											
											relatedMaterial = (RelatedMaterial) relatedMaterialList.get(count);
											
											TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] Displaying RelatedMaterial details--->");
											if (relatedMaterial != null) {
												
												TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] Material Classification Type: "+ relatedMaterial.getClassificationType());
												TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] Source Material: " + relatedMaterial.getContentType());
												
												if(relatedMaterial.getClassificationType() == RelatedMaterial.MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD){
													
													locator = relatedMaterial.getLocator();
													
													if(locator.getType() == Locator.LOCATOR_TYPE_LINK_EVENT){
														
														
														try {
															xtvManager = XTVManager.getInstance();
															XTVEventFilter xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
															xtvEventFilter.setLocator(locator);
															
															eventList = xtvManager.getXTVEventList(xtvEventFilter, XTVSortType.EVENT_NAME);
															
															if((eventList != null ) && (eventList.size()>0)){
																TestLog
																	.info("[XpushConvertEventConnected][notifyMetadataResponse()] EventList size is "+eventList.size());
																Event event = null;
																TestLog
																		.info("[XpushConvertEventConnected][notifyMetadataResponse()] EventList size is "+eventList.size());
																for(int i=0; i<eventList.size(); i++ ){
																	
																	event = (Event)eventList.elementAt(i);
																	
																	if(event != null){
																		TestLog
																				.info("[XpushConvertEventConnected][notifyMetadataResponse()] Name : "+event.getEventName());
																		
																	
																		TestLog
																			.info("[XpushConvertEventConnected][notifyMetadataResponse()] Got XPush at index  "+i);
																		eventLocator = (EventLocator) eventList.getEventLocatorAt(i);
																		xtvEventLocator = (XTVEventLocator) eventLocator;	
																		
																		TestLog.info("[XpushConvertEventConnected][notifyMetadataResponse()] Programid : "+xtvEventLocator.getXTVEventId());
																		
																	} else{
																		TestLog
																			.info("[XpushConvertEventConnected][notifyMetadataResponse()] Event is null");
																	}
																					
																}
															} else{
																TestLog
																.info("[XpushConvertEventConnected][notifyMetadataResponse()] Events are not found. Size is  "+eventList.size());
															}
															
															
														} catch (InvalidParameterException e) {
															TestLog
																	.info("[XpushConvertEventConnected][notifyMetadataResponse()] InvalidParameterException : "+e.getMessageId()+" "+e.getMessage());
														} catch (BookingException e) {
															TestLog
																	.info("[XpushConvertEventConnected][notifyMetadataResponse()] BookingException : "+e.getMessageId()+" "+e.getMessage());
														}
														
														
													}
													
													
												}
												
												
												
												
												
												if((eventList != null) && (eventList.size()>0)){
													TestLog
															.info("[XpushConvertEventConnected][notifyMetadataResponse()] Size : "+eventList.size());
													TestLog
															.info("[XpushConvertEventConnected][notifyMetadataResponse()] Get EventLocator");
													eventLocator = (EventLocator) eventList.getEventLocatorAt(0);
													TestLog
													.info("[XpushConvertEventConnected][notifyMetadataResponse()] eventLocator.type "+eventLocator.getType());
													/*try {
														TestLog
																.info("[XpushConvertEventConnected][notifyMetadataResponse()] Checking for conflict ");
														
														//resourceConflictManager.getConflictIdentifier(eventLocator, ConflictType.DISK_SAVE,DiskPartitionType.USER);
														
														
													} catch (ConflictException e) {
														TestLog
																.info("[XpushConvertEventConnected][notifyMetadataResponse()] ConflictException :"+e.getMessageId()+"  "+e.getMessage());
														try {
															diskEvent = xtvManager.convertEvent(eventLocator,ipEvent.getEventLocator(),BookingType.CONTENT_DOWNLOAD);
															if(diskEvent != null){
																if(diskEvent.getEventDiskPartionType() == DiskPartitionType.USER){
																	TestLog
																			.info("[XpushConvertEventConnected][notifyMetadataResponse()] I am in TestPass");
																	setResult(PASS);
																} else {
																	TestLog
																		.info("[XpushConvertEventConnected][notifyMetadataResponse()] I am in TestFail");
																	setResult(FAIL);
																}
															} else {
																TestLog
																		.info("[XpushConvertEventConnected][notifyMetadataResponse()] Disk Event is null");
																setResult(FAIL);
															}
														} catch (BookingException e1) {
															TestLog
																.info("[XpushConvertEventConnected][notifyMetadataResponse()] BookingException :"+e.getMessageId()+"  "+e.getMessage());
															setResult(FAIL);
														}
														
													} catch (IllegalArgumentException e) {
															TestLog
																	.info("[XpushConvertEventConnected][notifyMetadataResponse()] IllegalArgumentException :"+e.getMessage());
															setResult(FAIL);
													}*/
													
													
													
												} else {
													TestLog
															.info("[XpushConvertEventConnected][notifyMetadataResponse()] No Events in EventList");
												}
												
												
												
												
												
											}
										}
									}
									
									
								}
							} catch (IllegalArgumentException e) {
								TestLog
										.info("RMDTestCase50m: IllegalArgumentException "
												+ e.getMessage());
								setResult(FAIL);
							} catch (MetadataException e) {
								TestLog.info("RMDTestCase50m: MetadataException "
										+ e.getMessageId());
							}
							
						}
						
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.info("RMDTestCase50m: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
	}
}
