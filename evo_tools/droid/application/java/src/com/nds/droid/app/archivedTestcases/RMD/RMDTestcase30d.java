package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.core.util.PageConfig;
import com.nds.core.util.PageList;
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
 * Validate getNextPage()
 * 
 */

public class RMDTestcase30d extends TestCase implements MetadataRequestListener {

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
	private PageConfig pageConfig;
	private PageList pageList;
	private int pageSize;
	private int startIndex;
	private Vector nextPage;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			pageConfig = new PageConfig();
			filterTable = new Hashtable();
			pageSize = ParameterExtractor.getIntParamValue(tcp, "PAGE_SIZE");
			startIndex = ParameterExtractor
					.getIntParamValue(tcp, "START_INDEX");
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			
			filterTable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			filterTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			filterTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			int[] paramArr = new int[3];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag = manager.createParamBag(paramArr);

			pageConfig.setSize(pageSize);
			pageConfig.setStartIndex(startIndex);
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
									.getPropertyList(
											MetadataPropertyType.PROPERTY_BASE_CONTENT,
											pageConfig);
							if (baseContent != null) {
								RMDSuite.printBaseContent(baseContent);
								nextPage = pageList.getNextPage();
								if (nextPage != null) {
									setResult(PASS);
								}else{
									setResult(FAIL);
								}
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
