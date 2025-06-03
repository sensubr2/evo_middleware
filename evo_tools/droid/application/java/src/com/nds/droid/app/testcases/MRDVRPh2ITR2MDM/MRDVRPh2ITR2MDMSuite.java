package com.nds.droid.app.testcases.MRDVRPh2ITR2MDM;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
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
import com.nds.epg.metadata.AudioLang;
import com.nds.epg.metadata.AwardInfo;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.ContentDRMDetails;
import com.nds.epg.metadata.ContentDelivery;
import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.CriticsReview;
import com.nds.epg.metadata.DRMDetails;
import com.nds.epg.metadata.ExtendedDescription;
import com.nds.epg.metadata.FECM;
import com.nds.epg.metadata.Genre;
import com.nds.epg.metadata.GroupInfo;
import com.nds.epg.metadata.Keyword;
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.RelatedMaterial;
import com.nds.epg.metadata.SubtitleLang;
import com.nds.epg.metadata.WebKey;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

public class MRDVRPh2ITR2MDMSuite extends Suite implements TimerListener, GlobalSearchListener {

	private final int STALL_IP_TO_ACQUIRE = 1 * 50 * 1000;
	private final int STALL_WAIT_DEVICE_DISCOVERY = 1 * 80 * 1000;
	private final int PAGE_SIZE = 10;
	
	private final int TIMER_WAIT_TIME = 10 * 1000;
	private final int TIMER_WAIT_DEVICE_DISCOVERY = 1 * 60 * 1000;
	
	private TimerManager timerManager = null;
	private IPDiagnostics ipDiagnostics = null;
	
	private GlobalSearchProvider globalSearchProvider = null;
	

	private int connectionStatus = -1;
	private int acqCount = 0;
	private int totalCount = 0;
	private int count = 0;

	private boolean ipAcquired = false;
	private boolean isDevicesDiscovered = false;
	private boolean isLocalXTVLocator = false;
	private boolean isHomeNetworkXTVLocator = false;
	private boolean isLocalSeriesXTVLocator = false;
	private boolean isHomeNetworkSereisXTVLocator = false;

	public static final int STALL_TIME = 3 * 60 * 1000;
	public static final int STALL_SEARCH_RESULT_RETRIEVAL = 1* 60 * 1000;
	public static final int STALL_GLOBAL_SEARCH = 1 * 60 * 1000;
	public static final int STALL_DISPOSE = 30 * 1000;
	public static final int STALL_WAIT_FOR_PRINT_RESULT = 1 * 60 * 1000;
	public static int STALL_CLEAR = 0;
	
	public static final int EXPLICIT = 0;
	public static final int SERIES = 1;
	public static final int MAX_RESULTS = 100;

	public static XTVEventLocator xtvEventLocator = null;
	public static XTVEventLocator localXTVLocator = null;
	public static XTVEventLocator homeNetworkXTVLocator = null;
	public static XTVEventLocator localSeriesXTVLocator = null;
	public static XTVEventLocator homeNetworkSeriesXTVLocator = null;
	
