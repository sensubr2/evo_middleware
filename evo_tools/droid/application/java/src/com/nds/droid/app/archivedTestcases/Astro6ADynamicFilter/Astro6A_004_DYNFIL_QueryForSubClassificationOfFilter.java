package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.ClassificationTypes;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/**
 * 
 * Query for SubClassification of classification : type = Filter
 * 
 * */

public class Astro6A_004_DYNFIL_QueryForSubClassificationOfFilter extends
		TestCase implements MetadataRequestListener {

	private String testCaseName = "Astro6A_004_DYNFIL_QueryForSubClassificationOfFilter ";
	private DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private boolean queryForFilters;
	private String classificationId;
	private boolean classificationGot;

	Vector v1 = new Vector();

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");

		Hashtable hashtable = new Hashtable();
		String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
		int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				langValue));

		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				DynamicFilterHelper.CLASSIFICATION_ID_FILTER);

		hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
				new Integer(expandLevel));

		/*
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				dynamicFilterHelper.getClassificationKeys());*/
		Integer[] array = new Integer[1];
		array[0] = new Integer(
				DynamicFilterHelper.TEST_CLASSIFICATION_TYPE_FILTER);
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				array);

		int[] paramArr = new int[4];
		paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS;
		paramArr[1] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
		paramArr[3] = MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS;

		try {
			ParamBag paramBag = dynamicFilterHelper.getParamBag(paramArr);
			RequestInfo requestInfo = dynamicFilterHelper.getrequestInfo(
					RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);
			metadataRequest = dynamicFilterHelper.getMDMRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			TestLog.info(testCaseName + " initMDM requested ");
			stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
		} catch (MetadataException e) {
			TestLog.info(testCaseName + " init MetadataException "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(testCaseName + " init ends ");
		return true;
	}

	public void execute() {

		TestLog.info(testCaseName + "excute start  " + classificationId);
		if (classificationId != null) {
			Hashtable hashtable = new Hashtable();

			String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
			int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
			int classifactionType = DynamicFilterHelper.TEST_CLASSIFICATION_TYPE_FILTER;
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));

			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					classificationId);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
					new Integer(expandLevel));

			Integer[] classificationType = new Integer[1];
			classificationType[0]=new Integer(classifactionType);
			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
					classificationType);

			int[] paramArr = new int[4];
			paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS;
			paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
			paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
			paramArr[3] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;

			try {
				ParamBag paramBag = dynamicFilterHelper.getParamBag(paramArr);
				RequestInfo requestInfo = dynamicFilterHelper.getrequestInfo(
						RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);
				metadataRequest = dynamicFilterHelper.getMDMRequest(
						requestInfo, paramBag);
				metadataRequest.registerMetadataRequestListener(this);
				metadataRequest.send();
				stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
				queryForFilters = true;
			} catch (MetadataException e) {
				TestLog.info(testCaseName + " init MetadataException  "
						+ e.getMessage());
				e.printStackTrace();
			}

		} else
			TestLog.info(testCaseName + " excute invalid  classification id  ");

		TestLog.info(testCaseName + "excute ends");

	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");
		dynamicFilterHelper.detroy();
		TestLog.info(testCaseName + "unInit() is Test case pass ? "
				+ testCasePass);
		if (testCasePass)
			setResult(PASS);
		else
			setResult(FAIL);

		dynamicFilterHelper = null;
		metadataRequest = null;
		System.gc();
		TestLog.info(testCaseName + "unInit() end");

	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug(testCaseName
				+ ": notifyMetadataResponse(): statusEvent: " + responseEvent);

		if (responseEvent != null) {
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

						if (queryForFilters == false) {

							for (int i = 0; i < mdList.size(); i++) {

								MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(i);

								try {

									Boolean isLeaf = (Boolean) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
									Classification classification = (Classification) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
									TestLog.info(testCaseName + "  isLeaf :"
											+ isLeaf);

									if (classification != null
											&& isLeaf.booleanValue() == false) {
										
										TestLog.info("classification type"
												+ classification.getType());
										
										dynamicFilterHelper.printClassification(classification);
										if (classification.getType() == (ClassificationTypes.AZ)) {

											TestLog
													.info("classification type is AZ  : ");
											classificationId = (String) metadataDescriptor
													.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
											TestLog.info(testCaseName
													+ "classificationId "
													+ classificationId);
											dynamicFilterHelper
													.printClassification(classification);

										}

										/**
										 *if classification is listing query
										 * for sub classification filter
										 * 
										 */
										if (classification.getType() == (ClassificationTypes.LISTING)
												&& classificationGot == false) {

											TestLog
													.info("classification type is LISTING  : ");
											classificationId = (String) metadataDescriptor
													.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
											TestLog.info(testCaseName
													+ "classificationId "
													+ classificationId);
											dynamicFilterHelper
													.printClassification(classification);
											classificationGot = true;
										}

										if (classification.getType() == (ClassificationTypes.LABEL)) {

											TestLog
													.info("classification type is LABEL  : ");
											classificationId = (String) metadataDescriptor
													.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
											TestLog.info(testCaseName
													+ "classificationId "
													+ classificationId);

											MetadataDescriptorList mdsublist = classification
													.getSubClassificationList();
											dynamicFilterHelper
													.getSubClassification(mdsublist);
											
											

										}
										
										if (classification.getType() == (ClassificationTypes.FILTER)) {

											TestLog
													.info("classification type is FILTER  : ");
											classificationId = (String) metadataDescriptor
													.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
											TestLog.info(testCaseName
													+ "classificationId "
													+ classificationId);

											MetadataDescriptorList mdsublist = classification
													.getSubClassificationList();
											dynamicFilterHelper
													.getSubClassification(mdsublist);
											break;

										}
										stall(0);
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

							TestLog.info("GOT results Test case pass");

							TestLog.info("GOT results ");
						} else if (queryForFilters == true) {

							for (int i = 0; i < mdList.size(); i++) {

								MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(i);

								try {

									Boolean isLeaf = (Boolean) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
									Classification classification = (Classification) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
									TestLog.info(testCaseName + "  isLeaf :"
											+ isLeaf);

									if (classification != null) {
										dynamicFilterHelper
												.printClassification(classification);
										TestLog.info(testCaseName
												+ " classification type "
												+ classification.getType());

										stall(0);
									}

									if (isLeaf.booleanValue() == false) {

										MetadataDescriptorList subClassificationList = classification
												.getSubClassificationList();
										dynamicFilterHelper
												.getSubClassification(subClassificationList);
									}

									if (classification.getType() == ClassificationTypes.FILTER) {
										TestLog
												.info(testCaseName
														+ " Filter type classification  "
														+ classification
																.getType());
										testCasePass = true;

									} else {
										testCasePass = false;
										TestLog
												.info(testCaseName
														+ " Filter type classification  is not FILTER so Tets case fail "
														+ classification
																.getType());
										break;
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

							TestLog.info("GOT results Test case pass");

						}

					}
				}

				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog.debug(testCaseName
						+ ": notifyMetadataResponse(): status: "
						+ reqStatus.getStatus());
				break;
			}
		}

		boolean isDetroyed = dynamicFilterHelper.destroyAll(metadataRequest,
				responseEvent);
		TestLog.debug(testCaseName + ": notifyMetadataResponse(): isDetroyed: "
				+ isDetroyed);

	}
}
