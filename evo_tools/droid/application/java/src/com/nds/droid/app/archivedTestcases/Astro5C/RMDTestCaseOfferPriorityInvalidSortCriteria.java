package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.appbase.SortCriteria;

public class RMDTestCaseOfferPriorityInvalidSortCriteria extends TestCase {

	MetadataManager metadataManager;
	RequestInfo requestInfo;
	Hashtable hashtable;
	MetadataRequest metadataRequest;
	ParamBag paramBag;

	MetadataRequestListenerImpl listener = new MetadataRequestListenerImpl();

	String contentid;
	String contentInstanceid;

	int[] paramArr = new int[1];

	MetadataDescriptor metadataDescriptor;
	TestCaseParam tcp;
	int offerPriority = -2;
	MetadataResponseEvent metadataResponseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]Inside Init()");
		try {
			tcp = param;

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()] Get inputs");
			contentid = ParameterExtractor
					.getStringParamValue(tcp, "ContentId");
			contentInstanceid = ParameterExtractor.getStringParamValue(tcp,
					"ContentInstanceId");

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()] Get metadataManager");
			metadataManager = MetadataManager.getInstance();

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]Create requestInfo");
			requestInfo = metadataManager.createRequestInfo();

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]Create hashtable");
			hashtable = new Hashtable();

			if (Astro5CSuite.EVENT_LOCATOR != null) {
				hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
						Astro5CSuite.EVENT_LOCATOR);
			} else {
				TestLog.info("testcase fail ");
				return false;
			}

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					new String(Astro5CSuite.REGIONID));// regionid
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new String(Astro5CSuite.CATALOGUEID_STRING));// catalogid
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(Astro5CSuite.CASYSTEMID));

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]Create parambag");

			paramArr[0] = MetadataPropertyType.PROPERTY_OFFER_PRIORITY;
			paramBag = metadataManager.createParamBag(paramArr);

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]set requestInfo");
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);

			MetadataSortCriteria sortCriteria = new MetadataSortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
			sortCriteria.setType(MetadataSortCriteria.SORT_ORDER_NONE);
			requestInfo.setSortCriteria(sortCriteria);
			requestInfo.setSortCriteria(sortCriteria);

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()] create metadataRequest");
			metadataRequest = metadataManager.createMetadataRequest(
					requestInfo, paramBag);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]IllegalArgumentException "
							+ e.getMessage());
			status = false;
		} catch (MetadataException e) {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]MetadataException "
							+ e.getMessage());
			status = false;
		}

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][init()]Exit from Init()");

		return status;
	}

	public void execute() {

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()]Inside execute()");
		try {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()] RegisterMetadataRequestListener");
			metadataRequest.registerMetadataRequestListener(listener);

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()] Send metadataRequest");
			metadataRequest.send();

			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()] Wait for response");
			stall(Astro5CSuite.RMD_REQUEST_STALL_TIME);

		} catch (IllegalArgumentException e) {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()]IllegalArgumentException "
							+ e.getMessage());
		} catch (MetadataException e) {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()]MetadataException "
							+ e.getMessageId());
			setResult(PASS);
		}

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][execute()]Exit from execute()");
	}

	public void unInit() {

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][unInit()]Inside unInit()");
		try {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][unInit()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][unInit()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			metadataManager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponseEvent = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog
					.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][]MetadataException "
							+ e.getMessageId());
		}

		TestLog
				.info("[RMDTestCaseOfferPriorityInvalidSortCriteria][unInit()]Exit from unInit()");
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
											.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get PROPERTY_OFFER_PRIORITY");
									offerPriority = ((Integer) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_OFFER_PRIORITY))
											.intValue();
									TestLog.info("OfferPriority="
											+ offerPriority);
									if (offerPriority >= 0) {

										setResult(FAIL);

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
}
