/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Limited.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC DROID
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   OTTDrmVodSuite.java
 *  Author                  :   MANJUNATH
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import java.util.Hashtable;

import com.nds.core.Environment;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.VideoGuardDiagnostics;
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
import com.nds.epg.metadata.BaseOffer;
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.IPEvent;

/**
 * 
 *
 *
 *
 *
 *
 *
 *
 */
public class OTTDrmVodSuite extends Suite implements TimerListener,
		MetadataRequestListener, GlobalSearchListener {
	public static Locator drmHepLocator1;
	public static long drmHepOfferID1;
	public static Locator drmHepLocator2;
	public static long drmHepOfferID2;
	public static Locator drmHepLocator3;
	public static long drmHepOfferID3;
	public static Locator drmfreeLocator1;
	public static long drmfreeOfferID1;
	public static Locator drmfreeLocator2;
	public static long drmfreeOfferID2;
	public static Locator nonDrmLocator1;
	public static long nonDrmOfferID1;
	public static Locator nonDrmLocator2;
	public static long nonDrmOfferID2;

	public static Long boxChipId;
	public static GlobalSearchResultList gsaResult;
	public static int contentDuration;
	
	public static final int DRM_SERVICE = 3;
	public static final int IP_SERVICE = 1;
	public static final int SAT_FTA_SRVC = 102;
	public static final int SAT_CA_SRVC = 106;
	public static final int INVALID_VALUE = 10;

	public static final int SRVC_INDX_OTT_DRM = 13;

	public static final int PAGE_SIZE     		= 7;
	public static final int STALL_60_SECS 		= 60 * 1000;
	public static final int STALL_30_SECS 		= 15 * 1000;
	public static final int STALL_2_MINS  		= 2 * 60 * 1000;
	public static final int STALL_2_SECS  		= 2 * 1000;
	public static final int STALL_ZERO   		= 0;
	public static final int JUMP_2MIN 			= 60 * 1000;
	public static final int JUMP_1MIN 			= 30 * 1000;
	public static final int STREAM_SPEED_PAUSE  = 0;
	public static final int STREAM_SPEED_NORMAL = 1000;

	private String className = "OTTDrmVodSuite: ";
	private TimerManager timerManager = null;
	private ServiceSelector serviceSelector = new ServiceSelector();
	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private int[] paramArr = new int[1];
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	private static String catlougeIDValue;
	private static String classificationIDValue;
	private boolean bouqetstatus;
	private boolean catIDstatus;
	private boolean baseofferMDM;
	private int count = 0;
	private Locator currLocator = null;
	private BaseOffer baseOffer = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchManager gsManager;
	private GlobalSearchResultList gsResultList;
	private RetrievalConfig retrievalConfig;
	private boolean retrieveInitiated;
	private int getDuration;

	private final int GET_MDM_CATALOGUE_ID     = 1;
	private final int GET_MDM_CLASSIFICATON_ID = 2;
	private final int GET_MDM_CONTENT_DETAILS1 = 3;
	private final int GET_MDM_CONTENT_DETAILS2 = 4;
	private final int GET_MDM_CONTENT_DETAILS3 = 5;
	private final int GET_MDM_CONTENT_DETAILS4 = 6;
	private final int GET_MDM_CONTENT_DETAILS5 = 7;
	private final int GET_MDM_CONTENT_DETAILS6 = 8;
	private final int GET_MDM_CONTENT_DETAILS7 = 9;
	private final int COMPLETED_ALL = 10;
	private int nextStatus = GET_MDM_CATALOGUE_ID;

	public void init(TestCaseParam param) {
		TestLog.info(className + "Inside Init()");

		try {
			serviceSelector.tuneToChannel(3);
			TestLog.info(className
					+ "Tuning to DRM service before start testcases");
		} catch (IllegalArgumentException e) {
			TestLog.info(className
					+ "!!!!! tuneToChannel() FAILED, IllegalArgumentException"
					+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info(className
					+ "!!!!! tuneToChannel() FAILED, ServiceNotFoundException"
					+ e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info(className
					+ "!!!!! tuneToChannel() FAILED, InvalidLocatorException"
					+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info(className
					+ "!!!!! tuneToChannel() FAILED, StreamException"
					+ e.getMessage());
		}

		try {
		timerManager = new TimerManager();
		
			timerManager.registerTimerListener(this);
			boxChipId = getBoxChipID();
			
			stall(STALL_2_MINS);
			timerManager.setWaitTime(30 * 1000);
		} catch (InvalidParameterException e1) {
			TestLog
					.info(className
							+ "!!!!! registerTimerListener(), InvalidParameterException: "
							+ e1.getMessageId());
		} 
		}

	public void waitTimeComplete() {
		switch (nextStatus) {
			/* get catalogue-id from MDM query */
		case GET_MDM_CATALOGUE_ID: {
			requestForCatalogueId();
					nextStatus = GET_MDM_CLASSIFICATON_ID;
		}
		break;
			
			/* get classification-id from MDM query */
		case GET_MDM_CLASSIFICATON_ID: {
			requestForClassificationId();
			nextStatus = GET_MDM_CONTENT_DETAILS1;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS1: {
			requestForContentDetails("Movie_000012");
			nextStatus = GET_MDM_CONTENT_DETAILS2;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS2: {
			drmHepLocator1 = currLocator;
			drmHepOfferID1 = baseOffer.getOfferId();

			requestForContentDetails("Movie_000026");
			nextStatus = GET_MDM_CONTENT_DETAILS3;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS3: {
			drmHepLocator2 = currLocator;
			drmHepOfferID2 = baseOffer.getOfferId();

			requestForContentDetails("Movie_000009");
			nextStatus = GET_MDM_CONTENT_DETAILS4;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS4: {
			drmHepLocator3 = currLocator;
			drmHepOfferID3 = baseOffer.getOfferId();

			requestForContentDetails("Gravity"); // "Salinger-Part:3");
			nextStatus = GET_MDM_CONTENT_DETAILS5;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS5: {
			drmfreeLocator1 = currLocator;
			drmfreeOfferID1 = baseOffer.getOfferId();
			gsaResult = gsResultList;
			contentDuration = getDuration;

			requestForContentDetails("Salinger-Part:3");
			nextStatus = GET_MDM_CONTENT_DETAILS6;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS6: {
			drmfreeLocator2 = currLocator;
			drmfreeOfferID2 = baseOffer.getOfferId();

			requestForContentDetails("A Few Good Men");
			nextStatus = GET_MDM_CONTENT_DETAILS7;
		}
		break;

		/* get offer-id and locator values from GSA & MDM queries */
		case GET_MDM_CONTENT_DETAILS7: {
			nonDrmLocator1 = currLocator;
			nonDrmOfferID1 = baseOffer.getOfferId();

			requestForContentDetails("A Few Good Men");
			nextStatus = COMPLETED_ALL;
		}
		break;

		/* Got all values that required for testcases */
		case COMPLETED_ALL: {
			nonDrmLocator2 = currLocator;
			nonDrmOfferID2 = baseOffer.getOfferId();

			TestLog.info(className + "<<< COMPLETED_ALL >>>");

			TestLog.info(className + "boxChipId		: " + boxChipId);

			TestLog.info(className + "drmHepLocator1	: " + drmHepLocator1);
			TestLog.info(className + "drmHepOfferID1	: " + drmHepOfferID1);

			TestLog.info(className + "drmHepLocator2	: " + drmHepLocator2);
			TestLog.info(className + "drmHepOfferID2	: " + drmHepOfferID2);

			TestLog.info(className + "drmHepLocator3	: " + drmHepLocator3);
			TestLog.info(className + "drmHepOfferID3	: " + drmHepOfferID3);

			TestLog.info(className + "drmfreeLocator1	: " + drmfreeLocator1);
			TestLog.info(className + "drmfreeOfferID1	: " + drmfreeOfferID1);

			TestLog.info(className + "drmfreeLocator2	: " + drmfreeLocator2);
			TestLog.info(className + "drmfreeOfferID2	: " + drmfreeOfferID2);

			TestLog.info(className + "nonDrmLocator1	: " + nonDrmLocator1);
			TestLog.info(className + "nonDrmOfferID1	: " + nonDrmOfferID1);

			TestLog.info(className + "nonDrmLocator2	: " + nonDrmLocator2);
			TestLog.info(className + "nonDrmOfferID2	: " + nonDrmOfferID2);

			stall(0);
		}
		break;
		}
					}

	public void unInit() {
					}
					
	private Long getBoxChipID() {
		VideoGuardDiagnostics dig = null;
		Long chipId = null;
		final int bitCount = 8;
		final short byteMaxValue = (short) 0xFF;

		try {
			dig = DiagnosticsManager.getInstance().getVideoGuardDiagnostics();
			byte[] b = dig.getCaChipId();
			long value = 0;

			for (int i = 0, j = b.length - 1; i < b.length; i++, j--) {
				value |= (b[i] & byteMaxValue) << (bitCount * j);
			}
			chipId = new Long(value);
		} catch (DiagnosticsException e) {
			TestLog.info(className + "!!!!! getBoxChipID:" + e.getMessageId());
				}

		TestLog.info(className + "<<< chipId >>> " + chipId);

		return chipId;
	}

	public void requestForCatalogueId() {
		int bouqetId = 0;
					
		TestLog
				.info(className
						+ "requestForCatalogueId: MDM query is started to get CatalogueId");

		try {
			bouqetId = VideoGuardManager.getInstance().getBouquetID();
			TestLog.info(className
					+ "requestForCatalogueId: VideoGuardManager bouqetId:"
					+ bouqetId);
			bouqetId = 20496;
		} catch (VideoGuardException e) {
			TestLog.info(className
					+ "requestForCatalogueId: !!!!! VideoGuardException:"
					+ e.getExceptionId());
		}
					
		try {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), Integer
					.toString(bouqetId));

			paramArr[0] = MetadataPropertyType.PROPERTY_CATALOGUE_ID;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CATALOGUE_ID, hashtable);

			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);

			baseofferMDM = false;
			catIDstatus = false;
			bouqetstatus = true;

			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();

			TestLog.info(className
					+ "requestForCatalogueId: MDM query send successfully");
			TestLog.info(className
					+ "Wait max 60 Secs for MDM Notification.....");
			stall(60 * 1000);
		} catch (IllegalArgumentException e) {
			TestLog.info(className
					+ "requestForCatalogueId: !!!!! IllegalArgumentException:"
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.info(className
					+ "requestForCatalogueId: !!!!! MetadataException:"
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.info(className + "requestForCatalogueId: !!!!! Exception:"
					+ e.getMessage());
					}
					}

	public void requestForClassificationId() {
		TestLog
				.info(className
						+ "requestForClassificationId: MDM query is started to get ClassificationId");

		try {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					catlougeIDValue);

			paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
			paramBag = manager.createParamBag(paramArr);

			/* setting for Content List response type */
			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					hashtable);

			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);

			baseofferMDM = false;
			catIDstatus = true;
			bouqetstatus = false;

			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();

			TestLog
					.info(className
							+ "requestForClassificationId: MDM query send successfully");

			TestLog.info(className
					+ "Wait max 60 Secs for MDM Notification.....");
			stall(60 * 1000);
		} catch (IllegalArgumentException e) {
			TestLog
					.info(className
							+ "requestForClassificationId: !!!!! requestForClassificationId: IllegalArgumentException:"
							+ e.getMessage());
		} catch (MetadataException e) {
			TestLog
					.info(className
							+ "requestForClassificationId: !!!!! requestForClassificationId: MetadataException:"
							+ e.getMessage());
		}
	}

	public void requestForContentDetails(String str) {
		boolean status = false;

		try {
			TestLog
					.info(className
							+ "requestForContentDetails: GSA Search starts to get VOD asset lists");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSource(SourceType.VOD);
			gsFilter.setMaxResults(20);
			gsFilter.setString(str, 1);

			TestLog.info(className
					+ "requestForContentDetails: catlougeIDValue:"
					+ OTTDrmVodSuite.catlougeIDValue);
			TestLog.info(className
					+ "requestForContentDetails: classificationIDValue:"
					+ OTTDrmVodSuite.classificationIDValue);

			gsFilter.setCatalogueId(Integer
					.parseInt(OTTDrmVodSuite.catlougeIDValue));
			gsFilter.setClassificationId(Integer
					.parseInt(OTTDrmVodSuite.classificationIDValue));

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (NumberFormatException e) {
			TestLog.info(className
					+ "requestForContentDetails: !!!!! NumberFormatException");
		} catch (Exception e) {
			TestLog.info(className
					+ "requestForContentDetails: !!!!! Exception");
				}

		if (status) {
			try {
				gsProvider.startSearch();
				TestLog
						.info(className
								+ "requestForContentDetails: Global Search started successfully");
				TestLog.info(className
						+ "Wait max 60 Secs for GSA Notification.....");
				stall(60 * 1000);
			} catch (GlobalSearchException e) {
				TestLog
						.info(className
								+ "requestForContentDetails: !!!!! GlobalSearchException:"
								+ e.getMessageId());
			}
		}
	}

	public void requestForOfferId(Locator locator) {
		int caSysIdValue = 0;

		TestLog.info(className
				+ "requestForOfferId: MDM query is started to get OfferId");

		caSysIdValue = Environment.getCASystemId();
		TestLog.info(className + "requestForOfferId: caSysIdValue:"
				+ caSysIdValue);

		try {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), locator);
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(caSysIdValue));

			/* requesting the rich metadata Base offer type */
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
			paramBag = manager.createParamBag(paramArr);

			/* setting for Content List response type */
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);
			// requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_PROPERTY,
			// hashtable);

			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);

			bouqetstatus = false;
			catIDstatus = false;
			baseofferMDM = true;

			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();

			TestLog.info(className
					+ "requestForOfferId: MDM query send successfully");
			TestLog.info(className
					+ "Wait max 60 Secs for MDM Notification.....");
			stall(60 * 1000);
		} catch (IllegalArgumentException e) {
			TestLog.info(className
					+ "requestForOfferId: !!!!! IllegalArgumentException "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.info(className
					+ "requestForOfferId: !!!!! MetadataException "
					+ e.getMessage());
		}
	}

	private void responseCatalogueId() {
		try {
			catlougeIDValue = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CATALOGUE_ID);
			if (catlougeIDValue != null) {
				TestLog.info(className + "responseCatalogueId: Catalogue ID : "
						+ catlougeIDValue);
				timerManager.setWaitTime(5 * 1000);
			} else {
				TestLog.info(className
						+ "responseCatalogueId: !!!!! Null Catalogue ID");
				stall(0);
			}
			metadataRequest.destroy();
		} catch (IllegalArgumentException e) {
			TestLog.info(className
					+ "responseCatalogueId: !!!!! IllegalArgumentException:"
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.info(className
					+ "responseCatalogueId: !!!!! MetadataException:"
					+ e.getMessageId());
		}
	}

	private void responseClassificationId() {
		try {
			classificationIDValue = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
			if (classificationIDValue != null) {
				TestLog.info(className
						+ "responseClassificationId: classification ID : "
						+ classificationIDValue);
				timerManager.setWaitTime(5 * 1000);
			} else {
				TestLog
						.info(className
								+ "responseClassificationId: !!!!! Null classification ID");
				stall(0);
			}
			metadataRequest.destroy();
		} catch (IllegalArgumentException e) {
			TestLog
					.info(className
							+ "responseClassificationId: !!!!! IllegalArgumentException "
							+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.info(className
					+ "responseClassificationId: !!!!! MetadataException "
					+ e.getMessageId());
		}
	}

	public void responseGSAResultList(GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		Content content = null;
		IPEvent ipEvent = null;

		if (gsResultList.size() != 0) {
			TestLog.info(className + "responseGSAResultList: count:" + count);

			gsResult = (SearchResultItem) gsResultList.elementAt(count);
			content = (Content) gsResult.getContent();

			if (content.getSource() == ContentSourceType.TYPE_VOD) {
				ipEvent = (IPEvent) content;
				currLocator = ipEvent.getEventLocator();
				TestLog.info(className + "SUCCES : evtTitle:"
						+ ipEvent.getEventName());
				
				getDuration = ipEvent.getEventDuration();
				
				requestForOfferId(currLocator);
			}
		}
	}

	private void responseOfferId() {
		// OfferDRMDetails offerDrmDetails = null;

		try {
			baseOffer = (BaseOffer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			// offerDrmDetails = (OfferDRMDetails)
			// metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS);

			if (baseOffer != null) {
				TestLog.info(className + "responseOfferId(): Locator : "
						+ currLocator);
				TestLog.info(className + "responseOfferId(): OfferID : "
						+ baseOffer.getOfferId());
				timerManager.setWaitTime(5 * 1000);
			} else if (baseOffer == null) {
				TestLog.info(className
						+ "responseOfferId: !!!!! Null baseOffer");
				stall(0);
		}

			metadataRequest.destroy();
		} catch (IllegalArgumentException e) {
			TestLog.info(className
					+ "responseOfferId: !!!!! IllegalArgumentException "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.info(className
					+ "responseOfferId: !!!!! MetadataException "
					+ e.getMessageId());
		}
	}

	/**
	 * 
	 * GSA & MDM callback notifications
	 * 
	 ***/

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog.info(className
				+ "***** MDM_RESPONSE: notifyMetadataResponse recieved *****");

		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		} else {
			TestLog.info(className
					+ "notifyMetadataResponse: !!!!!!! NULL statusEvent");
		}

		if (reqStatus != null) {
			TestLog.info(className + "notifyMetadataResponse: reqStatus:"
					+ reqStatus.getStatus());
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:

				mdList = statusEvent.getDescriptorList();
				if (null == mdList) {
					TestLog.info(className
							+ "notifyMetadataResponse: !!!!! NULL mdList");
					break;
				}

				TestLog.info(className
						+ "notifyMetadataResponse: mdList.size():"
						+ mdList.size());

				if (mdList.size() <= 0) {
					TestLog.info(className
							+ "notifyMetadataResponse: !!!!! No MDM results");
					break;
				}

				metadataDescriptor = (MetadataDescriptor) mdList.elementAt(0);

				if (bouqetstatus) {
					responseCatalogueId();
				} else if (catIDstatus) {
					responseClassificationId();
				} else if (baseofferMDM) {
					responseOfferId();
				}
				break;

			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.info(className
								+ "notifyMetadataResponse: !!!!! notifyMetadataResponse() status:"
								+ reqStatus.getStatus());
				break;
			}
		} else {
			TestLog
					.info(className
							+ "notifyMetadataResponse: !!!!! NULL reqStatus (or) mdList");
		}
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info(className
						+ "**** onGlobalSearchRetrieval notification recieved ****, status:"
						+ status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.info(className
					+ "onGlobalSearchRetrieval: gsResultList size:"
					+ gsResultList.size());

			responseGSAResultList(gsResultList);

			gsProvider.dispose();
			TestLog.info(className + "stopGSA: Closing GSA");
		} catch (GlobalSearchException e) {
			TestLog.info(className
					+ "onGlobalSearchRetrieval: !!!!! GlobalSearchException"
					+ e.getMessageId());
		}
	}
	    
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		int totalResultCount = 0;

		TestLog
				.info(className
						+ "**** onGlobalSearchStart notification recieved ****, status:"
						+ status);

		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(className
					+ "onGlobalSearchStart: %%% SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(className
					+ "onGlobalSearchStart: %%% SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(className
					+ "onGlobalSearchStart: %%% SEARCH COMPLETED");
			try {
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(className
								+ "onGlobalSearchStart: Total Results getResultCount():"
								+ totalResultCount);
			} catch (GlobalSearchException e) {
				TestLog.info(className
						+ "onGlobalSearchStart: !!!!! GlobalSearchException:"
						+ e.getMessage());
	}
}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& !retrieveInitiated) {
			try {
				TestLog
						.info(className
								+ "onGlobalSearchStart: Initiating for Retrieve GSA results");
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				retrievalConfig.setSize(totalResultCount);
				globalSearchProvider.retrievePage(retrievalConfig);
				TestLog.info(className
						+ "onGlobalSearchStart: Initiated sucsessfully");
				TestLog.info(className
						+ "Wait max 60 Secs for GSA Notification.....");
				stall(60 * 1000);
			} catch (GlobalSearchException e) {
				TestLog.info(className
						+ "onGlobalSearchStart: !!!!! GlobalSearchException:"
						+ e.getMessageId());
			}
		}
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info(className
						+ "**** onGlobalSearchClose notification recieved ****, status:"
						+ status);

		if (status == SearchStatus.DISPOSE_SUCCESS)
			TestLog.info(className + "GSA DISPOSE_SUCCESS");
		else
			TestLog.info(className + "!!!! GSA DISPOSE FAILED");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info(className
						+ "**** onGlobalSearchError notification recieved ****, status:"
						+ status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info(className
						+ "**** onGlobalSearchExpand notification recieved ****, status:"
						+ status);
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(className
				+ "**** onGlobalSearchStop notification recieved ****, status:"
				+ status);
	}
}
