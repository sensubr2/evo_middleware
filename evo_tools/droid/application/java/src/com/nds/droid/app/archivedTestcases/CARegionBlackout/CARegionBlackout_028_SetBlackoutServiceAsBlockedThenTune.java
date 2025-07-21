/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  CA region blackout
 *  File Name           	:  CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune.java
 *  Description				:  Tuning to the CA region blacked out region which is also a
 *  						:  blocked service and expecting the proper notification.
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.stream.StreamManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Tuning to the CA blacked out region which is also set as blocked service 
 * Steps: 
 * 1. Register a listener for CA black out notification. 
 * 2. Tune to the service (Which is configured as Black out service in HE for Droid testing) 
 * 3. Once required notification is received then test case is passed.
 */
public class CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune extends TestCase
		implements StreamStateListener, CAStatusListener {

	int servIndx; 				//Index of the service which is blacked out
	TestCaseParam tcp;
	boolean status;
	boolean gotCABlackOut;
	boolean streamStop;
	DVBServiceLocator dvbserviceLocator = null;
	ServiceList serviceList = null;
	ServiceLocator serviceLocator = null;
	ServiceSelector serviceSelector = null;
	ServiceListFactory serviceListFactory = null;
	EPGServiceList epgServiceList = null;
	EPGServiceListFilter epgServiceListFilter = null;
	CompositeServiceFilter compositeServiceFilter = null;
	PersistentStoreManager persistentStoreManager = null;
	DVBService service = null;
	EPGServiceList epgServiceListAll = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune : init() start ");
		
		boolean removeAll = false;
		boolean isAdded = false;
		boolean retValue = true;
		tcp = param;
		serviceSelector = new ServiceSelector();
		
		//Getting blocked service list
		try {
			TestLog.info("Registering stream state listener");
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("Creating epgservicelistfilter");
			epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
			.getEPGServiceListFilter();

			TestLog.info("Setting networktype broadcaster network");
			epgServiceListFilter
			.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

			TestLog.info("Setting List type AUTO");
			epgServiceListFilter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			TestLog.info("Set block");
			epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);

			TestLog.info("Create composite filter");
			compositeServiceFilter = CompositeServiceFilter
			.getCompositeServiceFilter();

			TestLog.info("Add epgserviceservicefilter to composite filter");
			isAdded = compositeServiceFilter.add(epgServiceListFilter);

			if (!isAdded) {
				TestLog
				.info("epgserviceservicefilter not added to composite filter");
				return false;
			}

			TestLog.info("Create servicelistfactory");
			serviceListFactory = ServiceListFactory.getInstance();

			TestLog.info("Get epgservicelist");
			epgServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);

			persistentStoreManager = PersistentStoreManager.getInstance();

			removeAll = epgServiceList.removeAll();

			if (removeAll) {
				TestLog.info("Removed all blocked channel");

				TestLog.info("commit");
				persistentStoreManager
				.commit(EPGServiceList.LIST_CATEGORY_BLOCK);

			} else {
				TestLog.info("Couldnt remove all blocked channels / list is empty");
				return false;
			}

		} catch (InvalidParameterException e) {
			TestLog.info("Invalid parameter exception in init");
			retValue = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in init");
			retValue = false;
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException in init");
			retValue = false;
		}

		return retValue;

	}

	public void execute() {
		TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune : execute() start");
		boolean serviceAdded = false;
		CAStatusListener caListener = null;
		
		try {
			//get service list
			serviceList = serviceSelector.getServiceList();

			TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune : execute() size of serviceList = "
							+ serviceList.size());

			servIndx = serviceList.findService(ParameterExtractor.getIntParamValue(tcp, "SERVICE"));
			TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune : execute() servIndx "
							+ servIndx);

			// get ServiceLocator at given index
			TestLog.info("Service list size : " + serviceList.size());
			if (serviceList.size() > 0) {
				service = (DVBService) serviceList.elementAt(servIndx);
			}else {
				TestLog.info("Service lit is empty. Testcase failed");
				setResult(FAIL);
			}
			if (service != null) {
				TestLog.info("Service Locator: " +service.getServiceLocator());
				serviceAdded = epgServiceList.add(service);
			} else {
				TestLog.info("NULL service. Testcase failed");
				setResult(FAIL);
			}
			if (serviceAdded) {
				TestLog.info("Service added to blocked list");
				persistentStoreManager
						.commit(EPGServiceList.LIST_CATEGORY_BLOCK);

				// register for CAStatusListener
				VideoGuardManager.getInstance().registerCAStatusListener(this);
				VideoGuardManager.getInstance().registerCAStatusListener(
						caListener = new CAStatusBlockedListener());
				
				TestLog.info("tuneToChannel");
				serviceSelector
						.tuneToChannel(service.getServiceChannelNumber());

				TestLog.info("Current Channel number : "
						+ service.getServiceChannelNumber());

				TestLog.info("wait(30000)");
				stall(30000);

			} else {
				TestLog.info("Service not added to blocked list");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException");
			e.printStackTrace();
		} catch (IndexOutOfBoundsException e) {
			TestLog.info("FeatureNotSupportedException");
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException:" + e.getMessageId());
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException");
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException in execute");
			setResult(FAIL);
		} 

	}

	public class CAStatusBlockedListener implements CAStatusListener {

		public void CAStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog.info("Got CAStatusChange Callback" + notificationType);

			TestLog.info("Current Channel Number : "
					+ serviceSelector.getCurrentChannelNumber());

			CAMessage caMsg = caStatus.getCAMessage();

			TestLog.info("caMsg.getNumber()" + caMsg.getNumber());

			if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
				TestLog.logResult("Got CA Status as CHANNEL_BLOCKED");
				status = false;
			}

		}

	}
	// get notification for CAStatusListener
	public void CAStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {
		TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in CAStatusChange() "
						+ caStatus.getCAMessage().getNumber());

		int caMsgNo = -1;
		// get CA Message name
		caMsgNo = caStatus.getCAMessage().getNumber();

		TestLog.info
			("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in CAStatusChange() caMsg Number = " + caMsgNo);
		
		if (caMsgNo == CAMessage.SERVICE_BLACKED_OUT) {
			if (!gotCABlackOut) {
				TestLog.info
					("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in CAStatusChange() CAMessage as SERVICE_BLACKED_OUT");

				gotCABlackOut = true;
				stall(0);

			} else {
				TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in CAStatusChange() didn't get CAMessage as SERVICE_BLACKED_OUT");
			}
		}
	}

	// get notification for stream State Changed
	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in streamStateChanged() streaType - " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {
			streamStop = true;
			TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune in streamStateChanged() : Tuning to service is successful");
		}
	}

	public void unInit() {
		TestLog.info("CARegionBlackout_028_SetBlackoutServiceAsBlockedThenTune : unInit() start");
		
		if(streamStop) {
			/* Clean up */
			/* Stop the running stream*/
			try {
				StreamManager.getInstance().getStream().stop();
			} catch (StreamException e) {
				TestLog.info("StreamException:" + e.getMessageId());
				e.printStackTrace();
			}
			stall(10 * 1000);
		}
		try {
			// de-registered for stream state changed
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			// de-registered for CA Status Listener
			VideoGuardManager.getInstance().deRegisterCAStatusListener(this);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException-->" + e.getMessageId());
		}

		if (gotCABlackOut) {
			TestLog.info("Proper CA notification is received for blacked out service");
			setResult(PASS);
		} else {
			TestLog.info("Test case behavior is not as expected");
			setResult(FAIL);
		}

		//Remove added blocked service from the list as clean up activity
		if (epgServiceList.removeAll()) {
			TestLog.info("Removed all blocked channel");

			TestLog.info("commit");
			try {
				persistentStoreManager
				.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException:" );
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException:" + e.getMessageId());
				e.printStackTrace();
			}

		} else {
			TestLog.info("Couldnt remove all blocked channels / list is empty");
			setResult(FAIL);
		}
		
		serviceSelector = null;
		tcp = null;
		serviceList = null;
		dvbserviceLocator = null;
	}

}

