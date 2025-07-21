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
 * Query for sub classification type
 * */

public class Astro6A_005_DYNFIL_QueryForSubClassificationOfFilterForAllButon
		extends TestCase implements MetadataRequestListener {

	private String testCaseName = "Astro6A_005_DYNFIL_QueryForSubClassificationOfFilterForAllButon ";
	private DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private boolean queryForFilters;
	ParamBag paramBag;
	private MetadataRequest metadataRequestForFilter;
	private MetadataResponseEvent responseEventFilter;
	Vector classificationIds = new Vector();
	private int counter;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");

		Hashtable hashtable = new Hashtable();
		String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
		int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				langValue));
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				DynamicFilterHelper.CLASSIFICATION_ID);
		hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
				new Integer(expandLevel));
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				dynamicFilterHelper.getClassificationKeys());
		int[] paramArr = new int[3];
		paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
		paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
		try {
			paramBag = dynamicFilterHelper.getParamBag(paramArr);
			RequestInfo requestInfo = dynamicFilterHelper.getrequestInfo(
					RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);
			metadataRequest = dynamicFilterHelper.getMDMRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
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

		TestLog.info(testCaseName + "excute start " + classificationIds.size());
		TestLog.info(testCaseName + "excute classification vector  "
				+ classificationIds);
		if (classificationIds.size() > counter) {
			TestLog.info(testCaseName + "excute query fro MDM");
			queryForFilter(counter);
			stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
		}
		TestLog.info(testCaseName + "excute ends");

	}

	private void queryForFilter(int index) {

		if (classificationIds.size() > counter) {
			Hashtable hashtable = new Hashtable();
			String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
			int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
			int classifactionType = DynamicFilterHelper.TEST_CLASSIFICATION_TYPE_FILTER;
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			String id = (String) classificationIds.elementAt(index);
			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					id);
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
				metadataRequest
						.registerMetadataRequestListener(new MetadataRequestListenerImpl());
				metadataRequest.send();
				TestLog.info(testCaseName + "queryForFilter : request sent ");
				queryForFilters = true;
				stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
			} catch (MetadataException e) {
				TestLog.info(testCaseName
						+ " queryForFilter: MetadataException "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");

		dynamicFilterHelper.detroy();

		boolean isDetroyed = dynamicFilterHelper.destroyAll(
				metadataRequestForFilter, responseEventFilter);
		TestLog.debug(testCaseName + ": unit isDetroyed ? " + isDetroyed);
		TestLog.debug(testCaseName + ": unit  counter " + counter);
		if (counter == classificationIds.size())
			testCasePass = true;

		TestLog.info(testCaseName + "unInit() is Test case pass ? "
				+ testCasePass);

		if (testCasePass)
			setResult(PASS);
		else
			setResult(FAIL);

		paramBag = null;
		dynamicFilterHelper = null;
		metadataRequest = null;
		metadataRequestForFilter = null;
		responseEventFilter = null;

		System.gc();
		TestLog.info(testCaseName + "unInit() end");

	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList metadataDescriptorList = null;

		TestLog.debug(testCaseName
				+ ": notifyMetadataResponse(): statusEvent: " + responseEvent);

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadata descriptor list.
				metadataDescriptorList = responseEvent.getDescriptorList();

				if (metadataDescriptorList != null) {
					TestLog.debug(testCaseName
							+ ": notifyMetadataResponse(): Size: "
							+ metadataDescriptorList.size());
					if (metadataDescriptorList.size() > 0) {

						TestLog
								.info(testCaseName
										+ " getSubClassification():  metadataDescriptorList Size: "
										+ metadataDescriptorList.size());
						if (metadataDescriptorList.size() > 0) {

							for (int i = 0; i < metadataDescriptorList.size(); i++) {
								MetadataDescriptor metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
										.elementAt(i);

								try {
									Classification classification = (Classification) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

									Boolean isLeaf = (Boolean) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
									String classificationId = (String) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
									TestLog
											.info(testCaseName
													+ " getSubClassification : classificationId :"
													+ classificationId
													+ " is leaf ?? " + isLeaf);
									dynamicFilterHelper
											.printClassification(classification);

									/*
									 * if classification type is label and not a
									 * leaf query for sub classification
									 */
									if (classification.getType() == ClassificationTypes.LABEL
											&& isLeaf.booleanValue() == false) {
										TestLog
												.info(testCaseName
														+ " classification type is label ,, so query fro sub classification");

										MetadataDescriptorList mdsublist = classification
												.getSubClassificationList();

										TestLog.info(testCaseName
												+ " mdsublist is null ?"
												+ mdsublist);
										if (mdsublist != null) {
											TestLog
													.info(testCaseName
															+ " classification type is label ,, so query fro sub classification list "
															+ mdsublist.size());

										}
										for (int index = 0; index < mdsublist
												.size(); index++) {
											MetadataDescriptor subMetadataDescriptor = (MetadataDescriptor) mdsublist
													.elementAt(index);

											try {
												Classification childClassification = (Classification) subMetadataDescriptor
														.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

												Boolean isLeafBoolean = (Boolean) subMetadataDescriptor
														.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
												TestLog
														.info(testCaseName
																+ " getSubClassification:  isLeaf :"
																+ isLeaf);
												String classificationIdString = (String) subMetadataDescriptor
														.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
												TestLog
														.info(testCaseName
																+ " getSubClassification : classificationId :"
																+ classificationIdString);

												TestLog
														.info(testCaseName
																+ " chilpd classification type :"
																+ childClassification
																		.getType());
												/*
												 * if classification type is
												 * label and not a leaf query
												 * for subclassification
												 */
												if ((childClassification
														.getType() == ClassificationTypes.LABEL)
														&& isLeafBoolean
																.booleanValue() == false) {

													TestLog
															.info(testCaseName
																	+ " classification type is label ,, so query fro sub classification");

													MetadataDescriptorList sublist = classification
															.getSubClassificationList();

													TestLog
															.info(testCaseName
																	+ " mdsublist is null ?"
																	+ mdsublist);
													if (mdsublist != null) {
														TestLog
																.info(testCaseName
																		+ " classification type is label ,, so query fro sub classification list "
																		+ mdsublist
																				.size());

													}
													for (int j = 0; j < sublist
															.size(); j++) {
														MetadataDescriptor subMDescriptor = (MetadataDescriptor) sublist
																.elementAt(index);

														Classification childCclassification = (Classification) subMDescriptor
																.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

														Boolean isChildLeaf = (Boolean) subMDescriptor
																.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
														TestLog
																.info(testCaseName
																		+ " getSubClassification:  isLeaf :"
																		+ isChildLeaf);
														String childClassificationId = (String) subMDescriptor
																.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
														TestLog
																.info(testCaseName
																		+ " getSubClassification : classificationId :"
																		+ childClassificationId);

														TestLog
																.info(testCaseName
																		+ " chilpd classification type :"
																		+ childCclassification
																				.getType());

													}
												}

												/*
												 * if classification type is
												 * LISTING or AZ and not a leaf
												 * query for get classification
												 * id and query Filter
												 * classification
												 */
												if ((childClassification
														.getType() == ClassificationTypes.LISTING || childClassification
														.getType() == ClassificationTypes.AZ)
														&& isLeafBoolean
																.booleanValue() == false) {

													classificationIds
															.addElement(classificationIdString);

												}

												dynamicFilterHelper
														.printClassification(classification);

											} catch (Exception e) {
												TestLog.info(testCaseName
														+ " exception  ");
											}
										}
									}

									/*
									 * if classification type is LISTING or AZ
									 * and not a leaf query for get
									 * classification id and query Filter
									 * classification
									 */else if ((classification.getType() == ClassificationTypes.LISTING || classification
											.getType() == ClassificationTypes.AZ)
											&& isLeaf.booleanValue() == false) {
										TestLog
												.info(testCaseName
														+ " classification type is AZ ot Listing so cache the classification id to query dynamic filter ");

										classificationId = (String) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);

										classificationIds
												.addElement(classificationId);
										TestLog.info(testCaseName
												+ " calssification ids "
												+ classificationId);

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
									TestLog.info(testCaseName
											+ " General Exception ");
								}
							}
						} else
							TestLog.info(testCaseName
									+ " metadataDescriptorList is Zero ");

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

		if (counter == classificationIds.size()) {
			testCasePass = true;
			stall(0);
		}
	}

	private class MetadataRequestListenerImpl implements
			MetadataRequestListener {

		public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
			MetadataRequestStatus reqStatus = null;
			MetadataDescriptorList metadataDescriptorList = null;
			responseEventFilter = responseEvent;

			TestLog
					.debug(testCaseName
							+ ":MetadataRequestListenerImpl  notifyMetadataResponse(): statusEvent: "
							+ responseEvent);

			if (responseEvent != null) {
				reqStatus = responseEvent.getRequestStatus();
			}

			if (reqStatus != null) {
				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					counter++;
					TestLog
							.debug(testCaseName
									+ ": MetadataRequestListenerImpl notifyMetadataResponse(): counter: "
									+ counter);
					// Get the metadata descriptor list.
					metadataDescriptorList = responseEvent.getDescriptorList();

					if (metadataDescriptorList != null) {
						TestLog
								.debug(testCaseName
										+ ": MetadataRequestListenerImpl notifyMetadataResponse(): Size: "
										+ metadataDescriptorList.size());
						if (metadataDescriptorList.size() > 0) {

							if (queryForFilters == true) {
								queryForFilters = false;
								for (int i = 0; i < metadataDescriptorList
										.size(); i++) {

									MetadataDescriptor metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
											.elementAt(i);

									try {

										Boolean isLeaf = (Boolean) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
										Classification classification = (Classification) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
										TestLog
												.info(testCaseName
														+ " MetadataRequestListenerImpl  isLeaf :"
														+ isLeaf);

										String classificationId = (String) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
										TestLog
												.info(testCaseName
														+ "MetadataRequestListenerImpl classificationId "
														+ classificationId);
										if (classification != null) {
											dynamicFilterHelper
													.printClassification(classification);

											TestLog
													.info(testCaseName
															+ "MetadataRequestListenerImpl GOT FILTERS  ");
										}
										if (isLeaf.booleanValue() == false) {
											TestLog
													.info(testCaseName
															+ "not leaf query for subClassification ");

											MetadataDescriptorList mdsublist = classification
													.getSubClassificationList();
											for (int index = 0; index < metadataDescriptorList
													.size(); index++) {
												MetadataDescriptor subMetadataDescriptor = (MetadataDescriptor) mdsublist
														.elementAt(index);

												try {
													Classification childClassification = (Classification) subMetadataDescriptor
															.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

													Boolean isLeafBoolean = (Boolean) subMetadataDescriptor
															.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
													TestLog
															.info(testCaseName
																	+ " getSubClassification:  isLeaf :"
																	+ isLeaf);
													String classificationIdString = (String) subMetadataDescriptor
															.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
													TestLog
															.info(testCaseName
																	+ " getSubClassification : classificationId :"
																	+ classificationIdString);

													TestLog
															.info(testCaseName
																	+ " chilpd classification type :"
																	+ childClassification
																			.getType());
													/*
													 * if classification type is
													 * LISTING or AZ and not a
													 * leaf query for get
													 * classification id and
													 * query Filter
													 * classification
													 */
													if ((childClassification
															.getType() == ClassificationTypes.LISTING || childClassification
															.getType() == ClassificationTypes.AZ)) {

														classificationIds
																.addElement(classificationIdString);

													}

													dynamicFilterHelper
															.printClassification(childClassification);

												} catch (Exception e) {
													TestLog.info(testCaseName
															+ " exception  ");
												}
											}
										}
									} catch (IllegalArgumentException e) {
										TestLog
												.info(testCaseName
														+ " MetadataRequestListenerImpl  IllegalArgumentException "
														+ e.getMessage());

									} catch (MetadataException e) {
										TestLog
												.info(testCaseName
														+ "MetadataRequestListenerImpl  MetadataException "
														+ e.getMessageId());
									} catch (Exception e) {
										TestLog
												.info(testCaseName
														+ "MetadataRequestListenerImpl  Exception ");
									}
								}

							}

						}
					}

					break;
				case MetadataRequestStatus.TIMEDOUT:
				case MetadataRequestStatus.PARTIAL:
				case MetadataRequestStatus.FAILURE:
					TestLog
							.debug(testCaseName
									+ ": MetadataRequestListenerImpl notifyMetadataResponse(): status: "
									+ reqStatus.getStatus());
					break;
				}
			}

			boolean isDetroyed = dynamicFilterHelper.destroyAll(
					metadataRequest, responseEvent);
			TestLog
					.debug(testCaseName
							+ ": MetadataRequestListenerImpl notifyMetadataResponse(): isDetroyed: "
							+ isDetroyed);

			if (counter < classificationIds.size()) {
				if (reqStatus.getStatus() == MetadataRequestStatus.SUCCESS) {
					queryForFilter(counter);
					TestLog
							.info(testCaseName
									+ "  MetadataRequestListenerImpl notifyMetadataResponse MDM query");
				}
			}

		}

	}

}
