package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.droid.app.testcases.RMD.RMDSuite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
 * <h2><strong>Query for Classification type Button</strong></h2>
 * 
 * */

public class Astro6A_001_DYNFIL_QueryForClassificationButton extends TestCase
		implements MetadataRequestListener {

	private String testCaseName = "Astro6A_001_DYNFIL_QueryForClassificationButton ";
	private DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private MetadataDescriptorList mdList = null;
	private MetadataResponseEvent responseEvent;
	private boolean status;

	private Hashtable hashtable;
	int[] paramArr;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");
		ParamBag paramBag = null;
		RequestInfo requestInfo = null;
		hashtable = new Hashtable();
		String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
		int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
		
		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				new String(langValue)));
		
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				DynamicFilterHelper.CLASSIFICATION_ID_BUTTON); 
		
		hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
				new Integer(expandLevel));
		
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				dynamicFilterHelper.getClassificationKeys());
		
		hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				DynamicFilterHelper.TEST_CATALOGUE_ID_DROID_STRING);
		
		hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
				DynamicFilterHelper.TEST_REGION_ID_DROID_STRING );
		
		paramArr = new int[5];
		paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
		paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
		paramArr[3] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
		paramArr[4] = MetadataPropertyType.PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS;
		

		try {
			paramBag = dynamicFilterHelper.getParamBag(paramArr);
			requestInfo = dynamicFilterHelper.getrequestInfo(
					RequestInfo.CLASSIFICATION_HIERARCHY, hashtable);
			metadataRequest = dynamicFilterHelper.getMDMRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);

			metadataRequest.send();

			stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
			status = true;
		} catch (MetadataException e) {
			TestLog.info(testCaseName
					+ " init:  MetadataException while requesting MDM  "
					+ e.getMessageId());
		}

		TestLog.info(testCaseName + " init ends ");
		return status;
	}

	public void execute() {

		TestLog.info(testCaseName + "excute start");

		if (mdList != null) {
			TestLog.debug(testCaseName + ": excute(): Size: " + mdList.size());
			if (mdList.size() > 0) {

				/**
				 * Get the classification key and compare with input
				 * classification Key what we passed when querying for MDM
				 * request
				 * */

				Vector classificationkeyVector = dynamicFilterHelper
						.getClassification(mdList);

				Vector suiteClassifiactionKey = new Vector();
				for (int j = 0; j < dynamicFilterHelper.getClassificationKeys().length; j++) {
					suiteClassifiactionKey.addElement((dynamicFilterHelper
							.getClassificationKeys())[j]);

				}

				int counter = 0;
				for (int i = 0; i < classificationkeyVector.size(); i++) {
					Integer key = (Integer) classificationkeyVector
							.elementAt(i);
					TestLog.debug(testCaseName
							+ ": execute: classification   key  " + key);
					for (int j = 0; j < suiteClassifiactionKey.size(); j++) {
						TestLog.debug(testCaseName
								+ ": execute of suite  key  "
								+ ((Integer) suiteClassifiactionKey
										.elementAt(j)).intValue());
						if (key.intValue() == ((Integer) suiteClassifiactionKey
								.elementAt(j)).intValue()) {
							TestLog.info(testCaseName
									+ " classification key Match Found ");
							counter++;
						}

					}

				}
				TestLog.info(testCaseName + " counter " + counter);

				if (counter == classificationkeyVector.size()) {
					testCasePass = true;
					TestLog.info("GOT results Test case pass");
				} else {
					TestLog.info(" results not correct test case  case FAIL ");
				}

			}
		} else
			TestLog.info(testCaseName + "Metada list is null ");

		TestLog.info(testCaseName + "excute ends");
	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");

		dynamicFilterHelper.detroy();
		boolean isDetroyed = dynamicFilterHelper.destroyAll(metadataRequest,
				responseEvent);
		TestLog.info(testCaseName + "unInit() is Test case pass "
				+ testCasePass);
		TestLog.debug(testCaseName + ": notifyMetadataResponse(): isDetroyed: "
				+ isDetroyed);

		if (testCasePass && isDetroyed)
			setResult(PASS);
		else
			setResult(FAIL);

		metadataRequest = null;
		responseEvent = null;
		dynamicFilterHelper = null;
		mdList = null;
		hashtable = null;
		paramArr = null;
		System.gc();
		TestLog.info(testCaseName + "unInit() end");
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
				stall(0);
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
