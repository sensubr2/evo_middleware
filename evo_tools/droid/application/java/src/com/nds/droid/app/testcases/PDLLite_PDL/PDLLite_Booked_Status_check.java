package com.nds.droid.app.testcases.PDLLite_PDL;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.IPEvent;


/**
 * Title: Test Case to check Content Status of PDL status. 
 *		
 * validation: 1) Content status of PDL asset should be Illegal before booking.
 * 2) If status is illegal, proceed with Booking the asset.
 * 3) On Succussfull booking of asset, check it's Content Status again. It should not be Illegal(Not booked).
 * 
 */


public class PDLLite_Booked_Status_check extends TestCase {
	private static final int MAX_RESULTS = 100;
	private String TN = "PDLLite_Booked_Status_check";
	private GlobalSearchProvider searchProvider;
	private IPEvent ipEvent;
//	private boolean gsaSearchComplete;
	private static final int PAGE_SIZE = 50;
	private Long baseOfferId;
	private String deliveryUri;

	private int preDownloadStatus = -1;
	private int postDownloadStatus = -1;
	private boolean isBooked = false;
	private Locator eventLoc = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		startGSASearch();
		return true;

	}

	// TRIGGER GSA SEARCH AND RETRIEVE AN IPEVENT TO PURCHASE AND BOOK.
	private void startGSASearch() {

		log(" Starting GSA search");

		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(PDLLite_PDLSuite.sortOrder);
		sortCriteria.setType(PDLLite_PDLSuite.sort);

		ContentOriginFilter[] originFilters = new ContentOriginFilter[] { ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD) };
		int[] origins = new int[] { ContentOriginType.REMOTE_NETWORK };
		originFilters[0].setOrigin(origins);

		GlobalSearchFilter searchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		searchFilter.setContentOriginFilters(originFilters);
		int resultElementType = SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
				| SearchFilter.RESULT_ELEMENT_TYPE_GROUP;
		searchFilter.setResultElementType(resultElementType);
		searchFilter.setSource(SourceType.ALL);
		searchFilter.setSearchLanguage("eng");
		searchFilter.setRegionId(PDLLite_PDLSuite.regionID);
		searchFilter.setCatalogueId(PDLLite_PDLSuite.catalogueID);
		searchFilter.setClassificationId(PDLLite_PDLSuite.classificationID);
		searchFilter.setTimeLimit(PDLLite_PDLSuite.WAIT_TIME_3_SEC);
		searchFilter.setMaxResults(MAX_RESULTS);
		searchFilter.setThreshold(5);

		GlobalSearchManager searchManager = GlobalSearchManager.getInstance();
		searchProvider = searchManager.getGlobalSearchProvider(searchFilter,
				sortCriteria, new locGlobalSearchListener());

		try {
			searchProvider.startSearch();
			// WAIT FOR 6 SEC.

		} catch (GlobalSearchException e) {

			TestLog.info(" startGSASearch :: GlobalSeachException ->errorId "
					+ e.getMessageId());
			e.printStackTrace();
		}
		log("GSA search completed");
		stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC);
	}

	private class locGlobalSearchListener implements GlobalSearchListener {

		public void onGlobalSearchClose(GlobalSearchProvider arg0, int arg1) {
			// TODO Auto-generated method stub

		}

		public void onGlobalSearchError(GlobalSearchProvider arg0, int arg1) {
			// TODO Auto-generated method stub

		}

		public void onGlobalSearchExpand(GlobalSearchProvider arg0, int arg1) {
			// TODO Auto-generated method stub

		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {
			log(" onGlobalSearchRetrieval() :: status " + status);
			try {
				GlobalSearchResultList searchResultList = globalSearchProvider
						.getSearchResultList();
				if (searchResultList != null) {
					getSearchList(searchResultList);
				} else {
					log("onGlobalSearchResultList() :: searchResultList is null ");
				}
				
				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				log(" onGlobalSearchStop() :: GlobalSearchException "
						+ e.getMessageId());
				e.printStackTrace();
			}

		}

		public void onGlobalSearchStart(
				GlobalSearchProvider globalSearchProvider, int status) {

			log(" onGlobalSearchStart() :: status " + status);

			if (status == SearchStatus.COMPLETED) {
				RetrievalConfig retrievalConfig = new RetrievalConfig();
				retrievalConfig.setSize(PAGE_SIZE);
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

				try {
					globalSearchProvider.retrievePage(retrievalConfig);
				} catch (IllegalArgumentException e) {

					e.printStackTrace();
				} catch (GlobalSearchException e) {

					e.printStackTrace();
				}
			}

		}

		public void onGlobalSearchStop(GlobalSearchProvider arg0, int arg1) {
		}

	}

	private void getSearchList(GlobalSearchResultList list) {
		log(" getSearchList :: list Size" + list.size());
		SearchResultItem resultItem = null;
		Content content = null;
		boolean eventFound = false;
		if (list.size() > 0) {
			while (list.hasNext() && !eventFound) {
				resultItem = (SearchResultItem) list.next();
				content = resultItem.getContent();
				log(" getSeachList :: content.getSource " + content.getSource());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_VOD:
					log("Source Type is PDL " + SourceType.VOD);
					ipEvent = (IPEvent) content;

					log("  IPEvent details :: name " + ipEvent.getEventName()
							+ " duration " + ipEvent.getEventDuration());
//					gsaSearchComplete = true;

					// if (ipEvent.getEventName().equals("MPEG2_HD2_1080")) {
					log("Event Found " + ipEvent.getEventName());
					eventFound = true;
					// getFECM(ipEvent);
					getContentStatus(ipEvent);
					break;
				}

			}
		} else {
			log(" getSearchList:: List is empty");
		}
	}

	/*
	 * 
	 * @param MetadataPropertyType
	 */
	private void getRMDData(IPEvent ipEvent, int propertyType) {

		log(" getRMDData:: getEventOfferes Started with property type "
				+ propertyType);

		MetadataManager metadataManager = MetadataManager.getInstance();

		Hashtable reqDataTable = new Hashtable();
		reqDataTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new Integer(PDLLite_PDLSuite.catalogueID).toString());
		reqDataTable.put(new Integer(MetadataFilterTypes.REGION_ID),
				PDLLite_PDLSuite.regionID);
		reqDataTable.put(new Integer(MetadataFilterTypes.CURRENCY), new String(
				PDLLite_PDLSuite.currency));
		reqDataTable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
				new Long(PDLLite_PDLSuite.caSystemID));
		reqDataTable.put(new Integer(MetadataFilterTypes.LOCATOR),
				ipEvent.getEventLocator());
		ParamBag reqParamBag = null;
		RequestInfo requestInfo = metadataManager.createRequestInfo();

		try {

			if (propertyType == MetadataPropertyType.PROPERTY_BASE_OFFER) {
				log("getRMDData:: CONTENT OFFER LIST");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
						reqDataTable);

				reqParamBag = metadataManager
						.createParamBag(new int[] { propertyType });

			} else if (propertyType == MetadataPropertyType.PROPERTY_CONTENT_URI) {
				log("getRMDData OFFER ID ");
				reqDataTable.put(new Integer(MetadataFilterTypes.OFFER_ID),
						baseOfferId);
				requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
						reqDataTable);

				reqParamBag = metadataManager
						.createParamBag(new int[] { propertyType });

			}
			log("getRMDData:: getRMDData Sending RMD Request");
			// Sending Metadata Request.
			MetadataRequest request = metadataManager.createMetadataRequest(
					requestInfo, reqParamBag);
			request.registerMetadataRequestListener(new localMetaDataRequestListener());
			request.send();
			stall(10000);

		} catch (IllegalArgumentException e) {
			System.out.println("getRMDData:: IllegalArgumentException ID "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			System.out.println("getRMDData:: MetadataException ID "
					+ e.getMessageId());

		}
	}

	private void getContentStatus(IPEvent event) {
		log("getContentStatus:: Setting Content Detail");
		Integer contentStatus = null;
		try {
			int propertyArr[] = new int[1];
			propertyArr[0] = MetadataPropertyType.PROPERTY_CONTENT_STATUS;

			Hashtable reqDataTable = new Hashtable();
			reqDataTable.put(new Integer(MetadataFilterTypes.LOCATOR),
					event.getEventLocator());
			RequestInfo reqInfo = MetadataManager.getInstance()
					.createRequestInfo();
			reqInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqDataTable);

			log("getContentStatus:: Getting Descriptor list.");
			MetadataDescriptorList descList = MetadataManager.getInstance()
					.getDescriptorList(reqInfo, propertyArr);
			MetadataDescriptor mdDesc = (MetadataDescriptor) descList
					.elementAt(0);
			contentStatus = (Integer) mdDesc
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_STATUS);
			if (!isBooked) {

				if (contentStatus.intValue() == ContentStatus.ILLEGAL) {
					preDownloadStatus = contentStatus.intValue();
					log("getContentStatus:: Requesting Base Offer");
					getRMDData(event, MetadataPropertyType.PROPERTY_BASE_OFFER);
				} else {
					log(" Content Status is not Illegal ");
				}
			} else {
				postDownloadStatus = contentStatus.intValue();
			}

		} catch (MetadataException e) {
			System.out.println("getContentStatus:: MetadataException "
					+ e.getMessageId());
			// e.printStackTrace();
		}
		log("getContentStatus:: END ");

	}

	private void bookAPdlEvtToDownload() {

		PlannerListener plannerListener = new PlannerListener();
		PlannerManager plannerManager = PlannerManager.getInstance();
		plannerManager.addPlannerEventListener(
				PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, plannerListener);

		log("BookAPdlEvtToDownload:: start");

		// Create Session Config Info
		PlannerDownloadSessionConfig sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
				.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);

		sesConfig
				.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
		sesConfig
				.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);

		sesConfig
				.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

		Hashtable reqTable = new Hashtable();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				ipEvent.getEventLocator());

		try {
			ipEvent.setEventURL(deliveryUri);
			log("BookAPdlEvtToDownload globalPdlIPEvent[1].getEventURL : "
					+ ipEvent.getEventURL());
		} catch (InvalidParameterException e1) {
			log("InvalidParameterException for setEventURL, e.getMessage:"
					+ e1.getMessage());
			e1.printStackTrace();
		}
		reqTable.put(new Integer(PlannerRequestParamType.IP_EVENT_INFORMATION),
				ipEvent);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.CONTENT_DOWNLOAD));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.ON_DEMAND));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(PlannerParam.BookingRecurrence.SINGLE));
		reqTable.put(
				new Integer(PlannerRequestParamType.SESSION_CONFIGURATION),
				sesConfig);

		PlannerRequestInfo plannerRequestInfo = plannerManager
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		plannerRequestInfo.setRequestParams(reqTable);
		PlannerRequest plannerRequest;
		try {
			plannerRequest = plannerManager
					.createPlannerRequest(plannerRequestInfo);

			plannerRequest.registerPlannerRequestListener(plannerListener);

			log(" BookForDownload plannerRequest.send called");
			plannerRequest.send();
			stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC);
		} catch (PlannerException e) {
			log("PlannerException for createPlannerRequest, e.getMessageID:"
					+ e.getMessageId());
			e.printStackTrace();

		}
		log(" BookForDownload end");

	}

	private void cancelBooking(Locator eventLoc) {

		log("cancelBooking:: start");
		PlannerManager plannerManager = PlannerManager.getInstance();

		Hashtable reqTable = new Hashtable();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLoc);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		PlannerRequestInfo plannerRequestInfo = plannerManager
				.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		plannerRequestInfo.setRequestParams(reqTable);
		PlannerRequest plannerRequest;
		try {
			plannerRequest = plannerManager
					.createPlannerRequest(plannerRequestInfo);
			PlannerListener plannerListener = new PlannerListener();

			plannerRequest.registerPlannerRequestListener(plannerListener);
			plannerRequest.send();
			stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC);
		} catch (PlannerException e) {
			log("cancelBooking PlannerException for createPlannerRequest, e.getMessageID:"
					+ e.getMessageId());
			e.printStackTrace();

		}
		log(" cancelBooking end");

	}

	private class PlannerListener implements PlannerRequestListener,
			PlannerEventListener {

		public void onPlannerEvent(PlannerEvent plannerEvent) {

			if (plannerEvent instanceof PlannerUpdateEvent) {
				PlannerUpdateEvent updateEvent = (PlannerUpdateEvent) plannerEvent;

				log("onPlannerEvent getBookingType = "
						+ updateEvent.getBookingType());
				
				if (BookingType.CONTENT_DOWNLOAD == updateEvent
						.getBookingType()) {
					if (PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED == updateEvent
							.getEventType()) {

						log(" onPlannerEvent ");
						eventLoc = updateEvent.getLocator();

						log(" onPlannerEvent end");
					}
				}
			}
		}

		public void onPlannerResponse(PlannerResponseEvent responseEvent) {

			log("PlannerResponse " + responseEvent.getRequestStatus());
			log("PlannerRequest TYPE :"
					+ responseEvent.getPlannerRequest().getRequestInfo()
							.getRequestType());
			PlannerRequest pRequest = null;

			TestLog.debug(TN + "onPlannerResponse start");

			pRequest = responseEvent.getPlannerRequest();
			if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS) {
				if (responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
					isBooked = true;

				} else if (responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
					log(" Booking Canceled");
					
				}
			}
			
			try {
				pRequest.destroy();
			} catch (PlannerException e) {
				e.printStackTrace();
			}
		}
	}

	private class localMetaDataRequestListener implements
			MetadataRequestListener {

		public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
			log(" notifyMetadataResponse " + responseEvent + "  status "
					+ responseEvent.getRequestStatus().getStatus());
			switch (responseEvent.getRequestStatus().getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				log(" Success :: ");
				MetadataDescriptorList list = responseEvent.getDescriptorList();
				while (list.hasNext()) {
					MetadataDescriptor descriptor = (MetadataDescriptor) list
							.next();
					Object property = null;
					log("   DESCRIPTOR LIST  size" + list.size());

					try {
						property = descriptor
								.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);

					} catch (IllegalArgumentException e) {
						log(" notifyMetadataResponse IllegalArgumentException  ");
						e.printStackTrace();
					} catch (MetadataException e) {
						log(" notifyMetadataResponse MetadataException :: ids "
								+ e.getMessageId());
					}

					if (property instanceof BaseOffer) {
						log("Base Offer Received ");

						baseOfferId = new Long(
								((BaseOffer) property).getOfferId());
						getRMDData(ipEvent,
								MetadataPropertyType.PROPERTY_CONTENT_URI);

					} else {
						try {
							property = descriptor
									.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);
							deliveryUri = ((ContentDelivery) property).getUri();
							log(" Got Delivery URl " + deliveryUri);
							bookAPdlEvtToDownload();
						} catch (IllegalArgumentException e) {
							e.printStackTrace();
						} catch (MetadataException e) {
							e.printStackTrace();
						}
					}

				}
			}
		}
	}

	public void execute() {
		log("Execute  ");
		if (isBooked) {

			getContentStatus(ipEvent);
			cancelBooking(eventLoc);
		}
	}
/*
*	postDownloadStatus  should not be Illegal(preDownloadStatus).
*
*/
	public void unInit() {
		log("unInit :: preDownloadStatus " + preDownloadStatus
				+ "  postDownloadStatus " + postDownloadStatus);
		if ((preDownloadStatus != postDownloadStatus) & preDownloadStatus != -1
				& postDownloadStatus != -1)
			setResult(PASS);
		else
			setResult(FAIL);
	}

	private void log(String log) {
		TestLog.info(TN + log);
		System.out.println(log);
	}
}
