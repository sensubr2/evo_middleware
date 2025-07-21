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
 *  File Name           :  RMD_008_OfferReqWthContentOfferList.java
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
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.FECM;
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
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Title: Perform metadata request to get offwe in response with offer using conentlist
 * 
 * steps: 1) create global search request based on regionId,catalogId,ClassificationId and set search field title
 * 			2)After search results retrieved get the locator of the first event
 * 			3)Request the metadata request for the Offer(BaseOffer,Offer Fecm, Offer_DRM).
 * 			4) check for response status and if All the offers are available PASS the test case 
 */

public class RMD_008_OfferReqWthContentOfferList extends TestCase implements
		MetadataRequestListener, GlobalSearchListener {

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResult;
	private boolean recordedResult;
	private SearchResultItem gsResultsOne;
	private Content content;
	private boolean locatorGot;
	private EventLocator eventLocator;
	private boolean retrieveInitiated;
	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataManager manager;
	private MetadataRequest metadataRequest;
	private FECM fecm;
	private String TC = " RMD_008_OfferReqWthContentOfferList ";
	private MetadataDescriptor metadataDescriptor;
	private OfferDRMDetails offerDRMDetailsobj;
	private boolean allTheOffersGot = false;
	private boolean mdResponseGot = false;
	private boolean mdReqSend = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "Init  started");
		boolean status = false;
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setRegionId(RMDSuite.regionID);
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchField(SearchFields.TITLE);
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
				+ locatorGot);
		if (eventLocator != null) {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			int[] paramArr = new int[3];
			TestLog.debug("eventLocator is got " + eventLocator.getType());
			Hashtable hashtable = new Hashtable();

			TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID
					+ " regionID = " + RMDSuite.regionID + " eventLocator = "
					+ eventLocator + " currency = " + RMDSuite.currency
					+ " ca_system_id = " + RMDSuite.ca_system_id);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new String(RMDSuite.catalogID));
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					eventLocator);
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(RMDSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(RMDSuite.ca_system_id));

			TestLog.debug(TC + " all the filter is set hashtable size = "
					+ hashtable.size());
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);
			try {
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
				paramArr[1] = MetadataPropertyType.PROPERTY_OFFER_FECM;
				paramArr[2] = MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS;

				paramBag = manager.createParamBag(paramArr);
				TestLog.debug(TC + " paramBag is got and paraambag = "
						+ paramBag.toString());
				metadataRequest = manager.createMetadataRequest(requestInfo,
						paramBag);
				metadataRequest.registerMetadataRequestListener(this);
				TestLog.debug(TC + " metadata request send is called");
				metadataRequest.send();
				mdReqSend = true;
				/*
				 * waiting here for the metadata response
				 */
				stall(RMDSuite.WAIT_TIME_3_SEC);
			} catch (IllegalArgumentException e) {
				TestLog.debug(TC + " IllegalArgumentException "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.debug(TC + " MetadataException " + e.getMessage());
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
		BaseOffer baseOffer = null;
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
								fecm = (FECM) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_OFFER_FECM);
								offerDRMDetailsobj = (OfferDRMDetails) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS);
								baseOffer = (BaseOffer) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
								TestLog.debug("fecm = " + fecm
										+ " offerDRMDetailsobj = "
										+ offerDRMDetailsobj + " baseOffer = "
										+ baseOffer);
								if ((fecm != null) && (baseOffer != null)
										&& (offerDRMDetailsobj != null)) {
									allTheOffersGot = true;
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
				mdReqDestroy = true;
			}
			if (gsProvider != null) {
				gsProvider.dispose();
			}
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
		 * If all the offers have got Pass the test case else Fail the test case
		 */
		TestLog.debug(TC + " validation start");
		TestLog.debug(TC + "mdReqSend = " + mdReqSend);
		TestLog.debug(TC + "locatorGot = " + locatorGot);
		TestLog.debug(TC + "mdReqDestroy = " + mdReqDestroy);
		TestLog.debug(TC + "allTheOffersGot = " + allTheOffersGot);
		TestLog.debug(TC + "mdResponseGot = " + mdResponseGot);
		TestLog.debug(TC + " validation end");
		if ((allTheOffersGot == true) && (mdReqSend == true)
				&& (mdReqDestroy == true) && (mdResponseGot == true)
				&& (locatorGot == true)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	/*
	 * global search cllback method call when search starts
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

					retrievalConfig.setSize(5);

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
	 * global search cllback method call when search results retrieved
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
				if (locatorGot == false) {
					eventLocator = event.getEventLocator();
					TestLog.debug(TC
							+ " in onGlobalSearchRetrieval eventLocator is got with type = "
							+ eventLocator.getType());
					locatorGot = true;
				}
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