	public void init(TestCaseParam param) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][init()] Inside init()");

		//stall(5*60*1000);
		timerManager = new TimerManager();
		
		try {
			timerManager.registerTimerListener(this);
			stall(STALL_TIME);
			timerManager.setWaitTime(STALL_IP_TO_ACQUIRE);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("[MRDVRPh2ITR2MDMSuite][init()] InvalidParameterException : "
							+ e1.getMessageId());
		}

		TestLog.info("[MRDVRPh2ITR2MDMSuite][init()] Exit from init()");
	}

	public void waitTimeComplete() {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] Inside waitTimeComplete()");
		try {
			//isDevicesDiscovered = true;
			if(!isDevicesDiscovered){
				
				ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
				connectionStatus = ipDiagnostics.getIPConnectionStatus();
				TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] ConnectionStatus: "+ connectionStatus);

				if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
					ipAcquired = true;
					TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] ConnectionStatus IPAcquired");
				}
				
				if (ipAcquired == true) {
					stall(STALL_WAIT_DEVICE_DISCOVERY);
					timerManager.setWaitTime(TIMER_WAIT_DEVICE_DISCOVERY);
					isDevicesDiscovered = true;
				} else if (acqCount <= 10) {
					stall(STALL_TIME);
					timerManager.setWaitTime(TIMER_WAIT_TIME);
					acqCount++;
				}
				
				
			} else {
				
				
				GlobalSearchManager globalSearchManager = null;
				GlobalSearchFilter globalSearchFilter = null;
				SortCriteria sortCriteria = null;
				DVRFilter[] dvrFilters = null;

				globalSearchManager = GlobalSearchManager.getInstance();
				globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

				globalSearchFilter.setSource(SourceType.RECORDED);
				
				dvrFilters = new DVRFilter[2];
				
				dvrFilters[0] = DVRFilter.getDVRFilter();
				dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
				dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
				
				dvrFilters[1] = DVRFilter.getDVRFilter();
				dvrFilters[1].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
				dvrFilters[1].setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
				
				globalSearchFilter.setDVRFilters(dvrFilters);
				
				sortCriteria = new SortCriteria();
				sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
				sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
				
				globalSearchProvider = globalSearchManager.getGlobalSearchProvider(globalSearchFilter, sortCriteria, this);
				
				globalSearchProvider.startSearch();
				TestLog.info("search start ");
				
				stall(STALL_GLOBAL_SEARCH);
				
				
			}
						
			
		} catch (IPException e) {
			TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] IPException : "
							+ e.getMessage());
		} catch (GlobalSearchException e) {
			TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] GlobalSearchException : "
					+ e.getMessageId() + " : " + e.getMessage());
		}	

		TestLog.info("[MRDVRPh2ITR2MDMSuite][waitTimeComplete()] Exit from waitTimeComplete()");
		
	}

	public void unInit() {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][unInit()] Inside unInit()");

		timerManager = null;
		ipDiagnostics = null;

		if(globalSearchProvider != null){
			try {
				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info("[MRDVRPh2ITR2MDMSuite][unInit()] GlobalSearchException : "+e.getMessageId());
			}
		}
		
		globalSearchProvider = null;
		xtvEventLocator = null;
		localXTVLocator = null;
		homeNetworkXTVLocator = null;
		localSeriesXTVLocator = null;
		homeNetworkSeriesXTVLocator = null;
		
		TestLog
				.info("[MRDVRPh2ITR2MDMSuite][unInit()] Exit from unInit()");
	}

	public void printGlobalSearchResultList(
			final GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;
		if (gsResultList != null) {
			TestLog
					.info("MRDVRPh2ITR2MDMSuite :printGlobalSearchResultList :Result List size: "
							+ gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				printGlobalSearchResult(gsResult);
				size++;
			}
		}
	}
	
	public void onGlobalSearchClose(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchClose()] Status : "
				+ status);
		stall(0);
	}

	public void onGlobalSearchError(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchError()] Status : "
				+ status);
		stall(0);
	}

	public void onGlobalSearchExpand(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchExpand()] Status : "
				+ status);
		stall(0);
	}
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");

		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;
		RetrievalConfig retrievalConfig = null;
		
		int index = 0;
		
		TestLog.info(" [MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] Status is "+ status);
		try {
			
			globalSearchResultList = globalSearchProvider.getSearchResultList();

			if ((globalSearchResultList != null) && (globalSearchResultList.size() > 0)) {
				TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] Global search Result Size : "
						+ globalSearchResultList.size());
				
				//printGlobalSearchResultList(globalSearchResultList);
				
				if(!isLocalXTVLocator || !isHomeNetworkXTVLocator || !isLocalSeriesXTVLocator || !isHomeNetworkSereisXTVLocator ){
					
					for(index = 0; index < globalSearchResultList.size(); index++){
						searchResultItem = (SearchResultItem) globalSearchResultList.elementAt(index);
												
						MRDVRPh2ITR2MDMSuite.printGlobalSearchResult(searchResultItem);
						
						
						if(!isHomeNetworkXTVLocator){
							homeNetworkXTVLocator = getXtvLocatorFromGlobalSearchResult(searchResultItem, ContentOriginType.HOME_NETWORK, false);
							TestLog.info("homeNetworkXTVLocator : "+homeNetworkXTVLocator);
							if(homeNetworkXTVLocator != null){
								isHomeNetworkXTVLocator = true;
							}
						}
						
						if(!isLocalXTVLocator){
							localXTVLocator = getXtvLocatorFromGlobalSearchResult(searchResultItem, ContentOriginType.LOCAL, false);
							TestLog.info("localXTVLocator : "+localXTVLocator);
							if(localXTVLocator != null){
								isLocalXTVLocator = true;
							}
						}
						
						if(!isHomeNetworkSereisXTVLocator){
							homeNetworkSeriesXTVLocator = getXtvLocatorFromGlobalSearchResult(searchResultItem, ContentOriginType.HOME_NETWORK, true);
							TestLog
									.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] HomeNetworkSeriesXTVLocator : "+homeNetworkSeriesXTVLocator);
							if(homeNetworkSeriesXTVLocator != null){
								isHomeNetworkSereisXTVLocator = true;
							}
						}
						
						if(!isLocalSeriesXTVLocator){
							localSeriesXTVLocator = getXtvLocatorFromGlobalSearchResult(searchResultItem, ContentOriginType.LOCAL, true);
							TestLog
									.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] LocalSeriesXTVLocator : "+localSeriesXTVLocator);
							if(localSeriesXTVLocator != null){
								isLocalSeriesXTVLocator = true;
							}
						}
												
					}
					
					TestLog.info("[RetrieveAllSeriesAndRecorded][onGlobalSearchRetrieval()] index "+index);
			
			
					if((index == globalSearchResultList.size()) && (!isLocalXTVLocator || !isHomeNetworkXTVLocator || !isLocalSeriesXTVLocator || !isHomeNetworkSereisXTVLocator ) ){
						
						//TestLog.info("LocalXTVLocator : "+isLocalXTVLocator+"  HomeNetworkXTVLocator : "+isHomeNetworkXTVLocator +" LocalSeriesXTVLocator : "+isLocalSeriesXTVLocator+"HomeNetworkSereisXTVLocator : "+isHomeNetworkSereisXTVLocator);
						count +=  globalSearchResultList.size();
						//TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()]  Count : "+count +" Total Count : "+totalCount);
						if(totalCount > count){
							
							try {
								TestLog.info("[RetrieveAllSeriesAndRecorded][onGlobalSearchRetrieval()] Getting next Page Results");
								retrievalConfig = new RetrievalConfig();						
								retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
								retrievalConfig.setSize(PAGE_SIZE);
								globalSearchProvider.retrievePage(retrievalConfig);

								TestLog.info("[RetrieveAllSeriesAndRecorded][onGlobalSearchRetrieval()] : Wait for result retrieval");
								stall(STALL_SEARCH_RESULT_RETRIEVAL);
								
							} catch (GlobalSearchException e) {
								TestLog.info("[RetrieveAllSeriesAndRecorded][onGlobalSearchRetrieval()] GlobalSearchException : "
										+ e.getMessageId() + " : " + e.getMessage());
								stall(STALL_CLEAR);
							}
						
						}
						
						
					} else {
						//TestLog.info("In Else LocalXTVLocator : "+isLocalXTVLocator+"  HomeNetworkXTVLocator : "+isHomeNetworkXTVLocator +" LocalSeriesXTVLocator : "+isLocalSeriesXTVLocator+"HomeNetworkSereisXTVLocator : "+isHomeNetworkSereisXTVLocator);
						stall(STALL_CLEAR);
					}
					
				} else {
					stall(STALL_CLEAR);
				}
								
			} 
			
		
		} catch (GlobalSearchException e) {
			TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()]  GlobalSearchException : "
					+ e.getMessageId() + " : " + e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()]  IllegalArgumentException : " + e.getMessage());
		} 
		
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
	}

	public void onGlobalSearchStart(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] Inside onGlobalSearchStart()");

		RetrievalConfig retrievalConfig = null;
		boolean retrieveInitiated = false;
		
		TestLog.info(" [MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] Status is "
				+ status);

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				totalCount = globalSearchProvider.getResultCount();
				TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] Total Result Count : "+ totalCount);
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				retrievalConfig.setSize(PAGE_SIZE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] GlobalSearchException : "
						+ e.getMessageId() + " : " + e.getMessage());
			}

			TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] Is retrieval Started : "+retrieveInitiated);
			
			if (retrieveInitiated == true) {
				TestLog.info("[MRDVRPh2ITR2MDMSuite][onGlobalSearchStart()] Retrieval Started ");
				stall(STALL_SEARCH_RESULT_RETRIEVAL);
			} else {
				stall(STALL_CLEAR);
			}
		}
	}

	public void onGlobalSearchStop(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(" [MRDVRPh2ITR2MDMSuite][onGlobalSearchStop()] Status is "
				+ status);
		stall(0);
	}
	

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static void printGlobalSearchResult(final SearchResultItem resultItem) {

		XTVEventLocator xtvLoc = null;

		TestLog.info("MRDVRPh2ITR2MDMSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());
			
			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					
					printXTVEventInfo(xtvEvent);

					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("XTV Prog Id: "
									+ xtvLoc.getXTVEventId());
							
						} else {
							TestLog.info("XTV Event locator: " + xtvLoc);
							
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;

					printPDLEventInfo(pdlEvent);

					xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("PDL Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("PDL Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					GroupContent groupContent = (GroupContent) content;

					printGroupContentInfo(groupContent);

					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
		TestLog.info("printGlobalSearchResult() block end");
	}
	
	public static XTVEventLocator getXtvLocatorFromGlobalSearchResult(final SearchResultItem resultItem , int contentOrigionType, boolean isSeries) {
		
		XTVEventLocator xtvLoc = null;
		
		TestLog.info("MRDVRPh2ITR2MDMSuite :printGlobalSearchResult() block start");
		
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				
				if(content.getOrigin() == contentOrigionType){
					
					switch (content.getSource()) {
					case ContentSourceType.TYPE_RECORDED:
						XTVEvent xtvEvent = (XTVEvent) content;

						printXTVEventInfo(xtvEvent);
						if(isSeries == xtvEvent.isSeriesEvent()){
							
							xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

							if (xtvLoc != null) {
								if (content.getOrigin() == ContentOriginType.LOCAL) {
									TestLog.info("XTV Prog Id: "+ xtvLoc.getXTVEventId());
								} else {
									TestLog.info("XTV Event locator: " + xtvLoc);
								}
							} else {
								TestLog.info("NULL xtvLocator");
							}
							
						} else {
							
							xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

							if (xtvLoc != null) {
								if (content.getOrigin() == ContentOriginType.LOCAL) {
									TestLog.info("XTV Prog Id: "+ xtvLoc.getXTVEventId());
								} else {
									TestLog.info("XTV Event locator: " + xtvLoc);
								}
							} else {
								TestLog.info("NULL xtvLocator");
							}
						
						}
						
						break;

					case ContentSourceType.TYPE_DOWNLOADED:
						PDLEvent pdlEvent = (PDLEvent) content;

						printPDLEventInfo(pdlEvent);

						xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
						if (xtvLoc != null) {
							if (content.getOrigin() == ContentOriginType.LOCAL) {
								TestLog.info("PDL Prog Id: "
										+ xtvLoc.getXTVEventId());
							} else {
								TestLog.info("PDL Event locator: " + xtvLoc);
							}
						} else {
							TestLog.info("NULL xtvLocator");
						}

						break;

					case ContentSourceType.TYPE_VOD:
					case ContentSourceType.TYPE_RESTART_TV:
					case ContentSourceType.TYPE_GROUP:

						break;

					default:
						TestLog.info("Invalid content source type");
						break;
					}
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog.info("printGlobalSearchResult() block end");

		return xtvLoc;
	
	}

	public static XTVEventLocator getXtvLocatorFromGlobalSearchResult(
			final SearchResultItem resultItem , int contentOrigionType) {

		XTVEventLocator xtvLoc = null;

		TestLog
				.info("MRDVRPh2ITR2MDMSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				
				if(content.getOrigin() == contentOrigionType){
					
					switch (content.getSource()) {
					case ContentSourceType.TYPE_RECORDED:
						XTVEvent xtvEvent = (XTVEvent) content;

						printXTVEventInfo(xtvEvent);

						xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

						if (xtvLoc != null) {
							if (content.getOrigin() == ContentOriginType.LOCAL) {
								TestLog.info("XTV Prog Id: "+ xtvLoc.getXTVEventId());
							} else {
								TestLog.info("XTV Event locator: " + xtvLoc);
							}
						} else {
							TestLog.info("NULL xtvLocator");
						}

						break;

					case ContentSourceType.TYPE_DOWNLOADED:
						PDLEvent pdlEvent = (PDLEvent) content;

						printPDLEventInfo(pdlEvent);

						xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
						if (xtvLoc != null) {
							if (content.getOrigin() == ContentOriginType.LOCAL) {
								TestLog.info("PDL Prog Id: "
										+ xtvLoc.getXTVEventId());
							} else {
								TestLog.info("PDL Event locator: " + xtvLoc);
							}
						} else {
							TestLog.info("NULL xtvLocator");
						}

						break;

					case ContentSourceType.TYPE_VOD:
					case ContentSourceType.TYPE_RESTART_TV:
					case ContentSourceType.TYPE_GROUP:

						break;

					default:
						TestLog.info("Invalid content source type");
						break;
					}
				}
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog.info("printGlobalSearchResult() block end");

		return xtvLoc;

	}
	
	public static XTVEventLocator getXtvLocatorFromGlobalSearchResult(final SearchResultItem resultItem) {

		XTVEventLocator xtvLoc = null;

		TestLog
				.info("MRDVRPh2ITR2MDMSuite :printGlobalSearchResult() block start");
		if (resultItem != null) {
			TestLog.info("Is Collapsed: " + resultItem.isCollapsed());
			TestLog.info("Result Attributes: " + resultItem.getAttributes());
			TestLog.info("Relevency Score: " + resultItem.getRelevancyScore());
			TestLog.info("Content: " + resultItem.getContent());

			Content content = resultItem.getContent();
			if ((content != null) && (resultItem.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;

					printXTVEventInfo(xtvEvent);

					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();

					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("XTV Prog Id: "+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("XTV Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;

					printPDLEventInfo(pdlEvent);

					xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
					if (xtvLoc != null) {
						if (content.getOrigin() == ContentOriginType.LOCAL) {
							TestLog.info("PDL Prog Id: "
									+ xtvLoc.getXTVEventId());
						} else {
							TestLog.info("PDL Event locator: " + xtvLoc);
						}
					} else {
						TestLog.info("NULL xtvLocator");
					}

					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:

					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}
			
			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog.info("printGlobalSearchResult() block end");

		return xtvLoc;

	}

	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchStatus(int status) {

		TestLog.info("searchStatus  " + status);
		switch (status) {
		case SearchStatus.INITIATED:
			TestLog.info("searchStatus: Search INITIATED");
			break;
		case SearchStatus.IN_PROGRESS:
			TestLog.info("searchStatus: Search IN_PROGRESS");
			break;

		case SearchStatus.COMPLETED:
			TestLog.info("searchStatus: Search COMPLETED");
			break;
		case SearchStatus.RETRIEVAL_SUCCESS:
			TestLog.info("searchStatus: Search RETRIEVAL_SUCCESS");
			break;

		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("searchStatus: Search DISPOSE_SUCCESS");
			break;

		case SearchStatus.FAILED:
			TestLog.info("searchStatus: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("searchStatus: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("searchStatus: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("searchStatus: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("searchStatus: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("searchStatus: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("searchStatus: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("searchStatus: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("searchStatus: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

	private static void printXTVEventInfo(XTVEvent xtvEvent) {

		try {
			
			TestLog.info("Name: " + xtvEvent.getName());
			TestLog.info("Rating: " + xtvEvent.getEventRating());
			TestLog.info("Content: " + xtvEvent.getEventContent());
			TestLog.info("Duration: " + xtvEvent.getEventDuration());
			TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
			TestLog.info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
			TestLog.info("Star Rating: " + xtvEvent.getStarRating());
			TestLog.info("Year Of Release: " + xtvEvent.getYearOfRelease());
			TestLog.info("is series event ?? : " + xtvEvent.isSeriesEvent());
			TestLog.info("Event Viewed Status: "
					+ xtvEvent.getEventViewedStatus());
			TestLog.info("Disk storage type "
					+ xtvEvent.getEventDiskStoreType());
			TestLog.info("Event Record status : "	+ xtvEvent.getEventRecordStatus());
			TestLog.info("Event BookingTime : "
					+ xtvEvent.getEventBookingTime());
			
		} catch (BookingException e) {
			TestLog
					.info("[MRDVRPh2ITR2MDMSuite][printXTVEventInfo()] BookingException : "
							+ e.getMessageId());
		}

	}

	private static void printPDLEventInfo(PDLEvent pdlEvent) {

		try {
			
			TestLog.info("Name: " + pdlEvent.getName());
			TestLog.info("Rating: " + pdlEvent.getEventRating());
			TestLog.info("Content: " + pdlEvent.getEventContent());
			TestLog.info("Duration: " + pdlEvent.getEventDuration());
			TestLog.info("Start Time: " + pdlEvent.getEventStartTime());
			TestLog.info("Thumbnail URL: " + pdlEvent.getThumbnailURL());
			TestLog.info("Star Rating: " + pdlEvent.getStarRating());
			TestLog.info("Year Of Release: " + pdlEvent.getYearOfRelease());
			TestLog.info("is series event ?? : " + pdlEvent.isSeriesEvent());
			TestLog.info("Event Viewed Status: "
					+ pdlEvent.getEventViewedStatus());
			TestLog.info("Disk storage type "
					+ pdlEvent.getEventDiskStoreType());
			TestLog.info("Event Record status : "
					+ pdlEvent.getEventDownloadStatus());
			TestLog.info("Event Booking Time : "
					+ pdlEvent.getEventBookingTime());

		} catch (BookingException e) {
			TestLog
					.info("[MRDVRPh2ITR2MDMSuite][printPDLEventInfo()] BookingException : "
							+ e.getMessageId());
		}

	}

	private static void printGroupContentInfo(GroupContent groupContent) {
		
		TestLog.info("getEventName: " + groupContent.getTitle());
		TestLog
				.info("getNumberOfMembers: "
						+ groupContent.getNumberOfMembers());
		TestLog.info("getParentalRating: " + groupContent.getParentalRating());
		TestLog.info("getType: " + groupContent.getType());
		TestLog.info("Star Rating: " + groupContent.getStarRating());
		TestLog.info("Year Of Release: " + groupContent.getYearOfRelease());
		TestLog.info("GroupContent locator: " + groupContent.getLocator());
		TestLog.info("ParentGroupContent locatr: "
				+ groupContent.getParentLocator());
		
	}
	
	/**
	 * Method to display the BaseContent details.
	 * 
	 * @param baseContent
	 *            BaseContent object.
	 */
	public static boolean printBaseContent(BaseContent baseContent) {
		TestLog.info("Displaying BaseContent details--->");
		boolean success = false;
		if (baseContent != null) {
			TestLog.info("Locator : " + baseContent.getLocator());
			TestLog.info("Content type: " + baseContent.getType());
			TestLog.info("isAdult: " + baseContent.isAdult());
			TestLog.info("ContentSource: " + baseContent.getSource());
			TestLog.info("EventId: " + baseContent.getEventId());
			TestLog.info("ParentalRating: " + baseContent.getParentalRating());
			TestLog.info("ContentTitle: " + baseContent.getTitle());
			TestLog.info("GroupInfo: " + baseContent.getGroupInfo());
			TestLog.info("Service: " + baseContent.getService());
			TestLog.info("ContentDuration: " + baseContent.getDuration());
			TestLog.info("ContentStartTime: " + baseContent.getStartTime());
			TestLog.info("StarRating: " + baseContent.getStarRating());
			TestLog.info("AudioType: " + baseContent.getAudioType());
			TestLog.info("AspectRatio: " + baseContent.getAspectRatio());
			TestLog.info("VideoFormat: " + baseContent.getVideoFormat());
			TestLog.info("EndAvailibility: " + baseContent.getEndAvailibility());
			TestLog.info("ProductionYear: " + baseContent.getProductionYear());
			TestLog.info("ProductionLocation: "
					+ baseContent.getProductionLocation());
			TestLog.info("isCatchup: " + baseContent.isCatchup());
			if (baseContent.getUserNibbles() != null) {
				String userNibble = new String(baseContent.getUserNibbles());
				TestLog.info("UserNibble: " + userNibble);
			}
			success = true;
			success = printGroupInfo(baseContent.getGroupInfo());
			
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the GroupInfo details.
	 * 
	 * @param grpInfo
	 *            GroupInfo object.
	 */
	public static boolean printGroupInfo(GroupInfo grpInfo) {
		TestLog.info("Displaying GroupInfo details--->");
		boolean success = false;
		if (grpInfo != null) {
			TestLog.info("SeriesId: " + grpInfo.getId());
			TestLog.info("Parent Locator: " + grpInfo.getParentLocator());
			TestLog.info("GroupType: " + grpInfo.getType());
			TestLog.info("EpisodeTitle: " + grpInfo.getEpisodeTitle());
			TestLog.info("SeasonNumber: " + grpInfo.getSeasonNumber());
			TestLog.info("EpisodeNumber: " + grpInfo.getEpisodeNumber());
			TestLog.info("MemberCount: " + grpInfo.getMemberCount());
			
			success = true;
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the DRMDetails details.
	 * 
	 * @param drmFlags
	 *            DRMDetails object.
	 */
	public static boolean printDRMDetails(DRMDetails drmDetails) {
		TestLog.info("Displaying DRMDetails details--->");
		boolean success = false;
		if (drmDetails != null) {
			TestLog.info("isIPPV: " + drmDetails.isIPPV());
			TestLog.info("isOPPV: " + drmDetails.isOPPV());
			TestLog.info("isSubscription: " + drmDetails.isSubscription());
			TestLog.info("isFree: " + drmDetails.isFree());
			TestLog.info("Price: " + drmDetails.getPrice());
			TestLog.info("CurrencySymbol: " + drmDetails.getCurrencySymbol());
			TestLog.info("isISU: " + drmDetails.isISU());
			TestLog.info("rentalDuration: " + drmDetails.getRentalDuration());
			success = true;
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the ContentDRMDetails details.
	 * 
	 * @param contentDrmDetails
	 *            DRMDetails object.
	 */
	public static boolean printContentDRMFlags(ContentDRMDetails contentDrmDetails) {
		TestLog.info("Displaying ContentDRMDetails details--->");
		boolean success = false;
		if (contentDrmDetails != null) {
			success = printDRMDetails(contentDrmDetails.getDRMDetails());
			TestLog.info("OfferEndDateTime: "
					+ contentDrmDetails.getOfferEndDateTime());
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static boolean printExtendedDescription(ExtendedDescription extndDesc) {
		TestLog.info("Displaying ExtendedDescription details--->");
		boolean success = false;
		if (extndDesc != null) {
			TestLog.info("Key: " + extndDesc.getKey());
			TestLog.info("Value: " + extndDesc.getValue());
			success = true;
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the ExtendedDescription list.
	 * 
	 * @param extdDescList
	 *            MetadataList object.
	 */
	public static boolean printExtendedDescriptionList(MetadataList extdDescList) {
		TestLog.info("Displaying ExtendedDescriptionList details--->");
		boolean success = false;
		if (extdDescList != null) {
			TestLog.info("ListSize: " + extdDescList.size());
			if (extdDescList.size() > 0) {
				for (int count = 0; count < extdDescList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					success = printExtendedDescription((ExtendedDescription) extdDescList.get(count));
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the OfferDRMDetails details.
	 * 
	 * @param offerDrmDetails
	 *            DRMDetails object.
	 */
	public static boolean printOfferDRMFlags(OfferDRMDetails offerDrmDetails) {
		TestLog.info("Displaying OfferDRMDetails details--->");
		boolean success = false;
		if (offerDrmDetails != null) {
			success = printDRMDetails(offerDrmDetails.getDRMDetails());
			TestLog.info("hasFECM: " + offerDrmDetails.hasFECM());
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static boolean printMedia(Media media) {
		TestLog.info("Displaying Media details--->");
		boolean success = false;
		if (media != null) {
			TestLog.info("MediaUri: " + media.getUri());
			TestLog.info("MediaType: " + media.getType());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the MediaList details.
	 * 
	 * @param mediaList
	 *            CreditList object.
	 */
	public static boolean printMediaList(MetadataList mediaList) {
		TestLog.info("Displaying MediaList details--->");
		boolean success = false;
		if (mediaList != null) {
			TestLog.info("ListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					success = printMedia((Media) mediaList.get(count));
					
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Webkey details.
	 * 
	 * @param webKey
	 *            WebKey object.
	 */
	public static boolean printWebKey(WebKey webKey) {
		TestLog.info("Displaying WebKey details--->");
		boolean success = false;
		if (webKey != null) {
			TestLog.info("Key: " + webKey.getKey());
			TestLog.info("SourceName: " + webKey.getSourceName());
			TestLog.info("SourceLogo: " + webKey.getSourceLogo());
			TestLog.info("SourceHomePage: " + webKey.getSourceHomePage());
			TestLog.info("Uri: " + webKey.getUri());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the WebKeyList details.
	 * 
	 * @param webKeyList
	 *            WebKeyList object.
	 */
	public static boolean printWebKeyList(MetadataList webKeyList) {
		TestLog.info("Displaying WebKeyList details--->");
		boolean success = false;
		if (webKeyList != null) {
			TestLog.info("ListSize: " + webKeyList.size());
			if (webKeyList.size() > 0) {
				for (int count = 0; count < webKeyList.size(); count++) {
					TestLog.info("WebKey Item[" + count + "]--->");
					success = printWebKey((WebKey) webKeyList.get(count));
					
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the Genre details.
	 * 
	 * @param genre
	 *            Genre object.
	 */
	public static boolean printGenre(Genre genre) {
		TestLog.info("Displaying Genre details--->");
		boolean success = false;
		if (genre != null) {
			TestLog.info("Category: " + genre.getCategory());
			if (genre.getCategory() != null) {
				TestLog.info("CategoryValue: "
						+ genre.getCategory().getCategory());
				TestLog.info("CategoryMask: "
						+ genre.getCategory().getCategoryMask());
				
			}
			TestLog.info("GenreName: " + genre.getName());
			success = true;
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the GenreList details.
	 * 
	 * @param genreList
	 *            GenreList object.
	 */
	public static boolean printGenreList(MetadataList genreList) {
		TestLog.info("Displaying GenreList details--->");
		boolean success = false;
		if (genreList != null) {
			TestLog.info("ListSize: " + genreList.size());
			if (genreList.size() > 0) {
				for (int count = 0; count < genreList.size(); count++) {
					TestLog.info("Genre Item[" + count + "]--->");
					success = printGenre((Genre) genreList.get(count));
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the Credit details.
	 * 
	 * @param credit
	 *            Credit object.
	 */
	public static boolean printCredits(Credit credit) {
		TestLog.info("Displaying Credit details--->");
		boolean success = false;
		if (credit != null) {
			TestLog.info("CreditType: " + credit.getType());
			TestLog.info("PersonTitle: " + credit.getPersonTitle());
			TestLog.info("PersonGivenName: " + credit.getPersonGivenName());
			TestLog.info("PersonFamilyName: " + credit.getPersonFamilyName());
			TestLog.info("OrganisationName: " + credit.getOrganisationName());
			success = true;
			// Media List.
			try {
				success = printMediaList(credit.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the CreditList details.
	 * 
	 * @param creditList
	 *            CreditList object.
	 */
	public static boolean printCreditList(MetadataList creditList) {
		TestLog.info("Displaying CreditList details--->");
		boolean success = false;
		if (creditList != null) {
			TestLog.info("ListSize: " + creditList.size());
			if (creditList.size() > 0) {
				for (int count = 0; count < creditList.size(); count++) {
					TestLog.info("Credit Item[" + count + "]--->");
					success = printCredits((Credit) creditList.get(count));
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the ContentDelivery details.
	 * 
	 * @param contentDelivery
	 *            ContentDelivery object.
	 */
	public static boolean printContentDelivery(ContentDelivery contentDelivery) {
		TestLog.info("Displaying ContentDelivery details--->");
		boolean success = false;
		if (contentDelivery != null) {
			TestLog.info("Instance Locator: " + contentDelivery.getLocator());
			TestLog.info("Uri: " + contentDelivery.getUri());
			TestLog.info("PysicalContentId: "
					+ contentDelivery.getPysicalContentId());
			TestLog.info("KeyFileURL: " + contentDelivery.getKeyFileURL());
			TestLog.info("DeliveryType: " + contentDelivery.getDeliveryType());
			success = true;
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the ContentDeliveryList details.
	 * 
	 * @param contentDeliveryList
	 *            ContentDeliveryList object.
	 */
	public static boolean printContentDeliveryList(MetadataList contentDeliveryList) {
		TestLog.info("Displaying ContentDeliveryList details--->");
		boolean success = false;
		if (contentDeliveryList != null) {
			TestLog.info("ListSize: " + contentDeliveryList.size());
			if (contentDeliveryList.size() > 0) {
				for (int count = 0; count < contentDeliveryList.size(); count++) {
					TestLog.info("ContentDelivery Item[" + count + "]--->");
					success = printContentDelivery((ContentDelivery) contentDeliveryList.get(count));
					
					if(!success){
						break;
					}
					
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the RelatedMaterial details.
	 * 
	 * @param relatedMaterial
	 *            RelatedMaterial object.
	 */
	public static boolean printRelatedMaterial(RelatedMaterial relatedMaterial) {
		TestLog.info("Displaying RelatedMaterial details--->");
		boolean success = false;
		if (relatedMaterial != null) {
			TestLog.info("Material Classification Type: "
					+ relatedMaterial.getClassificationType());
			TestLog.info("Material Instance Locator: "
					+ relatedMaterial.getLocator());
			TestLog.info("Material ContentType: "
					+ relatedMaterial.getContentType());
			success = true;
		} else {
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the RelatedMaterialList details.
	 * 
	 * @param relatedMaterialList
	 *            RelatedMaterialList object.
	 */
	public static boolean printRelatedMaterialList(MetadataList relatedMaterialList) {
		TestLog.info("Displaying RelatedMaterialList details--->");
		boolean success = false;
		if (relatedMaterialList != null) {
			TestLog.info("ListSize: " + relatedMaterialList.size());
			if (relatedMaterialList.size() > 0) {
				for (int count = 0; count < relatedMaterialList.size(); count++) {
					TestLog.info("RelatedMaterial Item[" + count + "]--->");
					success = printRelatedMaterial((RelatedMaterial) relatedMaterialList.get(count));
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
		} else{
			success = false;
		}
		return success;
	}

	/**
	 * Method to display the AudioLang details.
	 * 
	 * @param audioLang
	 *            AudioLang object.
	 */
	public static boolean printAudioLang(AudioLang audioLang) {
		TestLog.info("Displaying AudioLang details--->");
		boolean success = false;
		if (audioLang != null) {
			TestLog.info("Audio Language: " + audioLang.getAudioLang());
			success = true;
		}
		
		return success;
	}

	/**
	 * Method to display the AudioLangList details.
	 * 
	 * @param audioLangList
	 *            AudioLangList object.
	 */
	public static boolean printAudioLangList(MetadataList audioLangList) {
		TestLog.info("Displaying AudioLangList details--->");
		boolean success = false;
		if (audioLangList != null) {
			TestLog.info("ListSize: " + audioLangList.size());
			if (audioLangList.size() > 0) {
				for (int count = 0; count < audioLangList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					success =printAudioLang((AudioLang) audioLangList.get(count));
					
					if(!success){
						success = false;
					}
					
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the AwardInfo details.
	 * 
	 * @param awardInfo
	 *            AwardInfo object.
	 */
	public static boolean printAwardInfo(AwardInfo awardInfo) {
		TestLog.info("Displaying AwardInfo details--->");
		boolean success = false;
		if (awardInfo != null) {
			TestLog.info("Award Info: " + awardInfo.getAwardInfo());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the AwardInfoList details.
	 * 
	 * @param awardInfoList
	 *            AwardInfoList object.
	 */
	public static boolean printAwardInfoList(MetadataList awardInfoList) {
		TestLog.info("Displaying AwardInfoList details--->");
		boolean success = false;
		if (awardInfoList != null) {
			TestLog.info("ListSize: " + awardInfoList.size());
			if (awardInfoList.size() > 0) {
				for (int count = 0; count < awardInfoList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					success = printAwardInfo((AwardInfo) awardInfoList.get(count));
					
					if(!success){
						break;
					}
					
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the CriticsReview details.
	 * 
	 * @param criticsReview
	 *            CriticsReview object.
	 */
	public static boolean printCriticsReview(CriticsReview criticsReview) {
		TestLog.info("Displaying CriticsReview details--->");
		boolean success = false;
		if (criticsReview != null) {
			TestLog.info("Critics Review: " + criticsReview.getCriticsReview());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the CriticsReviewList details.
	 * 
	 * @param criticsReviewList
	 *            CriticsReviewList object.
	 */
	public static boolean printCriticsReviewList(MetadataList criticsReviewList) {
		TestLog.info("Displaying CriticsReviewList details--->");
		boolean success = false;
		if (criticsReviewList != null) {
			TestLog.info("ListSize: " + criticsReviewList.size());
			if (criticsReviewList.size() > 0) {
				for (int count = 0; count < criticsReviewList.size(); count++) {
					TestLog.info("CriticsReview Item[" + count + "]--->");
					success = printCriticsReview((CriticsReview) criticsReviewList
							.get(count));
					if(!success){
						break;
					}
				}
			} else {
				success = false;
			}
			
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Keyword details.
	 * 
	 * @param keyword
	 *            Keyword object.
	 */
	public static boolean printKeyword(Keyword keyword) {
		TestLog.info("Displaying Keyword details--->");
		boolean success = false;
		if (keyword != null) {
			TestLog.info("Key word: " + keyword.getKeyword());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the KeywordList details.
	 * 
	 * @param keywordList
	 *            KeywordList object.
	 */
	public static boolean printKeywordList(MetadataList keywordList) {
		TestLog.info("Displaying KeywordList details--->");
		boolean success = false;
		if (keywordList != null) {
			TestLog.info("ListSize: " + keywordList.size());
			if (keywordList.size() > 0) {
				for (int count = 0; count < keywordList.size(); count++) {
					TestLog.info("Keyword Item[" + count + "]--->");
					success = printKeyword((Keyword) keywordList.get(count));
					
					if(!success){
						break;
					}
					
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the SubtitleLang details.
	 * 
	 * @param subtitleLang
	 *            SubtitleLang object.
	 */
	public static boolean printSubtitleLang(SubtitleLang subtitleLang) {
		TestLog.info("Displaying SubtitleLang details--->");
		boolean success = false;
		if (subtitleLang != null) {
			TestLog.info("Sub title language: "
					+ subtitleLang.getSubtitleLang());
			success = true;
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the SubtitleLangList details.
	 * 
	 * @param subtitleLangList
	 *            SubtitleLangList object.
	 */

	public static boolean printSubtitleLangList(MetadataList subtitleLangList) {
		TestLog.info("Displaying SubtitleLangList details--->");
		
		boolean success = false;
		
		if (subtitleLangList != null) {
			TestLog.info("ListSize: " + subtitleLangList.size());
			if (subtitleLangList.size() > 0) {
				for (int count = 0; count < subtitleLangList.size(); count++) {
					TestLog.info("SubtitleLangList Item[" + count + "]--->");
					success = printSubtitleLang((SubtitleLang) subtitleLangList.get(count));
					
					if(!success){
						break;
					}
					
				}
			} else {
				success = false;
			}
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Classification details.
	 * 
	 * @param classification
	 *            Classification object.
	 */
	public static boolean printClassification(Classification classification) {
		TestLog.info("Displaying Classification details--->");
		
		boolean success = false;
		
		if (classification != null) {
			TestLog.info("Classification Key: "
					+ classification.getClassificationKey());
			TestLog.info("Name: " + classification.getName());
			TestLog.info("Parental Rating: "
					+ classification.getParentalRating());
			TestLog.info("Short Name: " + classification.getShortName());
			TestLog.info("Recommendation Attributes: "
					+ classification.getRecommendationAttributes());
			TestLog.info("Type: " + classification.getType());
			TestLog.info("Is Adult: " + classification.isAdult());
			TestLog.info("Is Default: " + classification.isDefault());
			TestLog.info("Is Hidden: " + classification.isHidden());
			success = true;
			// Media list
			try {
				success = printMediaList(classification.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
				success = false;
			}
			
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the BaseOffer details.
	 * 
	 * @param baseOffer
	 *            BaseOffer object.
	 */
	public static boolean printBaseOffer(BaseOffer baseOffer) {
		TestLog.info("Displaying BaseOffer details--->");
		
		boolean success = false;
		
		if (baseOffer != null) {
			TestLog.info("Offer ID: " + baseOffer.getOfferId());
			TestLog.info("Start Date Time: " + baseOffer.getStartDateTime());
			TestLog.info("Expiry Date Time: " + baseOffer.getExpiryDateTime());
			TestLog.info("Planner Retension: "
					+ baseOffer.getPlannerRetention());
			TestLog.info("Description: " + baseOffer.getDescription());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the FECM details.
	 * 
	 * @param fecm
	 *            FECM object.
	 */
	public static boolean printFECM(FECM fecm) {
		TestLog.info("Displaying FECM details--->");
		
		boolean success = false;
		
		if (fecm != null) {
			byte[] payload = fecm.getPayload();
			TestLog.info("Pay Load: " + fecm.getPayload());
			TestLog.info("Pay Load Length: " + payload.length);

			for (int i = 0; i < payload.length; i++) {
				TestLog.info("Payload byte[" + i + "]: " + payload[i]);
			}

			String payloadStr = new String(payload);
			TestLog.info("FECM Payload(in String): " + payloadStr);
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Indivisual String properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static boolean printStringProperty(String propertyName,
			String propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		
		boolean success = false;
		
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue);
			success = true;
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the Indivisual Integer properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static boolean printIntegerProperty(String propertyName,
			Integer propertyValue) {
		
		boolean success = false;
		
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.intValue());
			success = true;
		} else {
			success = false;
		}
		
		return success;
		
	}

	/**
	 * Method to display the Indivisual Long properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static boolean printLongProperty(String propertyName, Long propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		
		boolean success = false;
		
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.longValue());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Indivisual Boolean properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static boolean printBoolProperty(String propertyName,
			Boolean propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		
		boolean success = false; 
		
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.booleanValue());
			success = true;
		} else {
			success = false;
		}
		
		return success;
	}

	/**
	 * Method to display the Property Hashtable.
	 * 
	 * @param propTable
	 *            Hashtable of property.
	 */
	public static boolean printPropertyTable(Hashtable propTable) {
		TestLog.info("Displaying Property table details--->");
		
		boolean success = false;
		
		if (propTable != null) {
			Enumeration propKeys = propTable.keys();

			while (propKeys.hasMoreElements()) {
				Integer key = (Integer) propKeys.nextElement();

				switch (key.intValue()) {
				case MetadataPropertyType.PROPERTY_BASE_CONTENT:
					success = printBaseContent((BaseContent) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SYNOPSIS:
					success = printStringProperty("Synopsis",(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS:
					success = printStringProperty("ShortSynopsis",(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LONG_SYNOPSIS:
					success = printStringProperty("LongSynopsis",(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MARKETING_MESSAGE:
					success = printStringProperty("MarketingMessage",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BROADCASTER:
					success = printStringProperty("Broadcaster",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST:
					success = printSubtitleLangList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_KEYWORD_LIST:
					success = printKeywordList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AWARD_INFO_LIST:
					success = printAwardInfoList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST:
					success = printCriticsReviewList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_COPY_PROTECTION:
					success = printIntegerProperty("CopyProtection",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_HDCP:
					success = printBoolProperty("HDCP", (Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MACROVISION:
					success = printBoolProperty("MacroVision",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST:
					success = printAudioLangList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS:
					success = printContentDRMFlags((ContentDRMDetails) (propTable
							.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AUDIO_DESCRIPTION:
					success = printBoolProperty("AudioDescription",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SCORE:
					success = printLongProperty("Score", (Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LOCATOR:
					success = printStringProperty("Locator",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_ID_EXPIRY:
					success = printLongProperty("ContentIdExpiry",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SERIES_ID_EXPIRY:
					success = printLongProperty("SeriesIdExpiry",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MIX_SOURCE:
					success = printBoolProperty("MixSource",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MIX_CONTENT_ID:
					success = printBoolProperty("MixContentId",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CREDIT_LIST:
					success = printCreditList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_WEBKEY_LIST:
					success = printWebKeyList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MEDIA_LIST:
					success = printMediaList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_COLLAPSING_LOCATOR:
					success = printStringProperty("CollapsingLocator",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_GENRE_LIST:
					success = printGenreList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST:
					success = printRelatedMaterialList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_ORDER_NUM:
					success = printLongProperty("OrderNum", (Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SUBTITLE_HOH:
					success = printBoolProperty("SubtitleHOH",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_USAGE:
					success = printIntegerProperty("Usage",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_URI:
					success = printStringProperty("ContentURI",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST:
					success = printExtendedDescriptionList((MetadataList) (propTable
							.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY:
					success = printContentDelivery((ContentDelivery) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_OBJECT_ID:
					success = printStringProperty("ObjectID",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_ASSET_ID:
					success = printStringProperty("PDLAssetId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_CATALOGUE_ID:
					success = printStringProperty("PDLCatalogueId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_GROUP_ID:
					success = printStringProperty("PDLGroupId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PROGRAMME_ID:
					success = printStringProperty("ProgrammeId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CHANNEL_NUMBER:
					success = printIntegerProperty("ChannelNumber",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CHANNEL_NAME:
					success = printStringProperty("ChannelName",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_START_DATE_TIME:
					success = printLongProperty("RecordedStartDateTime",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_STATUS:
					success = printIntegerProperty("ContentStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BOOKING_TYPE:
					success = printIntegerProperty("BookingType",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORD_STATUS:
					success = printIntegerProperty("RecordStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BOOKING_TIME:
					success = printLongProperty("BookingTime",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_SIZE:
					success = printLongProperty("RecordedSize",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LAST_PLAYBACK_POSITION:
					success = printLongProperty("LastPlaybackPosition",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_DURATION:
					success = printLongProperty("RecordedDuration",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORD_ERROR_CODE:
					success = printIntegerProperty("RecordErrorCode",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_REMIND_STATUS:
					success = printIntegerProperty("RemindStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DISK_QUOTA_NAME:
					success = printStringProperty("DiskQuotaName",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RESTRICTED_FLAG:
					success = printBoolProperty("RestrictedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PLAYING_FLAG:
					success = printBoolProperty("PlayingFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_KEEP_FLAG:
					success = printBoolProperty("KeepFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LOCKED_FLAG:
					success = printBoolProperty("LockedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_VIEWED_FLAG:
					success = printBoolProperty("ViewedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DOWNLOAD_STATUS:
					success = printIntegerProperty("DownloadStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PLAYBACK_AVAILABLE_STATUS:
					success = printBoolProperty("PlaybackAvailableStatus",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DOWNLOAD_ERROR_CODE:
					success = printIntegerProperty("DownloadErrorCode",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PURCHASE_PACKETS:
					success = printFECM((FECM) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_ESTIMATED_DISK_SIZE:
					success = printLongProperty("EstimatedDiskSize",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_IS_FULLY_VIEWED:
					success = printBoolProperty("IsFullyViewed",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MANUAL_RECORD_FREQUENCY:
					success = printIntegerProperty("ManualRecordFreq",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_OPPV_EVENT_IDENTIFIER:
					success = printStringProperty("OPPVIdentifier",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SERVICE_TYPE:
					success = printIntegerProperty("ServiceType",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_TYPE:
					success = printIntegerProperty("IPEventContentType",
							(Integer) (propTable.get(key)));
					break;
				default:
					TestLog.info("Unhandled Property Type: " + key.intValue());
					success = false;
					break;
				}
			}
		} else {
			success = false;
		}
		
		return success;
	}
	
	
	
}
