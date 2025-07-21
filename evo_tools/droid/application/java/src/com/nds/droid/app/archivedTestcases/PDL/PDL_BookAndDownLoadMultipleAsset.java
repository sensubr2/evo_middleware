/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 EvoInfra         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDL_BookAndDownLoadMultipleAsset.java            
 * 	 Author				:	 AjayK                  
 * 	 Date				:	 Sep 22, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDL;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.ContentDelivery;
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
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionListener;
import com.nds.epg.session.SessionManager;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/*
 * Create GSA request to search PDL asset
 * Select required asset and put in an array
 * Based on their laocator make RMD request to get their OfferID and store in an array
 * Based on OfferID make RMD request to get Delivery URI and store in an array
 * Create a session and start downloading the assets.
 * Once download complete notification is received add next event to download.
 * 
 * Validation:-
 * 
 * No any exception should thrown
 * Total URL count should be 6
 * Total offer count should be 6
 * Total downloaded asset should be 6
 * 
 */

public class PDL_BookAndDownLoadMultipleAsset extends TestCase implements
		GlobalSearchListener, MetadataRequestListener, SessionListener {

	private static final String TN = "PDL_BookAndDownLoadMultipleAsset ";
	private static final int MAX_RESULTS = 100;
	private static final int PAGE_SIZE = 100;
	private static final int MAX_ASSET_LIST = 6;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResult;

	private IPEvent[] globalPdlIPEvent = null;
	private IPEvent[] requiredPDLEvent = null;
	private EventLocator[] requiredLocator = null;
	private long[] requiredOfferID = null;
	private String[] deliveryURI = null;

	private MetadataManager mMgr;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	private BaseOffer baseOffer;
	private Session session;
	private SessionManager sessionMangr;
	private SessionConfig sessionCfg;
	private XTVManager xtvManager;
	private PDLEvent pdlEvent;
	private BookingOptions bookingOptions;
	
	private int storeIndex = 0;
	private boolean contentURLGot;
	private boolean offerIdgot;
	private boolean noExceptionInBookingFlow;
	private int downloadIndex = 0;	
	int sStatus = -1;
	private int downloadCompleted;

	public boolean init(String sequenceId, TestCaseParam param) {

		log(TN + "init start");

		globalPdlIPEvent = new IPEvent[MAX_RESULTS];
		requiredPDLEvent = new IPEvent[MAX_ASSET_LIST];
		requiredLocator = new EventLocator[MAX_ASSET_LIST];
		requiredOfferID = new long[MAX_ASSET_LIST];
		deliveryURI = new String[MAX_ASSET_LIST];
		configureFilterAndSerachAsset();

		log(TN + "init ends");
		// Required to get all the Assets their offer and delivery url
		stall(5 * 10 * 1000);
		return true;
	}

	public void execute() {
		// To check all array asr initialized properly
		log(TN + " execute starts");
		for (int i = 0; i < MAX_ASSET_LIST; i++) {
			log(" execute, index i = " + i);
			log("execute , requiredPDLEvent = "
					+ requiredPDLEvent[i].getEventName());
			log("execute , requiredLocator = " + requiredLocator[i]);
			log("execute , requiredOfferID = " + requiredOfferID[i]);
			log("execute , deliveryURI = " + deliveryURI[i]);
		}
		bookPdlEventToDownload(requiredPDLEvent[downloadIndex]);

		log(TN + " execute ends");
		// waiting here to complete download all the assets
		stall(13 * 60 * 1000);
	}

	public void unInit() {
		boolean status = validation();
		log(TN + "status = " + status);
		cleanup();
		if (status == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	private void cleanup() {
		pdlEvent = null;
		bookingOptions = null;
		sessionCfg = null;
		session = null;
		gsFilter = null;
		gsManger = null;
		gsResult = null;
		requestInfo = null;
		globalPdlIPEvent = null;
		requiredPDLEvent = null;
		requiredLocator = null;
		if (sessionMangr != null) {
			try {
				sessionMangr.deregisterSessionListener(this);
				log(TN + "session manager listener deregistered");
				sessionMangr = null;
			} catch (InvalidParameterException e) {
				log(TN
						+ ", InvalidParameterException while deregister session listener: "
						+ e.getMessageId() + "e.getMessage: " + e.getMessage());
				e.printStackTrace();
			}

		}
	}

	private void configureFilterAndSerachAsset() {
		// configure filter and search the asset to download
		log(TN + "configSearchFiltersAndCreateSession start");
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];

		// set sort criteria
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_SORT_TITLE);
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);

		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setClassificationId(PDLSuite.classificationID);

		gsFilter.setTimeLimit(3000);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(5);
		gsManger = GlobalSearchManager.getInstance();

		gsProvider = gsManger.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);
		try {
			log(TN + "startSearch called");
			gsProvider.startSearch();
		} catch (GlobalSearchException e) {
			log(TN + ", GlobalSearchException while startSearch: "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();
		}
		log(TN + "configSearchFiltersAndCreateSession end");
	}

	private void bookPdlEventToDownload(IPEvent ipEvent) {
		log(TN + "bookPdlEventToDownload, start");

		sessionMangr = SessionManager.getInstance();
		log(TN + "bookPdlEventToDownload, registerSessionListener called");
		try {
			sessionMangr.registerSessionListener(this);
			xtvManager = XTVManager.getInstance();
		} catch (InvalidParameterException e) {
			log(TN
					+ ", InvalidParameterException while register session listener: "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();
		}
		try {

			// set delivery URL
			log(TN + "bookPdlEventToDownload, setEventURL called, URL = "
					+ deliveryURI[downloadIndex]);
			if (deliveryURI[downloadIndex] != null) {
				ipEvent.setEventURL(deliveryURI[downloadIndex]);
			}
			// set catalogueID
			log(TN
					+ "bookPdlEventToDownload, setEventCatalogID called, catalogueID = "
					+ PDLSuite.catalogueID);
			ipEvent.setEventCatalogID(PDLSuite.catalogueID);

			// set booking option and add event for booking
			bookingOptions = BookingOptions.getBookingOptions();

			EventLocator xtvEvtLoc = null;

			log(TN + "bookPdlEventToDownload, setting booking options");
			bookingOptions.setProgressivePlaybackOption(true);
			bookingOptions.setBookingType(BookingType.CONTENT_DOWNLOAD);
			bookingOptions
					.setOfferType(BookingOptions.PURCHASED_OFFER_TYPE_NONE);

			log(TN + "bookPdlEventToDownload, ip event name = "
					+ ipEvent.getEventName());
			log(TN + "bookPdlEventToDownload, ip event duration = "
					+ ipEvent.getEventDuration());
			log(TN + "bookPdlEventToDownload, iP event rating = "
					+ ipEvent.getEventRating());
			log(TN
					+ "bookPdlEventToDownload, xtvManager.addEventBooking called");
			xtvEvtLoc = xtvManager.addEventBooking(ipEvent, bookingOptions);

			log(TN + "bookPdlEventToDownload, addEventBooking, xtvEvtLoc = "
					+ xtvEvtLoc);

			log(TN + "bookPdlEventToDownload, xtvManager.getXTVEvent called");
			pdlEvent = (PDLEvent) xtvManager.getXTVEvent(xtvEvtLoc);

			log(TN + "bookPdlEventToDownload, PDL event name = "
					+ pdlEvent.getName());
			log(TN + "bookPdlEventToDownload, PDL event duration = "
					+ pdlEvent.getEventDuration());
			log(TN + "bookPdlEventToDownload, PDL event descriptor = "
					+ pdlEvent.getEventDescription());
			log(TN + "bookPdlEventToDownload, PDL event rating = "
					+ pdlEvent.getEventRating());

			log(TN
					+ "bookPdlEventToDownload, xtvManager.commitEventBooking called");
			xtvManager.commitEventBooking(pdlEvent.getEventLocator(),
					BookingCommitOptions.IGNORE_DISK_CONFLICT);

			// configure session
			sessionCfg = SessionConfig.getSessionConfig();

			if (sessionCfg != null) {
				log(TN + "bookPdlEventToDownload, setStartType called");
				sessionCfg.setStartType(SessionConfig.START_TYPE_IMMEDIATE);
			} else {
				log(TN + "bookPdlEventToDownload, sessionCfg is null !!!!!");
			}

			// queue option
			log(TN + "bookPdlEventToDownload, setQueueOption called");
			sessionCfg.setQueueOption(SessionConfig.QUEUE_OPTION_ADD_TO_BOTTOM);

			log(TN + "bookPdlEventToDownload, setXTVEventLocator called");
			sessionCfg.setXTVEventLocator((XTVEventLocator) pdlEvent
					.getEventLocator());

			log(TN
					+ "bookPdlEventToDownload, createSession called >>>>>>>>>>>>>>>>>>>>");
			session = sessionMangr.createSession(sessionCfg);

			if (session != null) {
				log(TN
						+ "bookPdlEventToDownload, session.start called >>>>>>>>>>>>>>>>>>>>>>");
				session.start(Session.START_OPTION_START_NOW);

			} else {
				log(TN
						+ "bookPdlEventToDownload, createSession returned with NULL session !!!!!");
			}
			noExceptionInBookingFlow = true;
		} catch (InvalidParameterException e) {
			log(TN
					+ "bookPdlEventToDownload, !!!!! InvalidParameterException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log(TN + "bookPdlEventToDownload, !!!!! BookingException = "
					+ e.getMessage() + "Id = " + e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log(TN
					+ "bookPdlEventToDownload, !!!!! IllegalArgumentException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			log(TN + "bookPdlEventToDownload, !!!!! InvalidLocatorException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (SessionException e) {
			log(TN + "bookPdlEventToDownload, !!!!! SessionException = "
					+ e.getMessage() + "ID = " + e.getExceptionId());
			e.printStackTrace();
		}

		log(TN + "bookPdlEventToDownload, end");
	}

	private void log(String msg) {
		TestLog.info(" : " + msg);
	}

	private boolean validation() {
		log(TN + " validation ,storeIndex = " + storeIndex);
		for (int i = 0; i < storeIndex; i++) {
			log(TN + "validation,  requiredOfferID [" + storeIndex + "] = "
					+ requiredOfferID[i]);
			log(TN + " validation, deliveryURI [" + storeIndex + "] = "
					+ deliveryURI[i]);
		}
		log(TN + " downloadCompleted = " + downloadCompleted);
		log(TN + " downloadIndex = " + downloadIndex);
		if (storeIndex == MAX_ASSET_LIST && downloadIndex == MAX_ASSET_LIST
				&& downloadCompleted == MAX_ASSET_LIST) {
			return true;
		} else {
			return false;
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		log(TN + "notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

			if (reqStatus != null) {
				log(TN + "notifyMetadataResponse, reqStatus.getStatus = "
						+ reqStatus.getStatus());

				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					// Get the metadatadescriptor list.
					mdList = responseEvent.getDescriptorList();
					if (mdList != null) {
						log(TN + "notifyMetadataResponse, mdList.Size = "
								+ mdList.size());
						if (mdList.size() > 0) {
							try {
								metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(0);
								if (offerIdgot == false) {
									log(TN
											+ "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
									// offer id
									getOfferIdMetadata(metadataDescriptor);
								} else if (offerIdgot == true) {
									log(TN
											+ "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
									// delivery id
									getDeliveryUrlMetadata(metadataDescriptor);
								}

							} catch (IllegalArgumentException e) {
								log(TN
										+ "notifyMetadataResponse, !!!!! IllegalArgumentException = "
										+ e.getMessage());
							}
						} else {
							log(TN
									+ "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
						}
					} else {
						log(TN + "notifyMetadataResponse, mdList is null !!!!!");
					}
					break;

				case MetadataRequestStatus.FAILURE:
					log(TN
							+ "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.PARTIAL:
					log(TN
							+ "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.TIMEDOUT:
					log(TN
							+ "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				default:
					log(TN
							+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;
				}
			} else {
				log(TN + "notifyMetadataResponse, reqStatus is null !!!!!");
			}
		} else {
			log(TN + "notifyMetadataResponse, responseEvent is null !!!!!");
		}

		log(TN + "notifyMetadataResponse, end");
	}

	private void getDeliveryUrlMetadata(MetadataDescriptor metadataDescriptor2) {
		ContentDelivery deliveryList = null;

		log(TN + "getDeliveryUrlMetadata, start");

		try {
			deliveryList = (ContentDelivery) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);

			if (deliveryList != null) {
				log(TN
						+ "getDeliveryUrlMetadata, deliveryList.getDeliveryType = "
						+ deliveryList.getDeliveryType());
				deliveryURI[storeIndex] = deliveryList.getUri();
				contentURLGot = true;

				log(TN + "getDeliveryUrlMetadata, deliveryList getUri = "
						+ deliveryList.getUri() + ", contentURLGot = "
						+ contentURLGot);

				log(TN
						+ "getDeliveryUrlMetadata, cleanupRmdDeliveryURLQuery called");
				cleanupRmdDeliveryURLQuery();

				if (storeIndex < MAX_ASSET_LIST) {
					log(TN + "locatorIndex  = " + storeIndex);
					storeIndex++;
					offerIdgot = false;
					performRmdQueryToGetOfferID(requiredLocator[storeIndex]);
				}

			} else {
				log(TN + "getDeliveryUrlMetadata, deliveryList is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log(TN
					+ "IllegalArgumentException on getProperty for delivery url !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN
					+ "MetadataException on getProperty for delivery url !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log(TN + "getDeliveryUrlMetadata, end");
	}

	private void cleanupRmdDeliveryURLQuery() {
		log(TN + "cleanupRmdDeliveryURLQuery, start");

		cleanupRmdQuery();

		log(TN + "cleanupRmdDeliveryURLQuery, end");

	}

	private void getOfferIdMetadata(MetadataDescriptor metadataDescriptor) {
		try {
			baseOffer = (BaseOffer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			offerIdgot = true;
			requiredOfferID[storeIndex] = baseOffer.getOfferId();
			cleanupOfferRequest();
			log(TN
					+ "getOfferIdMetadata, performRmdQueryToGetContentUrl called");
			performRmdQueryToGetContentUrl();

		} catch (IllegalArgumentException e) {
			log(TN + "getOfferIdMetadata, IllegalArgumentException "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "getOfferIdMetadata, MetadataException "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	private void performRmdQueryToGetContentUrl() {
		log(TN + "performRmdQueryToGetContentUrl, start");
		log(TN + "performRmdQueryToGetContentUrl, gOfferId = "
				+ requiredOfferID[storeIndex]);
		log(TN + "performRmdQueryToGetContentUrl, locatorIndex = " + storeIndex);

		if (requiredLocator[storeIndex] != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log(TN + "performRmdQueryToGetContentUrl, regionID = "
					+ PDLSuite.regionID);
			log(TN + "performRmdQueryToGetContentUrl, catalogueID = "
					+ PDLSuite.catalogueID);
			log(TN + "performRmdQueryToGetContentUrl, currency = "
					+ PDLSuite.currency);
			log(TN + "performRmdQueryToGetContentUrl, ca_system_id = "
					+ PDLSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					requiredLocator[storeIndex]);
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					requiredOfferID[storeIndex]));

			try {
				log(TN
						+ "performRmdQueryToGetContentUrl, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;

				log(TN
						+ "performRmdQueryToGetContentUrl, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN
						+ "performRmdQueryToGetContentUrl, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log(TN
						+ "performRmdQueryToGetContentUrl, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log(TN
						+ "performRmdQueryToGetContentUrl, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN
						+ "performRmdQueryToGetContentUrl, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN
						+ "performRmdQueryToGetContentUrl, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log(TN
					+ "performRmdQueryToGetContentUrl, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetContentUrl, end");
	}

	private void cleanupOfferRequest() {
		log(TN + "cleanupOfferRequest, start");
		cleanupRmdQuery();
		log(TN + "cleanupOfferRequest, end");
	}

	private void cleanupRmdQuery() {
		log(TN + "cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				log(TN + "cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
				metadataRequest = null;
			} catch (MetadataException e) {
				log(TN
						+ "cleanupRmdQuery, !!!!! MetadataException on destroy = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

		if (paramBag != null) {
			log(TN + "cleanupRmdQuery, parambag.destroy called");
			paramBag.destroy();
		}

		mMgr = null;		
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataDescriptor = null;

		log(TN + "cleanupRmdQuery, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStart start" + ", status: " + status);

		if (status == SearchStatus.COMPLETED) {
			log(TN + "onGlobalSearchStart: Search COMPLETED");
			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log(TN + "onGlobalSearchStart: totalResultCount: "
						+ totalResultCount);

				if (totalResultCount > 0) {

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					log(TN + "onGlobalSearchStart: retrievalConfig is called");
					globalSearchProvider.retrievePage(retrievalConfig);
					log(TN
							+ "onGlobalSearchStart: retrievalConfig call successfully completed");
				} else {
					log(TN + "onGlobalSearchStart: ZERO result count "
							+ totalResultCount);
					try {
						gsProvider.stopSearch();
						log(TN
								+ "onGlobalSearchStop, gsProvider.dispose called");
						gsProvider.dispose();
					} catch (GlobalSearchException e) {
						log(TN
								+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
								+ e.getMessage());
						e.printStackTrace();
					}
				}

			} catch (GlobalSearchException e) {
				log(TN
						+ "onGlobalSearchStart: GlobalSearchException : while getResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN
						+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose start" + ", status: " + status);

	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResultsOne;

		log(TN + "onGlobalSearchRetrieval start" + ", status: " + status);

		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException : getSearchResultList"
					+ e.getMessageId());
		}
		log(TN + "onGlobalSearchRetrieval, gsResult.size: " + gsResult.size());
		if ((gsResult != null) && (gsResult.size() > 0)) {

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);

				if (gsResultsOne != null) {
					Content content = gsResultsOne.getContent();

					if (content != null) {
						log(TN + "onGlobalSearchRetrieval"
								+ " Content Source: " + content.getSource());

						switch (content.getSource()) {

						case ContentSourceType.TYPE_VOD:
							log(TN + "onGlobalSearchRetrieval"
									+ "ContentSourceType.TYPE_VOD");
							try {
								IPEvent event = (IPEvent) content;
								globalPdlIPEvent[i] = event;

								log(" ");

								if (null != event.getEventName()) {

									log(TN + "event  index: " + i + " Name: "
											+ event.getEventName());
									log(TN
											+ "global index: "
											+ i
											+ " Name: "
											+ globalPdlIPEvent[i]
													.getEventName());
									log(TN
											+ "eventt Duration : "
											+ (event.getEventDuration() / (60 * 1000))
											+ " mins");
								}
								log(" ");
							} catch (Exception e) {
								log(TN + "onGlobalSearchRetrieval "
										+ "execption onGlobalSearchRetrieval "
										+ e.getMessage());
								e.printStackTrace();
							}
							break;

						default:
							log(TN + "onGlobalSearchRetrieval "
									+ "Invalid content source type: "
									+ content.getSource());
							break;
						}
					}
				} else {
					log(TN + "onGlobalSearchRetrieval " + "NULL gsResultsOne ");
				}
			}
		}
		for (int index = 0; index < PDLSuite.multiBookingAssets.length; index++) {
			for (int i = 0; i < gsResult.size(); i++) {
				if (globalPdlIPEvent[i].getEventName() == PDLSuite.multiBookingAssets[index]) {
					requiredPDLEvent[index] = globalPdlIPEvent[i];
					requiredLocator[index] = globalPdlIPEvent[i]
							.getEventLocator();
					log(TN + " requiredPDLEvent[index] name = "
							+ requiredPDLEvent[index].getEventName());
					log(TN
							+ " requiredPDLEvent[index] Locator = "
							+ requiredPDLEvent[index].getEventLocator()
									.getType());

				}
			}
		}
		if (requiredLocator[storeIndex] != null) {
			log(TN + " starts RMD Query for offer and content url");
			performRmdQueryToGetOfferID(requiredLocator[storeIndex]);
		}

	}

	private void performRmdQueryToGetOfferID(EventLocator eventLocator) {
		log(TN + "performRmdQueryToGetOfferID, start");
		log(TN + "performRmdQueryToGetOfferID, gEventLoc = " + eventLocator);

		if (eventLocator != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log(TN + "performRmdQueryToGetOfferID, regionID = "
					+ PDLSuite.regionID);
			log(TN + "performRmdQueryToGetOfferID, catalogueID = "
					+ PDLSuite.catalogueID);
			log(TN + "performRmdQueryToGetOfferID, currency = "
					+ PDLSuite.currency);
			log(TN + "performRmdQueryToGetOfferID, ca_system_id = "
					+ PDLSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					eventLocator);

			try {
				log(TN + "performRmdQueryToGetOfferID, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

				log(TN + "performRmdQueryToGetOfferID, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN
						+ "performRmdQueryToGetOfferID, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log(TN
						+ "performRmdQueryToGetOfferID, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log(TN
						+ "performRmdQueryToGetOfferID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN
						+ "performRmdQueryToGetOfferID, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN
						+ "performRmdQueryToGetOfferID, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log(TN
					+ "performRmdQueryToGetOfferID, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetOfferID, end");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			log(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			log(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "onGlobalSearchStop, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start, status = " + status);
	}

	public void sessionStatusChanged(Session session,
			SessionStatus sessionStatus) {
		log(TN + "sessionStatusChanged, start <<<<<<<<<<<<<<<<<<<<<<<<<");

		printSessionStatus(sessionStatus);

		if ((sessionStatus.getSessionStatus() == SessionStatus.DESTROYED)
				&& (noExceptionInBookingFlow == true)) {
			
			cleanupBooking();
			if (downloadIndex < MAX_ASSET_LIST) {
				downloadIndex++;
				log("downloadIndex = " + downloadIndex);
				bookPdlEventToDownload(requiredPDLEvent[downloadIndex]);
			}
		}

		log(TN + "sessionStatusChanged, end");
	}

	private void cleanupBooking() {
		pdlEvent = null;
		bookingOptions = null;
		sessionCfg = null;
	}

	private void printSessionStatus(SessionStatus sessionStatus) {
		log(TN + "printSessionStatus, sessionStatus = "
				+ sessionStatus.getSessionStatus());

		if (sStatus == sessionStatus.getSessionStatus()) {
			return;
		}
		sStatus = sessionStatus.getSessionStatus();
		switch (sessionStatus.getSessionStatus()) {
		case SessionStatus.PENDING:
			log(TN + "printSessionStatus, SessionStatus.PENDING = "
					+ SessionStatus.PENDING);
			break;

		case SessionStatus.STARTED:
			log(TN + "printSessionStatus, SessionStatus.STARTED = "
					+ SessionStatus.STARTED);
			break;

		case SessionStatus.STOPPED:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.STOPPED = "
					+ SessionStatus.STOPPED);
			break;

		case SessionStatus.DOWNLOAD_PROGRESS:
			log(TN + "printSessionStatus, SessionStatus.DOWNLOAD_PROGRESS = "
					+ SessionStatus.DOWNLOAD_PROGRESS);
			break;

		case SessionStatus.ERROR_OCCURED:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.ERROR_OCCURED = "
					+ SessionStatus.ERROR_OCCURED);
			break;

		case SessionStatus.WAITING_FOR_RETRY:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.WAITING_FOR_RETRY = "
					+ SessionStatus.WAITING_FOR_RETRY);
			break;

		case SessionStatus.RETRY_ATTEMPT:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.RETRY_ATTEMPT = "
					+ SessionStatus.RETRY_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_COMPLETED:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.TRANSFER_COMPLETED = "
					+ SessionStatus.TRANSFER_COMPLETED);

			break;

		case SessionStatus.DESTROYED:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.DESTROYED = "
					+ SessionStatus.DESTROYED);
			break;

		case SessionStatus.REDIRECT_ATTEMPT:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.REDIRECT_ATTEMPT = "
					+ SessionStatus.REDIRECT_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_SUMMARY:
			sStatus = -1;
			log(TN + "printSessionStatus, SessionStatus.TRANSFER_SUMMARY = "
					+ SessionStatus.TRANSFER_SUMMARY);
			downloadCompleted++;
			break;

		default:
			sStatus = -1;
			log(TN + "printSessionStatus, default value !!!!!");
			break;

		}
	}

}
