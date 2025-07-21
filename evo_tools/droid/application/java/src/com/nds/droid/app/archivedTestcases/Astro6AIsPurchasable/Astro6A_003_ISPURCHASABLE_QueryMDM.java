package com.nds.droid.app.testcases.Astro6AIsPurchasable;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.BaseContent;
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

public class Astro6A_003_ISPURCHASABLE_QueryMDM extends TestCase implements
		MetadataRequestListener {

	private String testCaseName = "Astro6A_003_ISPURCHASABLE_QueryMDM ";
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private static String CATALOGUE_ID_DROID = "24802";
	private MetadataDescriptorList mdList = null;
	private MetadataResponseEvent responseEvent;
	private boolean status;
	private ParamBag paramBag;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	int[] paramArr;
	private MetadataManager manager;
	private String sequenceId;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");
		hashtable = new Hashtable();
		manager = MetadataManager.getInstance();
		this.sequenceId = sequenceId;
		TestLog.info(testCaseName + " Sequence  " + this.sequenceId);
		hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(CATALOGUE_ID_DROID));

		int value = ParameterExtractor.getIntParamValue(param, "isPurchasable");
		TestLog.info(testCaseName + " value  " + value);
		if (this.sequenceId.equals("ENABLE")) {
			hashtable.put(new Integer(MetadataFilterTypes.IS_PURCHASEABLE),
					new Boolean(true));
		} else if (this.sequenceId.equals("DISABLE")) {
			hashtable.put(new Integer(MetadataFilterTypes.IS_PURCHASEABLE),
					new Boolean(false));
		}

		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				"eng"));
		if (Astro6AIsPurchasableSuite.locator != null) {
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					Astro6AIsPurchasableSuite.locator);
		} else {
			return false;
		}

		paramArr = new int[1];
		paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
		TestLog.info(testCaseName + " property ");
		try {
			ParamBag paramBag = manager.createParamBag(paramArr);
			requestInfo = manager.createRequestInfo();
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);

			metadataRequest.send();
			stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);
			TestLog.info(testCaseName + " MDM requested ");
			status = true;
		} catch (MetadataException e) {
			TestLog.info(testCaseName + " init MetadataException  "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(testCaseName + " init ends ");
		return status;
	}

	public void execute() {

		TestLog.info(testCaseName + "excute start");
		if (metadataRequest != null) {
			try {
				metadataRequest.destroy();
				status = true;
			} catch (MetadataException e) {
				e.printStackTrace();
			}

		}

		if (responseEvent != null) {
			responseEvent.destroy();
			status = true;
		}

		TestLog.info(testCaseName + "excute ends");

	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");

		TestLog.info(testCaseName + "unInit() is Test case pass "
				+ testCasePass);

		if (testCasePass)
			setResult(PASS);
		else
			setResult(FAIL);

		metadataRequest = null;
		responseEvent = null;
		mdList = null;
		paramBag = null;
		requestInfo = null;
		hashtable = null;
		paramArr = null;

		System.gc();
		TestLog.info(testCaseName + "unInit() end");

	}

	/**
	 * Method to display the BaseOffer details.
	 * 
	 * @param baseOffer
	 *            BaseOffer object.
	 */
	public static void printBaseOffer(BaseOffer baseOffer) {
		TestLog.info("Displaying BaseOffer details--->");
		if (baseOffer != null) {
			TestLog.info("Offer ID: " + baseOffer.getOfferId());
			TestLog.info("Start Date Time: " + baseOffer.getStartDateTime());
			TestLog.info("Expiry Date Time: " + baseOffer.getExpiryDateTime());
			TestLog.info("Planner Retension: "
					+ baseOffer.getPlannerRetention());
			TestLog.info("Description: " + baseOffer.getDescription());
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;

		TestLog.debug(testCaseName
				+ ": notifyMetadataResponse(): statusEvent: " + responseEvent);

		if (responseEvent != null) {
			this.responseEvent = responseEvent;
			reqStatus = responseEvent.getRequestStatus();

		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadata descriptor list.
				mdList = responseEvent.getDescriptorList();
				if (mdList != null) {
					TestLog.debug(testCaseName
							+ ": notifyMetadataResponse(): Size: "
							+ mdList.size());
					if (mdList.size() > 0) {
						for (int i = 0; i < mdList.size(); i++) {

							MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
									.elementAt(i);

							try {
								BaseOffer baseOffer = (BaseOffer) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);

								if (baseOffer != null) {
									printBaseOffer(baseOffer);
									if (this.sequenceId.equals("DISABLE")) {
										TestLog
												.info("GOT results Test case pass");
										testCasePass = true;
										stall(0);
									}

								}

							} catch (IllegalArgumentException e) {
								TestLog.info(testCaseName
										+ " IllegalArgumentException "
										+ e.getMessage());
							} catch (MetadataException e) {
								TestLog.info(testCaseName
										+ " MetadataException "
										+ e.getMessageId());
							} catch (Exception e) {
								TestLog.info(testCaseName + " Exception ");
							}
						}

					}
				} else
					TestLog.info(testCaseName + "Metada lisy is null ");
				break;
			case MetadataRequestStatus.FAILURE:
				if (this.sequenceId.equals("ENABLE")) {
					testCasePass = true;
					TestLog.debug(testCaseName
							+ ": notifyMetadataResponse(): status: "
							+ reqStatus.getStatus());
					stall(0);
				}

				break;
			}
		}

	}

	/**
	 * Method to display the BaseContent details.
	 * 
	 * @param baseContent
	 *            BaseContent object.
	 */
	public static void printBaseContent(BaseContent baseContent) {
		TestLog.info("Displaying BaseContent details--->");
		if (baseContent != null) {
			/* TestLog.info("ContentId: " + baseContent.getContentId()); */
			TestLog.info("Content type: " + baseContent.getType());

			TestLog.info("Locator : " + baseContent.getLocator());

			TestLog.info("isAdult: " + baseContent.isAdult());
			TestLog.info("ContentSource: " + baseContent.getSource());
			/*
			 * TestLog.info("ContentInstanceId: " +
			 * baseContent.getInstanceId());
			 */TestLog.info("EventId: " + baseContent.getEventId());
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
			TestLog
					.info("EndAvailibility: "
							+ baseContent.getEndAvailibility());
			TestLog.info("ProductionYear: " + baseContent.getProductionYear());
			TestLog.info("ProductionLocation: "
					+ baseContent.getProductionLocation());
			TestLog.info("isCatchup: " + baseContent.isCatchup());

		}
	}
}
