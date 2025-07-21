/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrBrowseContent    	  
 * 	File Name  				: Mrdvr_013_BrowseRootContainer.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrBrowseContent;

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.core.dlna.BrowseResponseEvent;
import com.nds.core.dlna.BrowseResponseListener;
import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceBrowser;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.HNDObject;
import com.nds.core.dlna.HNDObjectList;
import com.nds.core.dlna.SortCriteria;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/******************************************************************************************************
 * 1) create instance of SortCreteria, get DLNAManager instance. 
 * 2) create  browserSettings instance and set language,SortCriteria and dlnaObject. 
 * 3) Get  DLNA browser handler instance, get DLNA device browser by passing
 * browserSettings object. 
 * 4) create instance of BrowseRequestParams and set HND  object locator. 
 * 5) call browseRequest, wait for notification.
 * 6) check for  BROWSE_REQUEST_SUCCEEDED notification. 7) get the HND object list and display
 * information of Container.
 ********************************************************************************************************/

public class Mrdvr_013_BrowseRootContainer extends TestCase implements
		BrowseResponseListener {

	private DLNADevice dLNADevice;
	private DeviceBrowserSettings browserSettings;
	private DLNABrowseHandler dlnaBrowseHandler;
	private DLNADeviceBrowser dlnaDeviceBrowser;
	private DLNAManager dlnaManger;
	private BrowseRequestParams browseRequestParameters;
	private boolean status;
	private HNDObjectList hndObjList;
	private boolean testCasePass;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer: method:init() started");
		dLNADevice = MrdvrBrowseContentSuite.dlnaDeviceToBrowse;

		TestLog.info("TestCase:Mrdvr_013_BrowseRootContainer: method:init() "
				+ dLNADevice);

		dlnaManger = DLNAManager.getInstance();
		browserSettings = new DeviceBrowserSettings();
		TestLog.debug("setting dlnadevice to browserSetting:");
		if (dLNADevice != null) {
			browserSettings.setDLNADevice(dLNADevice);
		} else
			return false;

		dlnaBrowseHandler = dlnaManger.getDLNABrowseHandler();

		try {
			dlnaDeviceBrowser = dlnaBrowseHandler
					.getDeviceBrowser(browserSettings);
			if (dlnaDeviceBrowser != null) {
				browseRequestParameters = new BrowseRequestParams();
				browseRequestParameters.setHNDObjectLoc(dlnaDeviceBrowser
						.getRootHNDObjectLocator());

				browseRequestParameters.setCount(5);
				browseRequestParameters.setStartIndex(0);

				dlnaDeviceBrowser.browseRequest(browseRequestParameters, this);
				stall(MrdvrBrowseContentSuite.WAITING_DURATION_FOR_BROWSE_RESPONE);
				TestLog.info("wait for 3*60*1000 milisecond seconds");
				status = true;
			} else {
				TestLog.debug("dlnaDeviceBrowser object is null :");

			}
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException  " + e.getMessage());
		} catch (DLNAException e) {
			TestLog.info("DLNAException while browse request   "
					+ e.getExceptionId());
		}
		TestLog
				.info("TestCase: Mrdvr_013_BrowseRootContainer : method:init() end");
		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */

	public void execute() {
		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer : method: execute() started");

		if (testCasePass) {
			TestLog.info("Test case pass");
			setResult(PASS);
		} else {
			TestLog.info("Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer : method: execute() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {
		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer : method: unInit() started");
		TestLog.info("remove dlnaBrowseHandler:");
		dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);
		System.gc();
		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer : method: unInit() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.BrowseResponseListener#browseResponseReceived(com.nds
	 * .core.dlna.BrowseResponseEvent)
	 */
	public void browseResponseReceived(BrowseResponseEvent browseResponseEvent) {

		TestLog
				.info("TestCase:Mrdvr_013_BrowseRootContainer : method: browseResponseReceived notification "
						+ browseResponseEvent.getRequestStatus());

		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.debug("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				TestLog.debug("size of object list :" + hndObjList.size());
				if (hndObjList != null && hndObjList.size() > 0) {
					TestLog.debug("size of object list :" + hndObjList.size());

					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						TestLog
								.info(" HndObject Title "
										+ hndObject.getTitle());
						TestLog.info(" HndObject Creator "
								+ hndObject.getCreator());
						TestLog.info(" HndObject DeviceUDN "
								+ hndObject.getDeviceUDN());
						TestLog.info(" HndObject isRestricted "
								+ hndObject.IsRestricted());
						TestLog.info(" HndObject getIconUrl "
								+ hndObject.getIconUrl());
						TestLog.info(" HndObject ObjectClass "
								+ hndObject.getObjectClass());

						if (hndObject.getTitle() != null) {
							stall(MrdvrBrowseContentSuite.CLEAR_WAITING_TIME);
							testCasePass = true;
						} else {
							TestLog
									.info("Test case fails becouse of null container title");
						}
					}
				} else {
					TestLog.debug("hndObjList is list zero ");
				}

			} catch (DLNAException e) {
				TestLog.debug("DLNAException:" + e.getExceptionId());
			}
		}
	}

}
