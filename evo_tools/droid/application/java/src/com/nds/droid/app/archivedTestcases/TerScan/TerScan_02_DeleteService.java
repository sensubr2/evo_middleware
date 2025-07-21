/*****************************************************************************
 *  Copyright (c) 2010       : CISCO
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or  issued  to any third party.
 ******************************************************************************
 *
 *  Project Name         : Evolution PVR Metadata
 *  Task/Module Name     : TerScan
 *  File Name            : TerScan_02_DeleteService
 *  Author               :
 *  Originated           :
 *  Description          : TC to delete a FTA service which is stored
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.TerScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/** TestCase to perform Delete one service.
 * PreRequest to run TerScan_01_ScanStoreTuneFTAService TC
 */

public class TerScan_02_DeleteService extends TestCase {

	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList epgServiceList = null;
	/* Testcase status */
	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam tcp) {
		TestLog.debug("TerScan_02_DeleteService inside init");
		serviceListHelper = new ServiceListHelper();
		return true;
	}

	public void execute() {

		TestLog.debug("TerScan_02_DeleteService inside execute");
		clearStoredServiceList();
		stall(TerScanSuite.TER_SCAN_WAIT_10_SEC);
	}

	/**
	 * This method deletes all the stored services.
	 *
	 * @return true, if successful
	 */
	private void clearStoredServiceList() {
		int totalService = 0;

		/* Start: Get other network stored services */
		try {
			epgServiceList = serviceListHelper
					.getOtherNetworkServiceList(
							Service.DELIVERY_TYPE_TERRESTRIAL,
							EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

			totalService = epgServiceList.size();

			TestLog.debug("EpgServiceList size = " + epgServiceList.size());

			if (epgServiceList != null) {
				if (epgServiceList.size() > 0) {
					epgServiceList
							.remove(TerScanSuite.DEFAULT_SERVICE_INDEX);
					commitServiceListChanges();
				}
			}

			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

			epgServiceList = serviceListHelper
					.getOtherNetworkServiceList(
							Service.DELIVERY_TYPE_TERRESTRIAL,
							EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

			if ((totalService - 1) == epgServiceList.size()) {
				status = true;
				TestLog.debug("EpgServiceList size After Deleting one service = "
						+ epgServiceList.size());
			}

			if (0 < epgServiceList.size()) {
				if (true == TerScanUtil.tuneTerDefaultFTAService()) {
					TestLog.debug("Tuning successs for default service after deletion ");
				} else {
					TestLog.debug("Tuning failure for default service after deletion ");
				}
			} else {
				if (true == TerScanUtil.tuneToDefaultBATService()) {
					TestLog.debug("Tuning successs for default BAT service after deletion ");
				} else {
					TestLog.debug("Tuning failure for default BAT service after deletion ");
				}
			}

		} catch (Exception e) {
			e.printStackTrace();
			TestLog.debug("DELETE, Exception is occured !!!!!");
		}
	}

	/**
	 * This method commits the changes made on stored service list.
	 */
	private void commitServiceListChanges() {
		try {
			PersistentStoreManager.getInstance().commit(
					EPGServiceList.LIST_CATEGORY_OTHER_NETWORK_STORED);
		} catch (Exception e) {
			e.printStackTrace();
			TestLog.debug("commitServiceListChanges, Exception is occured !!!!!");
		}
	}

	public void unInit() {

		TestLog.debug("TerScan_02_DeleteService inside uninit:");

		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}

		serviceListHelper = null;

		if (status == true)
			setResult(PASS);
		else
			setResult(FAIL);
	}
}
