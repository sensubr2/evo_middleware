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
 *  File Name               :   TestCase51.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceBrowser;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.core.dlna.SortCriteria;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* TestCase to Create multiple dlnaDeviceBrowser with same dlnadevice */

public class TestCase51 extends TestCase implements
		DeviceDiscoveryStatusListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private DLNADeviceList dlnaDeviceList = null;

	private DLNADevice dlnaDevice = null;

	private DeviceBrowserSettings browserSettings = null;

	private DLNABrowseHandler dlnaBrowseHandler = null;

	private DLNADeviceBrowser dlnaDeviceBrowser = null;

	private TestCaseParam tcp = null;

	private SortCriteria sortCriteria = null;

	boolean status = false;

	private int index = -1;

	private int DeviceListSize = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		dlnaManager = DLNAManager.getInstance();
		browserSettings = new DeviceBrowserSettings();
		sortCriteria = new SortCriteria();
		tcp = param;

		try {
			dlnaDeviceHandler = dlnaManager.getDLNADeviceHandler(MediaShareSuite.discoverDeviceType);
			dlnaDeviceHandler.setDeviceDiscoveryFilter(MediaShareSuite.deviceFilter);
			TestLog.debug("Register DeviceDiscoveryStatusListener:");
			dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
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

		if (status) 
		{
			try
			{
				DeviceListSize = ParameterExtractor.getIntParamValue(tcp, "DeviceListSize");
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();

				if (dlnaDeviceList.size() > 0) 
				{
					TestLog.debug("settting sort type as SORT_TYPE_TITLE");
					sortCriteria.setSortType(SortCriteria.SORT_TYPE_TITLE);
					TestLog.debug("settting sortcriteria to BrowserSettings");
					browserSettings.setSortCriteria(sortCriteria);
					browserSettings.setAcceptLanguage("en");
					dlnaDevice = (DLNADevice) dlnaDeviceList.get(0);
					TestLog.debug("setting dlnadevice to browserSetting:");
					browserSettings.setDLNADevice(dlnaDevice);
					dlnaBrowseHandler = dlnaManager.getDLNABrowseHandler();
					for (index = 0; index <= DeviceListSize; index++)
					{
						dlnaDeviceBrowser = dlnaBrowseHandler.getDeviceBrowser(browserSettings);
					}
					TestLog.debug("didn't throw any Exception So Testcase Passed:");
					setResult(PASS);
				}
				else 
				{
					TestLog.debug("dlnaDeviceList is zero:");
					setResult(FAIL);
				}

			}
			catch (DLNAException e)
			{
				TestLog.debug("got DLNAException So TestCase Failed:");
				setResult(FAIL);
			}
		} 
		else 
		{
			TestLog.debug("did not get dlnaDeviceList:");
			setResult(FAIL);
		}
	}

	public void deviceDiscoveryStatusReceived(DeviceDiscoveryStatus deviceDiscoveryStatus) 
	{

		TestLog.debug("deviceDiscoveryStatusReceived and status:" + deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) 
		{
			TestLog.debug("got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");

				status = true;
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		TestLog.debug("deRegister DeviceDiscoveryStatusListener:");
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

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

		dlnaDeviceList = null;

		dlnaDevice = null;

		browserSettings = null;

		dlnaBrowseHandler = null;

		dlnaDeviceBrowser = null;

		sortCriteria = null;

	}

}
