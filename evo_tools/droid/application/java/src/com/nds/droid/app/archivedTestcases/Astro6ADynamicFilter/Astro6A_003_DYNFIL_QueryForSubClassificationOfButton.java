package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;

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
 * 
 * Query for SubClassification of classification : type = button
 * 
 * */

public class Astro6A_003_DYNFIL_QueryForSubClassificationOfButton extends
		TestCase implements MetadataRequestListener {

	private String testCaseName = "Astro6A_003_DYNFIL_QueryForSubClassificationOfButton ";
	private DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
	private MetadataRequest metadataRequest;
	private boolean testCasePass;
	private MetadataDescriptorList medataDiscriptorlist;
	private MetadataResponseEvent responseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + " init start ");
		Hashtable hashtable = new Hashtable();
		String langValue = DynamicFilterHelper.TEST_LANG_VALUE;
		int expandLevel = DynamicFilterHelper.TEST_EXPAND_LEVEL;
		hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				langValue));
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				DynamicFilterHelper.CLASSIFICATION_ID_BUTTON);
		hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
				new Integer(expandLevel));
		hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_TYPE),
				dynamicFilterHelper.getClassificationKeys());
		int[] paramArr = new int[3];
		paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
		paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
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
			TestLog.info(testCaseName
					+ " init MetadataException  while quering MDM "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(testCaseName + " init ends ");
		return true;
	}

	public void execute() {
		TestLog.info(testCaseName + "excute start");
		if (this.medataDiscriptorlist != null
				&& this.medataDiscriptorlist.size() > 0) {
			boolean isSubclassificationAvailble = dynamicFilterHelper
					.getSubClassification(this.medataDiscriptorlist);
			if (isSubclassificationAvailble) {
				testCasePass = true;
				TestLog.info(testCaseName + "Test Case Pass");
			}
		}
		TestLog.info(testCaseName + "excute ends");

	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit() start");

		TestLog.info(testCaseName + "unInit() is Test case pass "
				+ testCasePass);
		dynamicFilterHelper.detroy();
		boolean isDetroyed = dynamicFilterHelper.destroyAll(metadataRequest,
				responseEvent);
		TestLog.debug(testCaseName + ": notifyMetadataResponse(): isDetroyed: "
				+ isDetroyed);

		if (testCasePass && isDetroyed)
			setResult(PASS);
		else
			setResult(FAIL);

		System.gc();

		dynamicFilterHelper = null;
		metadataRequest = null;
		responseEvent = null;
		medataDiscriptorlist = null;
		TestLog.info(testCaseName + "unInit() end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug(testCaseName
				+ ": notifyMetadataResponse(): statusEvent: " + responseEvent);

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();
			this.responseEvent = responseEvent;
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
						this.medataDiscriptorlist = mdList;
						TestLog.info("GOT results Test case pass");
						stall(0);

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
	}
}
