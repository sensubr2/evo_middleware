/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  		:  ASTRO 6A ULINK
 *  File Name           	:  Astro6A_011_ULINK_CreateLocatorAndQueryForMDM.java
 *  Author              	:  Sunilh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6A_Ulink;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ContentUtil;
import com.nds.epg.appbase.ContentUtilException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.LocatorCreationParam;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.GroupInfo;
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

/**
 * <h2><strong>Create A IP Locator with valid Arguments and query for
 * MDM</strong></h2>
 * 
 ** <p>
 * <h5>steps:</h5>
 * <ol>
 * <li>Get the contentId, contentInstanceId, locType, and orginType from the XML
 * </li>
 * <li>Get locatorCreationParam using API
 * locatorCreationParam.getLocatorCreationParam()</li>
 * <li>set content id , instance id , loc type and orgin type to the
 * locatorCreationParam instance</li>
 * <li>Get an content util instance using API ContentUtil.getContentUtil()</li>
 * <li>get an Locator object by setting locatorCreationParam object to the
 * contentUtil instance using API contentUtil.getLocator(locatorCreationParam)</li>
 * <li>if locator is not query for BaseContentProperty using MDM</li>
 * </ol>
 * </p>
 * 
 * */

public class Astro6A_011_ULINK_CreateLocatorAndQueryForMDM extends TestCase
		implements MetadataRequestListener {

	private String testcasename = "Astro6A_011_ULINK_CreateLocatorAndQueryForMDM ";
	private Locator locator;
	private boolean isTestCase;
	private MetadataManager manager;
	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataResponseEvent metadataResponse;
	private MetadataRequest metadataRequest;
	public static final int TEST_STALL_DELAY_OF_1_MIN = 60 * 1000;
	private static String REGION_ID_DROID = "24802";
	private static String CATALOGUE_ID_DROID = "24802";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String contentId = null;
		String contentInstanceId = null;
		int locType = -1;
		int orginType = -1;

		/*
		 * read the contain id , contain instance id and locator type from the
		 * XML
		 */
		contentId = ParameterExtractor.getStringParamValue(param, "contentId");
		contentInstanceId = ParameterExtractor.getStringParamValue(param,
				"contentInstanceId");
		locType = ParameterExtractor.getIntParamValue(param, "locType");
		orginType = ParameterExtractor.getIntParamValue(param, "orginType");

		/* get an LocatorCreationparam */
		LocatorCreationParam locatorCreationParam = LocatorCreationParam
				.getLocatorCreationParam();
		/* set required parameter */
		locatorCreationParam.setContentId(contentId);
		locatorCreationParam.setContentInstanceId(contentInstanceId);
		locatorCreationParam.setLocType(locType);
		locatorCreationParam.setOriginType(orginType);

		try {
			/* Get contentUtil */
			ContentUtil contentUtil = ContentUtil.getContentUtil();
			locator = contentUtil.getLocator(locatorCreationParam);
			TestLog.info(testcasename + " init()  " + locator);
			status = true;
		} catch (ContentUtilException e) {
			TestLog.info(testcasename
					+ ":inti: ContentUtilException : while getLocator "
					+ e.getMessageId());
			status = false;
		}

		TestLog.info(testcasename + ":inti end. status is ? " + status);
		return status;
	}

	public void execute() {
		TestLog.info(testcasename + ":excute start");

		if (locator != null) {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			Hashtable hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String("eng"));

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), locator);

			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					CATALOGUE_ID_DROID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					REGION_ID_DROID);

			int[] paramArr = new int[1];
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;

			try {
				paramBag = manager.createParamBag(paramArr);
				metadataRequest = manager.createMetadataRequest(requestInfo,
						paramBag);
				metadataRequest.registerMetadataRequestListener(this);
				metadataRequest.send();
				stall(TEST_STALL_DELAY_OF_1_MIN);
			} catch (IllegalArgumentException e) {
				TestLog.info(testcasename
						+ ":excute: IllegalArgumentException ");
				e.printStackTrace();
			} catch (MetadataException e) {
				TestLog.info(testcasename + ":excute: MetadataException "
						+ e.getMessageId());
				e.printStackTrace();
			}

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
		}

		TestLog.info(testcasename + ":excute end isTestcase pass ? "
				+ isTestCase);
	}

	public void unInit() {
		TestLog.info(testcasename + ":unUnit start");

		try {
			if (metadataRequest != null)
				metadataRequest.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			manager = null;
			requestInfo = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponse = null;

			System.gc();
		} catch (MetadataException e) {
			TestLog.debug(testcasename + " uninit: MetadataException "
					+ e.getMessageId());
			isTestCase = false;
		}

		if (isTestCase) {
			TestLog.info(testcasename + ":unUnit : Test case pass");
			setResult(PASS);
		} else {
			TestLog.info(testcasename + ":unUnit : Test case fail");
			setResult(FAIL);
		}

		locator = null;

		TestLog.info(testcasename + ":unInit end");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {

		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug(testcasename
				+ ": notifyMetadataResponse(): statusEvent: " + statusEvent);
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
					TestLog.debug(testcasename
							+ ": notifyMetadataResponse(): Size: "
							+ mdList.size());
					if (mdList.size() > 0) {
						MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							BaseContent baseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if (baseContent != null) {
								printBaseContent(baseContent);

								Locator locatorAfterMDM = baseContent
										.getLocator();
								TestLog.info(testcasename
										+ " notifyMetadataResponse()  locator "
										+ locator);
								TestLog
										.info(testcasename
												+ " notifyMetadataResponse()  locatorAfterMDM "
												+ locatorAfterMDM);

								if (locator.compareLocator(locatorAfterMDM)) {
									isTestCase = true;
									TestLog
											.info(testcasename
													+ " test case pass as both locator are same");
								} else {
									TestLog
											.info(testcasename
													+ " test case fail as both locator are diffrent");
									isTestCase = true;
								}

								if (locator.equal(locatorAfterMDM)) {
									isTestCase = true;
									TestLog
											.info(testcasename
													+ " equal()  test case pass as both locator are same");
								} else {
									TestLog
											.info(testcasename
													+ " equal()  test case fail as both locator are diffrent");
									isTestCase = true;
								}
							}
						} catch (IllegalArgumentException e) {
							TestLog.debug(testcasename
									+ ": IllegalArgumentException "
									+ e.getMessage());
							
						} catch (MetadataException e) {
							TestLog.debug(testcasename + ": MetadataException "
									+ e.getMessageId());
						} catch (InvalidLocatorException e) {
							TestLog.debug(testcasename
									+ ": InvalidLocatorException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog.debug(testcasename
						+ ": notifyMetadataResponse(): status: "
						+ reqStatus.getStatus());
				
				break;
			}
		}
		stall(0);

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
			printGroupInfo(baseContent.getGroupInfo());
		}
	}

	/**
	 * Method to display the GroupInfo details.
	 * 
	 * @param grpInfo
	 *            GroupInfo object.
	 */
	public static void printGroupInfo(GroupInfo grpInfo) {
		TestLog.info("Displaying GroupInfo details--->");
		if (grpInfo != null) {
			TestLog.info("SeriesId: " + grpInfo.getId());
			TestLog.info("Parent Locator: " + grpInfo.getParentLocator());
			TestLog.info("GroupType: " + grpInfo.getType());
			TestLog.info("EpisodeTitle: " + grpInfo.getEpisodeTitle());
			TestLog.info("SeasonNumber: " + grpInfo.getSeasonNumber());
			TestLog.info("EpisodeNumber: " + grpInfo.getEpisodeNumber());
			TestLog.info("MemberCount: " + grpInfo.getMemberCount());
		}
	}
}
