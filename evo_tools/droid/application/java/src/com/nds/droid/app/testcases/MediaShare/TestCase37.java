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
 *  File Name               :   TestCase37.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceBrowser;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.HNDObjectLocator;
import com.nds.core.dlna.SortCriteria;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to setHNDObjectLoc and verify by using get method in browseRequestParams*/

public class TestCase37 extends TestCase implements DLNADeviceUpdateListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private DLNADevice dlnaDevice = null;

	private DeviceBrowserSettings BrowserSettings = null;

	private DLNABrowseHandler dlnaBrowseHandler = null;

	private DLNADeviceBrowser dlnaDeviceBrowser = null;

	private HNDObjectLocator hndObjectLocator = null;

	private BrowseRequestParams browseRequestParams = null;

	private SortCriteria sortCriteria = null;

	boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		dlnaManager = DLNAManager.getInstance();
		BrowserSettings = new DeviceBrowserSettings();
		browseRequestParams = new BrowseRequestParams();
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
				BrowserSettings.setSortCriteria(sortCriteria);
				BrowserSettings.setAcceptLanguage("en");
				TestLog.debug("setting dlnadevice to browserSetting:");
				BrowserSettings.setDLNADevice(dlnaDevice);

				dlnaBrowseHandler = dlnaManager.getDLNABrowseHandler();
				dlnaDeviceBrowser = dlnaBrowseHandler
						.getDeviceBrowser(BrowserSettings);
				if (dlnaDeviceBrowser != null) {
					hndObjectLocator = dlnaDeviceBrowser
							.getRootHNDObjectLocator();
					if (hndObjectLocator != null) {
						TestLog.debug("got hndObjectLocator:");
						TestLog
								.debug("try to set hndObjectLocator to browseRequestParams:");
						browseRequestParams.setHNDObjectLoc(hndObjectLocator);

						TestLog
								.debug("try to compare hndObjectLocator using get method:");
						if (hndObjectLocator.compareLocator(browseRequestParams
								.getHNDObjectLoc())) {
							TestLog.debug("Testcase Passed:");
							setResult(PASS);
						} else {
							TestLog.debug("Testcase Failed:");
							setResult(FAIL);
						}
					} else {
						TestLog.debug("hndObjectLocator is null:");
						setResult(FAIL);
					}
				} else {
					TestLog.debug("dlnaDeviceBrowser is null:");
					setResult(FAIL);
				}
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException");
				setResult(FAIL);
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException");
				setResult(FAIL);
			} catch (DLNAException e) {
				TestLog.debug("DLNAException");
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
				TestLog.debug("iggnoring multiple callback:");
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

		BrowserSettings = null;

		dlnaBrowseHandler = null;

		dlnaDeviceBrowser = null;

		hndObjectLocator = null;

		browseRequestParams = null;

		sortCriteria = null;

	}

}
