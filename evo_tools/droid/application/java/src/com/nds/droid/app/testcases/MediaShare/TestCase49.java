package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase49.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.core.dlna.BrowseResponseEvent;
import com.nds.core.dlna.BrowseResponseListener;
import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceBrowser;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.HNDObject;
import com.nds.core.dlna.HNDObjectList;
import com.nds.core.dlna.HNDObjectLocator;
import com.nds.core.dlna.SortCriteria;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to getParentobject Locator from HNDObject from and verify */

public class TestCase49 extends TestCase implements BrowseResponseListener,
		DLNADeviceUpdateListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private DLNADevice dlnaDevice = null;

	private DeviceBrowserSettings browserSettings = null;

	private DLNABrowseHandler dlnaBrowseHandler = null;

	private DLNADeviceBrowser dlnaDeviceBrowser = null;

	private BrowseRequestParams browseRequestParameters = null;

	private TestCaseParam tcp = null;

	private HNDObjectList hndObjList = null;

	private HNDObject hndObject = null;

	private HNDObjectLocator hndParentObjectLocator = null;

	private SortCriteria sortCriteria = null;

	boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		tcp = param;
		dlnaManager = DLNAManager.getInstance();
		browserSettings = new DeviceBrowserSettings();
		browseRequestParameters = new BrowseRequestParams();
		sortCriteria = new SortCriteria();

		try {
			dlnaDeviceHandler = dlnaManager
					.getDLNADeviceHandler(MediaShareSuite.discoverDeviceType);
			dlnaDeviceHandler.setDeviceDiscoveryFilter(MediaShareSuite.deviceFilter);
			TestLog.debug("Register DLNADeviceUpdateListener:");
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.debug("started DeviceDiscovery:");
			TestLog.debug("wait for 10 seconds");
			stall(10000);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException:" + e.getMessage());
			setResult(FAIL);
		} catch (DLNAException e) {
			TestLog.debug("DLNAException:" + e.getExceptionId());
			setResult(FAIL);
		}

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		if (status) {

			try {
				TestLog.debug("settting sort type as SORT_TYPE_TITLE");
				sortCriteria.setSortType(SortCriteria.SORT_TYPE_TITLE);
				TestLog.debug("settting sort order as SORT_ORDER_ASCENDING");
				sortCriteria.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);

				TestLog.debug("settting sortcriteria to BrowserSettings");
				browserSettings.setSortCriteria(sortCriteria);
				browserSettings.setAcceptLanguage("en");
				TestLog.debug("setting dlnadevice to browserSetting:");
				browserSettings.setDLNADevice(dlnaDevice);

				dlnaBrowseHandler = dlnaManager.getDLNABrowseHandler();
				dlnaDeviceBrowser = dlnaBrowseHandler
						.getDeviceBrowser(browserSettings);
				if (dlnaDeviceBrowser != null) {
					browseRequestParameters.setHNDObjectLoc(dlnaDeviceBrowser
							.getRootHNDObjectLocator());
					browseRequestParameters.setCount(ParameterExtractor
							.getIntParamValue(tcp, "count"));
					browseRequestParameters.setStartIndex(ParameterExtractor
							.getIntParamValue(tcp, "startindex"));
					TestLog.debug("registering browseRequest listner:");
					dlnaDeviceBrowser.browseRequest(browseRequestParameters,
							this);
					stall(10000);
				} else {
					TestLog.debug("dlnaDeviceBrowser object is null :");
					setResult(FAIL);
				}

			} catch (DLNAException e) {
				TestLog.debug("got DLNAException:");
				setResult(FAIL);
			} catch (IllegalArgumentException e) {
				TestLog.debug("got IllegalArgumentException:");
				setResult(FAIL);
			}
		} else {
			TestLog.debug("did not get dlnaDevice:");
			setResult(FAIL);
		}

	}

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {

		TestLog.debug("deviceUpdateReceived and ID:"
				+ deviceUpdateEvent.getId());

		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			if (!status) {
				TestLog.debug("got notification as COMPATIBLE_DEVICE_ADDED:");

				TestLog.debug("trying to get DLNADevice:");
				dlnaDevice = deviceUpdateEvent.getDevice();
				status = true;
			} else {
				TestLog.debug("iggnoring multiple callbacks:");
			}
		}

	}

	public void browseResponseReceived(BrowseResponseEvent browseResponseEvent) {

		TestLog.debug(" got browseResponseReceived notification");

		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.debug("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList.size() > 0) {
					hndObject = (HNDObject) hndObjList.get(0);
					hndParentObjectLocator = hndObject.getParent();
					if (hndParentObjectLocator.getHNDObjectId() == dlnaDeviceBrowser
							.getRootHNDObjectLocator().getHNDObjectId()) {
						TestLog.debug("hndObjectLocator id:"
								+ hndParentObjectLocator.getHNDObjectId());
						TestLog.debug("hndObjectLocator type:"
								+ hndParentObjectLocator.getHNDObjectType());
						TestLog.debug("TestCase Passed:");
						setResult(PASS);
					} else {
						TestLog
								.debug("hndobject locator id is different than the parent object id:"
										+ hndParentObjectLocator
												.getHNDObjectId());
						setResult(FAIL);
					}

				} else {
					TestLog.debug("hndobject List is zero:");
					setResult(FAIL);
				}

			} catch (DLNAException e) {
				TestLog.debug("DLNAException:" + e.getExceptionId());
				setResult(FAIL);
			} catch (IndexOutOfBoundsException e) {
				TestLog.debug("IndexOutOfBoundsException:");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		TestLog.debug("deRegister DLNADeviceUpdateListener:");
		dlnaDeviceHandler.removeDeviceUpdateListener(this);

		TestLog.debug("remove dlnaBrowseHandler:");
		dlnaBrowseHandler.removeDeviceBrowser(dlnaDevice);

		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
			TestLog.debug("stopped DeviceDiscovery:");
		} catch (DLNAException e) {
			TestLog.debug("DLNAException:" + e.getExceptionId());
		}

		dlnaManager = null;

		dlnaDeviceHandler = null;

		dlnaDevice = null;

		browserSettings = null;

		dlnaBrowseHandler = null;

		dlnaDeviceBrowser = null;

		browseRequestParameters = null;

		hndObjList = null;

		hndObject = null;

		hndParentObjectLocator = null;

		sortCriteria = null;

	}

}
