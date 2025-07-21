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
 *  File Name            : TerScan_01_ScanStoreTuneFTAService
 *  Author               :
 *  Originated           :
 *  Description          : TC to perform startNetworkScan, store and tune to service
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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/* TestCase to perform startNetworkScan operation, once we get searchComplete notification
 * create the service list for the services found in other network, */

public class TerScan_01_ScanStoreTuneFTAService extends TestCase implements
		NetworkScanStatusListener {

	private TransportStreamManager tpStreamMgr;

	NetworkConfig netConfig = null;

	private ServiceListHelper serviceListHelper = null;

	/** The network info list. */
	private NetworkInformationList networkInfoList = null;

	/** Service list */
	EPGServiceList epgServiceList = null;

	/** Testcase status */
	boolean status = false;

	/** The current network info index. */
	private int currentNetworkInfoIndex = 0;

	/** The total network info count. */
	private int totalNetworkInfoCount = 0;

	public boolean init(String SequenceId, TestCaseParam tcp) {
		boolean returnStatus = false;
		TestLog.debug("TerScan_01_ScanStoreTuneFTAService inside init");

		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();
		serviceListHelper = new ServiceListHelper();

		try {
			/* Get NetworkInformationList object */
			networkInfoList = tpStreamMgr
					.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_TERRESTRIAL);
			totalNetworkInfoCount = networkInfoList.size();

			/* Register NetworkScanStatusListener for receiving ALL_NOTICIATIONS */
			TestLog.debug("registerNetworkScanStatusListener:");
			tpStreamMgr.registerNetworkScanStatusListener(
							TransportStreamManager.REGISTER_ALL_NOTICIATIONS,
							this);
			returnStatus = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgument: ");
		} catch (Exception e) {
			e.printStackTrace();
			TestLog.debug("init:: Exception ");
		}

		return returnStatus;
	}

	public void execute() {
		TestLog.debug("TerScan_01_ScanStoreTuneFTAService inside execute");

		TestLog.debug("Start network Scan:");
		scan();
		stall(TerScanSuite.TER_SCAN_WAIT_600_SEC);
		TestLog.debug("Start network End:");
	}

	public void scan() {
		NetworkInformation networkInfo = (NetworkInformation) networkInfoList
				.get(currentNetworkInfoIndex);

		if (networkInfo != null) {
			try {
				NetworkSearchFilter filter = NetworkSearchFilter
						.getOtherNetworkSearchFilter();

				filter.setSearchMode(NetworkSearchFilter.SEARCH_MODE_FTA_ONLY);
				filter.setSearchType(NetworkSearchFilter.SEARCH_TYPE_AUTO_SCAN);
				filter.setNetworkType(NetworkInformation.NETWORK_INFO_TYPE_TERRESTRIAL);
				filter.setScanType(NetworkSearchFilter.SCAN_TYPE_SERVICE_SCAN);
				filter.stopScanOnTSFound(true);

				TestLog.debug("Initiating network Scan:");
				tpStreamMgr.startNetworkScan(filter, networkInfo, true);

			} catch (IllegalArgumentException e) {
				TestLog.debug("got IllegalArgumentException:");
			} catch (TransportStreamException e) {
				TestLog.debug("TransportStreamException: ");
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameter");
			}
		}
	}

	/**
	 * This method continues terrestrial scan on next available network
	 * information or enable the stream after scan completion and notifies the
	 * scan listener.
	 */
	protected boolean isScanContinued() {
		boolean isScanContinued = false;
		currentNetworkInfoIndex++;
		if (currentNetworkInfoIndex < totalNetworkInfoCount) {
			scan();
			isScanContinued = true;
		}
		return isScanContinued;
	}

	public void notifyNetworkScanStatus(NetworkScanStatusEvent scanStatus) {

		TestLog.debug("notifyNetworkScanStatus, status : "
				+ scanStatus.getScanStatus() + " and network_type : "
				+ scanStatus.getNetworkType());

		switch (scanStatus.getScanStatus()) {
		case NetworkScanStatusListener.SEARCH_STARTED:
			TestLog.debug("ScanStatus: Search started...");
			break;
		case NetworkScanStatusListener.SEARCH_FOUND_NEW_TRANSPORT:
			TestLog.debug("ScanStatus: Search found new transport");

			break;
		case NetworkScanStatusListener.SEARCH_PROGRESS:
			TestLog.debug("ScanStatus: Search in progress....");

			break;
		case NetworkScanStatusListener.SEARCH_COMPLETED:
			TestLog.debug("ScanStatus: Search completed currentNetworkInfoIndex "
					+ currentNetworkInfoIndex
					+ " and totalNetworkInfoCount : "
					+ totalNetworkInfoCount);

			/** Move to next network */
			if (false == isScanContinued()) {
				if (true == commitSearchList()) {
					if (true == TerScanUtil.tuneTerDefaultFTAService()) {
						status = true;
					}
				}
			}
			break;

		case NetworkScanStatusListener.SEARCH_FOUND_NEW_SERVICE:
			TestLog.debug("ScanStatus: Search found new service ");
			break;
		default:
			TestLog.debug("ScanStatus: Default:");
			break;
		}
	}



	/**
	 * This method commits the changes made on searched service list.
	 */
	private boolean commitSearchList() {
		boolean serviceListUpdated = false;
		EPGServiceList epgStoredServiceList = null;

		/* Start: Get other network services found in the scan */
		try {
			epgServiceList = serviceListHelper
					.getOtherNetworkServiceList(
							Service.DELIVERY_TYPE_TERRESTRIAL,
							EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH);

			TestLog.debug("EpgServiceList size = " + epgServiceList.size());

			if (epgServiceList != null) {
				if (epgServiceList.size() > 0) {
					try {
						epgStoredServiceList = serviceListHelper
								.getOtherNetworkServiceList(
										Service.DELIVERY_TYPE_TERRESTRIAL,
										EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

						for (int i = 0; i < epgServiceList.size(); i++) {
							epgStoredServiceList.add(epgServiceList.get(i));
						}

						PersistentStoreManager.getInstance().commit(
								epgStoredServiceList, 0);
						serviceListUpdated = true;
					} catch (Exception e) {
						e.printStackTrace();
						TestLog.debug("commitSearchList:: Exception ");
					}
				}
			}

			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

			/* End: Get other network services found in the scan */
			stall(TerScanSuite.END_WAIT);

		} catch (Exception e) {
			TestLog.debug("commitSearchList: Exception is occured !!!!!");
		}
		return serviceListUpdated;
	}

	public void unInit() {

		TestLog.debug("TerScan_01_ScanStoreTuneFTAService inside uninit:");
		TestLog.debug("deRegisterNetworkScanStatusListener:");
		/* Deregister the listeners registered */
		tpStreamMgr.deRegisterNetworkScanStatusListener(this);

		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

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
