package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.SortCriteria;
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
import com.nds.epg.metadata.MetadataSortCriteria;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class RMDTestCaseBaseOfferMediaList extends TestCase {

	MetadataManager metadataManager;
	RequestInfo requestInfo;
	Hashtable filterTable;
	MetadataRequest metadataRequest;
	ParamBag paramBag;

	MetadataRequestListenerImpl listener = new MetadataRequestListenerImpl();

	String contentid;
	String contentInstanceid;

	int[] paramArr = new int[1];

	MetadataDescriptor metadataDescriptor;
	TestCaseParam tcp;
	BaseOffer baseOffer = null;
	MetadataResponseEvent metadataResponseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;

		TestLog.info("[RMDTestCaseBaseOfferMediaList][init()]Inside Init()");
		try {
			TestLog.debug("Inside Init");

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()] Get metadataManager");
			metadataManager = MetadataManager.getInstance();

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()]Create requestInfo");
			requestInfo = metadataManager.createRequestInfo();
			filterTable = new Hashtable();

			if (Astro5CSuite.EVENT_LOCATOR != null) {
				filterTable.put(new Integer(MetadataFilterTypes.LOCATOR),
						Astro5CSuite.EVENT_LOCATOR);
			} else {
				TestLog.info("testcase fail ");
				return false;
			}

			filterTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					Astro5CSuite.REGIONID);

			filterTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					Astro5CSuite.CATALOGUEID_STRING);

			filterTable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(Astro5CSuite.CASYSTEMID));
			
			filterTable.put(new Integer(MetadataFilterTypes.OFFER_ID),
					new Long(Astro5CSuite.OFFERID));
			
			/*
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(Astro5CSuite.LANGUAGE)); */

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
			paramBag = metadataManager.createParamBag(paramArr);

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()]set requestInfo");
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					filterTable);

			MetadataSortCriteria sortCriteria = new MetadataSortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
			sortCriteria
					.setType(MetadataSortCriteria.SORT_TYPE_EXPIRY_DATE_TIME);
			requestInfo.setSortCriteria(sortCriteria);

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()] create metadataRequest");
			metadataRequest = metadataManager.createMetadataRequest(
					requestInfo, paramBag);

			status = true;

		} catch (IllegalArgumentException e) {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()]IllegalArgumentException "
							+ e.getMessage());
			status = false;
		} catch (MetadataException e) {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][init()]MetadataException "
							+ e.getMessage());
			status = false;
		}

		TestLog.info("[RMDTestCaseBaseOfferMediaList][init()]Exit from Init()");

		return status;
	}

	public void execute() {

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][execute()]Inside execute()");
		try {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][execute()] RegisterMetadataRequestListener");
			metadataRequest.registerMetadataRequestListener(listener);

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][execute()] Send metadataRequest");
			metadataRequest.send();

			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][execute()] Wait for response");
			stall(Astro5CSuite.RMD_REQUEST_STALL_TIME);

		} catch (IllegalArgumentException e) {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][execute()]IllegalArgumentException "
							+ e.getMessage());
		} catch (MetadataException e) {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][execute()]MetadataException "
							+ e.getMessageId());
		}

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][execute()]Exit from execute()");
	}

	public void unInit() {

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][unInit()]Inside unInit()");
		try {
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][unInit()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog
					.info("[RMDTestCaseBaseOfferMediaList][unInit()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			metadataManager = null;
			requestInfo = null;
			filterTable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponseEvent = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseBaseOfferMediaList][]MetadataException "
					+ e.getMessageId());
		}

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][unInit()]Exit from unInit()");
	}

	public class MetadataRequestListenerImpl implements MetadataRequestListener {

		public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
			TestLog
					.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Inside notifyMetadataResponse()");

			int index = 0;
			MetadataRequestStatus metadataRequestStatus = null;
			MetadataDescriptorList metadataDescriptorList = null;

			metadataResponseEvent = statusEvent;

			if (statusEvent != null) {
				TestLog
						.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Get metadataRequestStatus");
				metadataRequestStatus = statusEvent.getRequestStatus();
			}

			if (metadataRequestStatus != null) {
				switch (metadataRequestStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] In status SUCCESS");

					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get metadataDescriptorList");
					metadataDescriptorList = statusEvent.getDescriptorList();

					if (metadataDescriptorList != null) {

						if (metadataDescriptorList.size() > 0) {

							TestLog
									.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Get metadataDescriptor ");
							while (index < metadataDescriptorList.size()) {

								metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
										.elementAt(index);

								try {

									TestLog
											.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get BaseOffer");
									baseOffer = (BaseOffer) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
									TestLog.info("BaseOffer Details: ");
									if (baseOffer != null) {

										if (baseOffer.getOfferId() > 0) {
											setResult(PASS);
										}
										printBaseOffer(baseOffer);

									}

								} catch (IllegalArgumentException e) {
									setResult(FAIL);
								} catch (MetadataException e) {
									setResult(FAIL);
									TestLog
											.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]MetadataException "
													+ e.getMessageId());
								}

								index++;
							}

						}
					}
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Ss tatus Timedout");
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Status partial");
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Status failure");
					setResult(FAIL);
					break;
				}
			}

			stall(Astro5CSuite.CLEAR_STALL_TIME);

			TestLog
					.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Exit from notifyMetadataResponse()");
		}

	}

	public void printBaseOffer(BaseOffer bo) {
		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] Inside printBaseOffer()");

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] BaseOffer OfferId : "
						+ baseOffer.getOfferId());
		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] BaseOffer Description : "
						+ baseOffer.getDescription());
		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] BaseOffer StartDateTime : "
						+ baseOffer.getStartDateTime());
		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] BaseOffer ExpiryDateTime : "
						+ baseOffer.getExpiryDateTime());
		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] BaseOffer PlannerRetention : "
						+ baseOffer.getPlannerRetention());

		TestLog
				.info("[RMDTestCaseBaseOfferMediaList][printBaseOffer()] Exit from printBaseOffer()");

	}
}
