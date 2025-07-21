package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.Classification;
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
 * Query For a classification type Filter
 * */

public class Astro6A_002_DYNFIL_QueryForClassificationFilter extends TestCase
		implements MetadataRequestListener {

	private String testCaseName = "Astro6A_002_DYNFIL_QueryForClassificationFilter ";
	private DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private MetadataDescriptorList mdList = null;
	private MetadataResponseEvent responseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");
		Hashtable hashtable = new Hashtable();
		String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
		int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				langValue));

		/**
		 * Classification id hard coded due to query Filter Type classification
		 * in root level itself
		 */
		/*
		 * hashtable .put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
		 * "509");
		 */
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				DynamicFilterHelper.CLASSIFICATION_ID_FILTER);

		hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
				new Integer(expandLevel));
		Integer[] array = new Integer[1];
		array[0] = new Integer(
				DynamicFilterHelper.TEST_CLASSIFICATION_TYPE_FILTER);
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				array);

		int[] paramArr = new int[4];
		paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS;
		paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
		paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
		paramArr[3] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;

		try {
			ParamBag paramBag = dynamicFilterHelper.getParamBag(paramArr);
			RequestInfo requestInfo = dynamicFilterHelper.getrequestInfo(
					RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);
			metadataRequest = dynamicFilterHelper.getMDMRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
		} catch (MetadataException e) {
			TestLog.info(testCaseName + " init MetadataException  "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(testCaseName + " init ends ");
		return true;
	}

	public void execute() {

		TestLog.info(testCaseName + "excute start");

		if (mdList != null) {
			TestLog.debug(testCaseName + ": notifyMetadataResponse(): Size: "
					+ mdList.size());
			if (mdList.size() > 0) {
				for (int i = 0; i < mdList.size(); i++) {
					MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
							.elementAt(i);
					TestLog.info("AAAA");
					try {
						Boolean isLeaf = (Boolean) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
						TestLog.info(testCaseName + "  isLeaf :" + isLeaf);

						Classification classification = (Classification) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
						dynamicFilterHelper.printClassification(classification);

						String classificationId = (String) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
						TestLog.info(testCaseName + "  classificationId :"
								+ classificationId);
						testCasePass = true;
					} catch (IllegalArgumentException e) {
						TestLog
								.info(testCaseName
										+ " IllegalArgumentException "
										+ e.getMessage());

					} catch (MetadataException e) {
						TestLog.info(testCaseName + " MetadataException "
								+ e.getMessageId());
					} catch (Exception e) {
						TestLog.info(testCaseName + " Exception ");
					}
				}

			}
		} else {
			TestLog.info(testCaseName + "excute: test case fail  ");
		}

		TestLog.info(testCaseName + "excute ends");

	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");
		
		boolean isDetroyed = dynamicFilterHelper.destroyAll(metadataRequest,
				responseEvent);
		TestLog.debug(testCaseName + ": notifyMetadataResponse(): isDetroyed: "
				+ isDetroyed);
		
		dynamicFilterHelper.detroy();
		TestLog.info(testCaseName + "unInit() is Test case pass ? "
				+ testCasePass);
		if (testCasePass == true)
			setResult(PASS);
		else
			setResult(FAIL);

		metadataRequest = null;
		dynamicFilterHelper = null;

		TestLog.info(testCaseName + "unInit() end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;

		this.responseEvent = responseEvent;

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

	}

}
