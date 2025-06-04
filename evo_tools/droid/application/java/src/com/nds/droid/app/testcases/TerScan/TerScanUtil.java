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
 *  File Name            : TerScanUtil.java
 *  Author               :
 *  Originated           :
 *  Description          : Util functions to help teresstrial scan test cases
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.TerScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamManager;

public class TerScanUtil {

	/**
	 * This method tunes to first service of Terestrial FTA service list.
	 */
	public static boolean tuneTerDefaultFTAService() {
		boolean serviceTuned = false;
		EPGServiceList epgServiceList = null;
		ServiceListHelper serviceListHelper = new ServiceListHelper();

		try {
			epgServiceList = serviceListHelper
					.getOtherNetworkServiceList(
							Service.DELIVERY_TYPE_TERRESTRIAL,
							EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

			TestLog.debug("EpgServiceList size = " + epgServiceList.size());

			if (epgServiceList != null) {
				if (epgServiceList.size() > 0) {
					try {
						StreamManager
								.getInstance()
								.tune(((Service) epgServiceList.get(TerScanSuite.DEFAULT_SERVICE_INDEX))
										.getServiceLocator(), true);
						serviceTuned = true;
					} catch (Exception e) {
						e.printStackTrace();
						TestLog.debug("tuneTerDefaultFTAService:: Exception ");
					}
				}
			}

			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

		} catch (Exception e) {
			e.printStackTrace();

			TestLog.debug("SERLIST CREATION, Exception is occured !!!!!");
		}
		return serviceTuned;
	}

	/**
	 * This method tunes to first service of BAT service list.
	 */
	public static boolean tuneToDefaultBATService() {
		boolean serviceTuned = false;
		EPGServiceList epgServiceList = null;
		ServiceListHelper serviceListHelper = new ServiceListHelper();

		try {
			epgServiceList = serviceListHelper.getServiceListWithAllServices();

			TestLog.debug("EpgServiceList size = " + epgServiceList.size());

			if (epgServiceList != null) {
				if (epgServiceList.size() > 0) {
					try {
						StreamManager
								.getInstance()
								.tune(((Service) epgServiceList.get(TerScanSuite.DEFAULT_SERVICE_INDEX))
										.getServiceLocator(), true);
						serviceTuned = true;
					} catch (Exception e) {
						e.printStackTrace();
						TestLog.debug("tuneToDefaultBATService:: Exception ");
					}
				}
			}

			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

		} catch (Exception e) {
			e.printStackTrace();

			TestLog.debug("SERLIST CREATION, Exception is occured !!!!!");
		}
		return serviceTuned;
	}
}
