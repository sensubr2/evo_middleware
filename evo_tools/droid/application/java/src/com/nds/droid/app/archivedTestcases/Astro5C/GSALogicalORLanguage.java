package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.metadata.AudioLang;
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
import com.nds.epg.metadata.SubtitleLang;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

public class GSALogicalORLanguage extends TestCase implements GlobalSearchListener, MetadataRequestListener{

	private static int STALL_GLOBAL_SEARCH = 30 * 60 * 1000;
	private static int STALL_CLEAR = 0;
	private int STALL_SEARCH_RESULT_RETRIEVAL = 2*60*1000;
	private int STALL_MDM_REQUEST = 30*1000;

	private TestCaseParam tcp;
	
	private GlobalSearchProvider globalSearchProvider = null;
	RetrievalConfig retrievalConfig = null;
	private EventLocator xtvEventLocator = null;
	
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
		boolean isSearchStarted = false;
		String searchString;
		String language;
		
		int languageType;
		int searchField;
		int sortOrder;
		int sortType;

		tcp = param;
		
		TestLog.info("[GSALogicalORLanguageValidlanguage][init()] Get inputs");
		searchString = ParameterExtractor.getStringParamValue(tcp,"SearchString");
		language = ParameterExtractor.getStringParamValue(tcp,"Language");
		languageType = ParameterExtractor.getIntParamValue(tcp,"LanguageType");
		searchField = ParameterExtractor.getIntParamValue(tcp,"SearchField");
		sortOrder = ParameterExtractor.getIntParamValue(tcp, "SortOrder");
		sortType = ParameterExtractor.getIntParamValue(tcp, "SortType");
		
		globalSearchManager = GlobalSearchManager.getInstance();
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		globalSearchFilter.setRegionId(Astro5CSuite.REGIONID);
		globalSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
		globalSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
		globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setLanguage(languageType,language);
		globalSearchFilter.setSearchString(searchString);
		globalSearchFilter.setTimeLimit(50000);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(sortOrder);
		sortCriteria.setType(sortType);

		globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter, sortCriteria, this);
		
		try {
			globalSearchProvider.startSearch();
			isSearchStarted = true;
			stall(Astro5CSuite.GSA_SEARCH_STALL_TIME);
			TestLog.info("search start ");
		} catch (GlobalSearchException e) {
			TestLog.info("[Mrdvr_AGG_LIST_002_GSAandMDM][init()] GlobalSearchException : "
					+ e.getMessageId() + " : " + e.getMessage());
		}

		return isSearchStarted;
	}

	public void execute() {
		
	
		try {
			TestLog
					.info("[Mrdvr_AGG_LIST_002_GSAandMDM][execute()] Dispose global search provider");
			globalSearchProvider.dispose();
			stall(Astro5CSuite.STALL_GSA_DISPOSE);
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_002_GSAandMDM][execute()] GlobalSearchException while dispose(): "+ e.getMessageId());
		}
		
	}

	public void unInit() {
		
		if (isTestCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		//setResult(PASS);
		globalSearchProvider = null;
		xtvEventLocator = null;
		metadataRequest =null;
		metadataResponse = null;
		
	}

	public void onGlobalSearchClose(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Status : "
				+ status);
		stall(Astro5CSuite.CLEAR_STALL_TIME);
	}

	public void onGlobalSearchError(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "
				+ status);
		stall(Astro5CSuite.CLEAR_STALL_TIME);
	}

	public void onGlobalSearchExpand(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Status : "
				+ status);
		stall(Astro5CSuite.CLEAR_STALL_TIME);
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
		int index = 0;
		
		TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status is "
				+ status);
		try {
			
			globalSearchResultList = globalSearchProvider
					.getSearchResultList();

			TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] List Size : "+ globalSearchResultList.size());
			
			/*for( index = 0; index < globalSearchResultList.size(); index++ ){
				TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Index : "+ index);
			}
			
			if(index == globalSearchResultList.size()){
				count += globalSearchResultList.size();
				
				if(count < totalCount){
					try {
						retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
						globalSearchProvider.retrievePage(retrievalConfig);
						retrieveInitiated = true;
					} catch (GlobalSearchException e) {
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] GlobalSearchException : "
								+ e.getMessageId() + " : " + e.getMessage());
					}

					if (retrieveInitiated == true) {
						stall(STALL_SEARCH_RESULT_RETRIEVAL);
						retrieveInitiated = false;
					} else {
						stall(STALL_CLEAR);
					}
				}
			}*/
			
			if (globalSearchResultList != null) {
				TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Global search Result Size : "
						+ globalSearchResultList.size());

				metadataManager = MetadataManager.getInstance();
				requestInfo = metadataManager.createRequestInfo();
				paramArr = new int[2];
				paramArr[0] = MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST;
				paramArr[1] = MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST;
				paramBag = metadataManager.createParamBag(paramArr);
				
				searchResultItem = (SearchResultItem) globalSearchResultList
				.elementAt(0);
				//MrdvrAggregateListingSuite.printGlobalSearchResult(searchResultItem);

				if (searchResultItem != null) {
			
					//xtvEventLocator = MrdvrAggregateListingSuite.getXtvLocatorFromGlobalSearchResult(searchResultItem);
					//isTestCasePassed = true;
					if(searchResultItem.getContent().getSource() == ContentSourceType.TYPE_VOD){
						
						IPEvent ipEvent = (IPEvent) searchResultItem.getContent();
						
						xtvEventLocator = ipEvent.getEventLocator();
						
						hashtable = new Hashtable();
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Filling HAsh Table");
						hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), xtvEventLocator);
						hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(Astro5CSuite.REGIONID));//regionid
						hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID), new String(Astro5CSuite.CATALOGUEID_STRING));//catalogid
						hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID), new Long(Astro5CSuite.CASYSTEMID));//casystemid
						
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Set Request Data");
						requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
						TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Create Metadata Request");
		    			metadataRequest = metadataManager.createMetadataRequest(requestInfo,paramBag);
		    			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Register Listener");
		    			metadataRequest.registerMetadataRequestListener(this);
		    			
		    			TestLog.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Send MDM search request");
		    			metadataRequest.send();
						
					}
					
					stall(STALL_MDM_REQUEST);
				}
				
			} else {
				isTestCasePassed = false;
			}
			
		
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
				retrieveInitiated = false;
			} else {
				stall(STALL_CLEAR);
			}
		}
	}

	public void onGlobalSearchStop(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(" [GlobalSearchListenerImpl][onGlobalSearchStop()] Status is "
				+ status);
		stall(Astro5CSuite.CLEAR_STALL_TIME);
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
		MetadataList subTitleLanguageList = null;
		MetadataList audioLanguageList = null;
		AudioLang audioLang = null;
		SubtitleLang subTitleLanguage = null;
		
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
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Size: " + metadataDescriptorList.size());
					if (metadataDescriptorList.size() > 0) {
						
						try {
						
							for(int index=0; index<metadataDescriptorList.size(); index++){
								
								metadataDescriptor = (MetadataDescriptor) metadataDescriptorList.elementAt(index);



								
								TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get subtitleLanguage");
								subTitleLanguageList = (MetadataList) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST);
								if (subTitleLanguageList != null) {
									
									//setResult(PASS);
									if(subTitleLanguageList.size() > 0){
										TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] SubTitleLangauge Size :"+subTitleLanguageList.size());
										for(int i = 0; i < subTitleLanguageList.size(); i++){
									    	subTitleLanguage = (SubtitleLang)subTitleLanguageList.get(i);
									    	if(subTitleLanguage != null){
									    		TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] SubTitleLangauge : "+subTitleLanguage.getSubtitleLang());
									    	}
									    	
									    }
										
									}
								    
									
								}else {
									//setResult(FAIL);
									
									break;
								}
								
								audioLanguageList = (MetadataList) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST);
								if (audioLanguageList != null) {
									
									//setResult(PASS);
									if(audioLanguageList.size() > 0){
										TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] AudioLangauge Size :"+audioLanguageList.size());
										for(int i = 0; i < audioLanguageList.size(); i++){
									    	audioLang = (AudioLang)audioLanguageList.get(i);
									    	if(audioLang != null){
									    		TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] AudioLangauge : "+audioLang.getAudioLang());
									    	}
									    	
									    }
										
									}
								    
									
								}else {
									//setResult(FAIL);
									
									break;
								}
								
								isTestCasePassed = true;
									
							}
							
								
						} catch (IllegalArgumentException e) {
							TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] IllegalArgumentException " + e.getMessage());
							isTestCasePassed = false;
						} catch (MetadataException e) {
							TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] MetadataException "+ e.getMessageId()+" : "+e.getMessage());
							isTestCasePassed = false;
						}
						
						//TestLog.info("[StreamStateListenerImpl][notifyMetadataResponse()] Waiting for MDM Response");
						//stall(STALL_MDM_REQUEST);
						stall(Astro5CSuite.CLEAR_STALL_TIME);
						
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