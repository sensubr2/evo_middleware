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
 * 	File Name  				: Mrdvr_015_BrowseGetPVRContainerDescriptions.java             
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
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/******************************************************************************************************
 * 1) create instance of SortCreteria, get DLNAManager instance.
 * 2) create  browserSettings instance and set language,SortCriteria and dlnaObject.
 * 3) Get DLNA browser handler  instance, get DLNA device browser by passing browserSettings object.
 * 4) create instance of BrowseRequestParams and set HND object locator. 
 * 5) call browseRequest, wait for notification.
 * 6) check for BROWSE_REQUEST_SUCCEEDED notification.
 * 7) get the HND object list and check for PVR Container , if found display all information of PVR container . 
 ********************************************************************************************************/

public class Mrdvr_015_BrowseGetPVRContainerDescriptions extends TestCase implements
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
				.info("TestCase: Mrdvr_015_BrowseGetPVRContainerDescriptions : method:init() started");
		dLNADevice = MrdvrBrowseContentSuite.dlnaDeviceToBrowse;

		dlnaManger = DLNAManager.getInstance();
		TestLog.debug("settting sort order as SORT_ORDER_ASCENDING");
		browserSettings = new DeviceBrowserSettings();
		TestLog.debug("settting sortcriteria to BrowserSettings");
		TestLog.debug("setting dlnadevice to browserSetting:");
		browserSettings.setDLNADevice(dLNADevice);

		dlnaBrowseHandler = dlnaManger.getDLNABrowseHandler();
		try {
			dlnaDeviceBrowser = dlnaBrowseHandler
					.getDeviceBrowser(browserSettings);
			if (dlnaDeviceBrowser != null) {
				browseRequestParameters = new BrowseRequestParams();
				browseRequestParameters.setHNDObjectLoc(dlnaDeviceBrowser
						.getRootHNDObjectLocator());

				dlnaDeviceBrowser.browseRequest(browseRequestParameters, this);
				stall(MrdvrBrowseContentSuite.WAITING_DURATION_FOR_BROWSE_RESPONE);
				TestLog
						.info("wait for "
								+ MrdvrBrowseContentSuite.WAITING_DURATION_FOR_BROWSE_RESPONE
								+ " milisecond seconds");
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
				.info("TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions : method:init() end");
		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */

	public void execute() {
		TestLog
				.info("TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions : method: execute() started");

		if (testCasePass) {
			TestLog.info("Test case pass");
			setResult(PASS);
		} else {
			TestLog.info("Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions : method: execute() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {
		TestLog
				.info("TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions : method: unInit() started");

		TestLog.info("remove dlnaBrowseHandler:");
		dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);
		TestLog
				.info("TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions : method: unInit() end");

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
				.debug(" TestCase:Mrdvr_015_BrowseGetPVRContainerDescriptions  method: browseResponseReceived notification "
						+ browseResponseEvent.getRequestStatus());

		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.debug("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList != null && hndObjList.size() > 0) {
					TestLog.debug("size of object list :" + hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						TestLog
								.info(" HndObject Title "
										+ hndObject.getTitle());
						if (hndObject.getTitle().equals("PVR")) {
							TestLog.info("PVR Container's  Title  "
									+ hndObject.getTitle());
							TestLog.info("PVR Container's  creator "
									+ hndObject.getCreator());
							TestLog.info("PVR Container's  DeviceUDN "
									+ hndObject.getDeviceUDN());
							TestLog.info("PVR Container's  IconUrl "
									+ hndObject.getIconUrl());
							TestLog.info("PVR Container's  Rating "
									+ hndObject.getRating());
							TestLog.info("PVR Container's  Source "
									+ hndObject.getSource());
							TestLog.info("PVR Container's  WriteStatus "
									+ hndObject.getWriteStatus());
							TestLog.info("PVR Container's  IsRestricted "
									+ hndObject.IsRestricted());
							TestLog.info("PVR Container's  IsRestricted "
									+ hndObject.IsRestricted());
							TestLog.info("PVR Container's  Parent "
									+ hndObject.getParent());
							TestLog
									.info("PVR Container's  Parent's HNDObjectId "
											+ hndObject.getParent()
													.getHNDObjectId());
							TestLog
									.info("PVR Container's  Parent's HNDObjectType "
											+ hndObject.getParent()
													.getHNDObjectType());
							TestLog.info("PVR Container's  Parent's Type "
									+ hndObject.getParent().getType());
							testCasePass = true;
							stall(MrdvrBrowseContentSuite.CLEAR_WAITING_TIME);
						}

					}
				} else {
					TestLog.debug("hndObjList is lass zero ");
				}

			} catch (DLNAException e) {
				TestLog.debug("DLNAException:" + e.getExceptionId());
			}
		}
	}

}
