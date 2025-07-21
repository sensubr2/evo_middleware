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
 * 	File Name  				: Mrdvr_017_BrowseMultipleDevices.java             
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
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.HNDObject;
import com.nds.core.dlna.HNDObjectList;
import com.nds.core.dlna.SortCriteria;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*
 * Pre-condition for this test case: 2 devices(MRDVR STB's) must be connected in network as sharable. 
 * */
/***************************************************************************************************************
 * 1) create instance of SortCreteria, get DLNAManager instance. 2) create
 * browserSettings instance and set language,SortCriteria and dlnaObject. 3) Get
 * DLNA browser handler instance, get DLNA device browser by passing
 * browserSettings object. 4) create instance of BrowseRequestParams and set HND
 * object locator. 5) call browseRequest on first device , wait for
 * notification. 6) check for BROWSE_REQUEST_SUCCEEDED notification , destroy
 * previous browse request and request second browse wait for notification. 7)
 * start third browse request and wait for notification once we get
 * BROWSE_REQUEST_SUCCEEDED for second browse request. 8) check for third browse
 * response, if received pass the test cases/
 ********************************************************************************************************/

public class Mrdvr_017_BrowseMultipleDevices extends TestCase implements
		BrowseResponseListener {

	private DLNADevice dLNADevice;
	private SortCriteria sortCriteria;
	private DeviceBrowserSettings browserSettings;
	private DLNABrowseHandler dlnaBrowseHandler;
	private DLNADeviceBrowser dlnaDeviceBrowser;
	private DLNAManager dlnaManger;
	private BrowseRequestParams browseRequestParameters;
	private boolean status;
	private HNDObjectList hndObjList;
	private boolean testCasePass;
	private boolean firstBrowseRequestSucess;
	private boolean secondBrowseRequestSucess;
	private boolean thirdBrowseRequestSucess;
	private DLNADeviceList dLNADeviceList;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices: method:init() started");

		dLNADeviceList = MrdvrBrowseContentSuite.dlnaDeviceList;

		if (dLNADeviceList != null && dLNADeviceList.size() > 0) {
			TestLog.info(" device list   " + dLNADeviceList.size());

			dLNADevice = (DLNADevice) dLNADeviceList.get(0);
			dlnaManger = DLNAManager.getInstance();
			browserSettings = new DeviceBrowserSettings();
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

					browseRequestParameters.setCount(5);
					browseRequestParameters.setStartIndex(0);

					dlnaDeviceBrowser.browseRequest(browseRequestParameters,
							this);
					stall(MrdvrBrowseContentSuite.WAITING_DURATION_FOR_BROWSE_RESPONE);
					TestLog.info("wait for 8*6*1000 milisecond seconds");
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

		} else {
			TestLog
					.info("TestCase:Mrdvr_017_BrowseMultipleDevices: method:init() device list is null or zero ");

		}

		TestLog
				.info("TestCase: Mrdvr_017_BrowseMultipleDevices : method:init() status "
						+ status);
		TestLog
				.info("TestCase: Mrdvr_017_BrowseMultipleDevices : method:init() end");

		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */

	public void execute() {
		TestLog
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: execute() started");

		if (firstBrowseRequestSucess)
			if (secondBrowseRequestSucess)
				// if (thirdBrowseRequestSucess)
				testCasePass = true;
			// else
			// TestLog
			// .info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: execute() testcase Fail thirdBrowseRequestSucess is "
			// + thirdBrowseRequestSucess);
			else
				TestLog
						.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: execute() testcase Fail  secondBrowseRequestSucess is "
								+ secondBrowseRequestSucess);
		else
			TestLog
					.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: execute() testcase Fail firstBrowseRequestSucess is "
							+ firstBrowseRequestSucess);

		if (testCasePass) {
			TestLog.info("Test case pass");
			setResult(PASS);
		} else {
			TestLog.info("Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: execute() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */

	public void unInit() {
		TestLog
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: unInit() started");

		TestLog.info("remove dlnaBrowseHandler:");
		dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);
		TestLog
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: unInit() end");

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
				.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: browseResponseReceived notification "
						+ browseResponseEvent.getRequestStatus());
		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.debug("request status :"
					+ browseResponseEvent.getRequestStatus());
			if (firstBrowseRequestSucess == false) {
				TestLog
						.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: browseResponseReceived notification  first browse recived ");

				try {
					hndObjList = browseResponseEvent.getHNDObjectList();
					if (hndObjList != null && hndObjList.size() > 0) {
						TestLog.debug("size of object list :"
								+ hndObjList.size());
						for (int i = 0; i < hndObjList.size(); i++) {
							HNDObject hndObject = (HNDObject) hndObjList.get(i);
							TestLog.info(" HndObject Title "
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
							stall(MrdvrBrowseContentSuite.CLEAR_WAITING_TIME);
							firstBrowseRequestSucess = true;
						}
						TestLog
								.info("remove dlnaBrowseHandler: of first object");
						dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);
						if (dLNADeviceList != null && dLNADeviceList.size() > 1) {

							dLNADevice = (DLNADevice) dLNADeviceList.get(1);
							dlnaManger = DLNAManager.getInstance();
							TestLog
									.debug("settting sort order as SORT_ORDER_ASCENDING");
							sortCriteria
									.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
							browserSettings = new DeviceBrowserSettings();
							TestLog
									.debug("setting dlnadevice to browserSetting:");
							browserSettings.setDLNADevice(dLNADevice);

							dlnaBrowseHandler = dlnaManger
									.getDLNABrowseHandler();
							try {
								dlnaDeviceBrowser = dlnaBrowseHandler
										.getDeviceBrowser(browserSettings);
								if (dlnaDeviceBrowser != null) {
									browseRequestParameters = new BrowseRequestParams();
									browseRequestParameters
											.setHNDObjectLoc(dlnaDeviceBrowser
													.getRootHNDObjectLocator());

									browseRequestParameters.setCount(5);
									browseRequestParameters.setStartIndex(0);

									dlnaDeviceBrowser.browseRequest(
											browseRequestParameters, this);
									stall(MrdvrBrowseContentSuite.WAITING_DURATION_FOR_BROWSE_RESPONE);
									TestLog
											.info("wait for 8*6*1000 milisecond seconds");
									status = true;

								} else {
									TestLog
											.debug("dlnaDeviceBrowser object is null :");

								}
							} catch (IllegalArgumentException e) {
								TestLog.info("IllegalArgumentException  "
										+ e.getMessage());
							} catch (DLNAException e) {
								TestLog
										.info("DLNAException while browse request   "
												+ e.getExceptionId());
							}
							TestLog
									.info("Second time browse request "
											+ status);
						} else {
							TestLog
									.info("TestCase:Mrdvr_017_BrowseMultipleDevices: method:init() device list is  not having more than one device");
						}

					} else {
						TestLog.debug("hndObjList is list zero ");
					}

				} catch (DLNAException e) {
					TestLog.debug("DLNAException:" + e.getExceptionId());
				}
			} else if (firstBrowseRequestSucess == true
					&& secondBrowseRequestSucess == false) {
				try {

					TestLog
							.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: browseResponseReceived notification second browse recived ");

					hndObjList = browseResponseEvent.getHNDObjectList();
					if (hndObjList != null && hndObjList.size() > 0) {
						TestLog.debug("size of object list :"
								+ hndObjList.size());
						for (int i = 0; i < hndObjList.size(); i++) {
							HNDObject hndObject = (HNDObject) hndObjList.get(i);
							TestLog.info(" HndObject Title "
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
							stall(MrdvrBrowseContentSuite.CLEAR_WAITING_TIME);
							secondBrowseRequestSucess = true;

							TestLog
									.info("remove dlnaBrowseHandler: of second object");
							dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);
							if (dLNADeviceList != null
									&& dLNADeviceList.size() > 2) {
								dLNADevice = (DLNADevice) dLNADeviceList.get(2);
								status = deviceToBrowse(dLNADevice);
								TestLog.info("Second time browse request "
										+ status);
							} else {
								TestLog
										.info("TestCase:Mrdvr_017_BrowseMultipleDevices: method:init() device list is  not having more than one device");
							}
						}
					} else {
						TestLog.debug("hndObjList is lass zero ");
					}

				} catch (DLNAException e) {
					TestLog.debug("DLNAException:" + e.getExceptionId());
				}

			} else if (firstBrowseRequestSucess == true
					&& secondBrowseRequestSucess == true
					&& thirdBrowseRequestSucess == false) {
				TestLog
						.info("TestCase:Mrdvr_017_BrowseMultipleDevices : method: browseResponseReceived notification  Thiird browse recived ");
				try {
					hndObjList = browseResponseEvent.getHNDObjectList();
					if (hndObjList != null && hndObjList.size() > 0) {
						TestLog.debug("size of object list :"
								+ hndObjList.size());
						for (int i = 0; i < hndObjList.size(); i++) {
							HNDObject hndObject = (HNDObject) hndObjList.get(i);
							TestLog.info(" HndObject Title "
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
							stall(MrdvrBrowseContentSuite.CLEAR_WAITING_TIME);
							thirdBrowseRequestSucess = true;
							TestLog
									.info("remove dlnaBrowseHandler: of third object");
							dlnaBrowseHandler.removeDeviceBrowser(dLNADevice);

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

	private boolean deviceToBrowse(DLNADevice dlnaDevice) {
		boolean status = false;
		sortCriteria = new SortCriteria();
		dlnaManger = DLNAManager.getInstance();
		sortCriteria.setSortType(SortCriteria.SORT_TYPE_TITLE);
		TestLog.debug("settting sort order as SORT_ORDER_ASCENDING");
		sortCriteria.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
		browserSettings = new DeviceBrowserSettings();
		TestLog.debug("settting sortcriteria to BrowserSettings");
		browserSettings.setSortCriteria(sortCriteria);
		browserSettings.setAcceptLanguage("en");
		TestLog.debug("setting dlnadevice to browserSetting:");
		browserSettings.setDLNADevice(dlnaDevice);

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
		return status;
	}

}
