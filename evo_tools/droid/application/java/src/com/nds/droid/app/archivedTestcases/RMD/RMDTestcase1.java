package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.BaseContent;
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
 * To display the content details based on the filterTypes and requestType of
 * CONTENT_DETAIL
 */

public class RMDTestcase1 extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo requestInfo;

	private Hashtable filterTable;

	private MetadataRequest metadataRequest;

	private ParamBag paramBag;

	private MetadataDescriptor metadataDescriptor;

	private BaseContent baseContent;

	private MetadataResponseEvent metadataResponse;

	private TestCaseParam tcp;

	private String contentIdValue;

	private String contentInstanceIdValue;

	private String langValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			filterTable = new Hashtable();
			
			
			
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
		
			if (RMDSuite.eventLocator != null) {
				filterTable.put(new Integer(MetadataFilterTypes.LOCATOR),
						RMDSuite.eventLocator);
			} else {
				TestLog.info("testcase fail ");
				return false;
			}
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			
			
			
			filterTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			filterTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );
			

			
			
			int[] paramArr = new int[3];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;

			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, filterTable);
			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " LANGUAGE_VALUE " + langValue);
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("Got IllegalArgumentException. Testcase Fail.");
			e1.printStackTrace();
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
			e.printStackTrace();
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			TestLog.debug("Metadata request created.");
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			TestLog.debug("Request send() successfully.");
			stall(RMDSuite.REQUEST_STALL_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
			setResult(FAIL);
		}
	
		TestLog.debug("Inside Execute end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug("RMDTestCase1: notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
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
					TestLog
							.debug("RMDTestCase1: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if (baseContent != null) {
								RMDSuite.printBaseContent(baseContent);
								setResult(PASS);
							}
						} catch (IllegalArgumentException e) {
							TestLog.debug("IllegalArgumentException "
									+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("MetadataException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestCase1: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		TestLog.debug("Inside unInit");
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
			TestLog.debug("MetadataException " + e.getMessageId());
		} catch (Exception e1) {
			TestLog.debug("Unhandled exception.");
		}
	}
}
