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
 *  File Name           	:  CARegionBlackout_002_TuneToAlternateService.java
 *  Description				:  Tuning to the CA blacked out region, get BLACK_OUT
 *  						:  notification then tune to alternate service
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.si.SIManager;
import com.nds.epg.stream.StreamManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Tuning to the CA blacked out region once BLACK_OUT notification is received
 * tune to alternative service. Steps: 1. Register a listener for CA black out
 * notification. 2. Tune to the service (Which is configured as Black out
 * service in HE for Droid testing) 3. Once required notification is received
 * then get CA replacement service 4. then tune to alternate service.
 */
public class CARegionBlackout_002_TuneToAlternateService extends TestCase
		implements StreamStateListener, CAStatusListener {

	private int servIndx; 				// Index of the service which is blacked out
	private int linkageType = 0xEE; 	// CA replacement service
	private TestCaseParam tcp = null;
	boolean status = false;
	SIManager siManager = null;
	StreamManager streamManager = null;
	ServiceList serviceList = null;
	ServiceLocator serviceLocator = null;
	ServiceLocator serviceLocator1 = null;
	DVBServiceLocator dvbserviceLocator;
	private ServiceSelector serviceSelector = null;
	CAStatusListener caStatusListener = null;
	boolean gotCABlackOut = false;
	boolean tuneStatus = false;
	Integer linkageReqInfo1 = new Integer(01); 		// Network Id is 1 for ODM
	DVBServiceLocator linkageReqInfo;
	LinkageService linkageServices[] = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_002_TuneToAlternateService : init() start");
		
		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_002_TuneToAlternateService : execute() start");

		try {
			// get service list
			serviceList = serviceSelector.getServiceList();
			// get service index from list
			servIndx = serviceList.findService(ParameterExtractor
					.getIntParamValue(tcp, "SERVICE"));
			// get service locator of given index
			serviceLocator = (ServiceLocator) serviceList
					.getServiceLocatorAt(servIndx);

			dvbserviceLocator = (DVBServiceLocator) serviceList
					.getServiceLocatorAt(servIndx);

			TestLog.info("service1 triplets: service_id "
					+ dvbserviceLocator.getServiceId() + "nw_id "
					+ dvbserviceLocator.getOriginalNetworkId() + "ts_id "
					+ dvbserviceLocator.getTransportStreamId());

			streamManager = StreamManager.getInstance();
			// registered for stream state changed
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			// register for CAStatusListener
			VideoGuardManager.getInstance().registerCAStatusListener(this);
			// tune black out service using locator
			streamManager.tune(serviceLocator, true);
			stall(30000);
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
		}

	}

	// get notification for CAStatusListener
	public void CAStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {
		TestLog.info("CARegionBlackout_002_TuneToAlternateService : CAStatusChange() "
						+ caStatus.getCAMessage().getNumber());
		
		int caMsgNo = -1;
		caMsgNo = caStatus.getCAMessage().getNumber();

		TestLog.info("caMsg.getNumber()" + caMsgNo);

		if (caMsgNo == CAMessage.SERVICE_BLACKED_OUT) {
			if (!gotCABlackOut) {
				TestLog.info("CAMessage as SERVICE_BLACKED_OUT");
				linkageReqInfo = dvbserviceLocator;

				try {
					linkageServices = siManager.getLinkageServices(linkageReqInfo, 
											SITableIdentifiers.SDT_TABLE_ID, linkageType);
				} catch (IllegalArgumentException e1) {
					TestLog.info("IllegalArgumentException");
					e1.printStackTrace();
				} catch (ServiceNotFoundException e1) {
					TestLog.info("ServiceNotFoundException");
					e1.printStackTrace();
				}
				serviceLocator1 = (ServiceLocator) linkageServices[0].getLocator();
				dvbserviceLocator = (DVBServiceLocator) serviceLocator1;
				TestLog.info("linkageService: service_id "
						+ dvbserviceLocator.getServiceId() + "nw_id "
						+ dvbserviceLocator.getOriginalNetworkId() + "ts_id "
						+ dvbserviceLocator.getTransportStreamId());

				gotCABlackOut = true;
				tuneStatus = true;
				try {
					streamManager.tune(serviceLocator1, true);
					stall(30000);
				} catch (InvalidLocatorException e) {
					TestLog.info("InvalidLocatorException");
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("StreamException:" + e.getMessageId());
					e.printStackTrace();
				}

			} else {
				TestLog.info("Didn't get CAMessage as SERVICE_BLACKED_OUT");
			}
		}
	}

	// get notification for stream State Changed
	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("streamStateChanged streamType - " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE) && (tuneStatus)) {
			TestLog.info("Tuning to alternate service is successful");
			tuneStatus = false;
			stall(0);
		} else {
			TestLog.info("Tuning to alternate service ...");
		}
	}

	public void unInit() {

		TestLog.debug("CARegionBlackout_002_TuneToAlternateService : unInit() start");

		/* Clean up */
		/* Stop the running stream*/
		try {
			StreamManager.getInstance().getStream().stop();
		} catch (StreamException e) {
			TestLog.info("StreamException:" + e.getMessageId());
			e.printStackTrace();
		}
		stall(10 * 1000);
		
		try {
			// de-registered for stream state changed
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			// de-registered for CA Status Listener
			VideoGuardManager.getInstance().deRegisterCAStatusListener(this);

		} catch (Exception e) {
			TestLog.info("got General Exception:");
		}

		if (gotCABlackOut && (!tuneStatus)) {
			TestLog.info("Black out notification is received and tuning to alternate service is success");
			setResult(PASS);
		} else {
			TestLog.info("Test case behavior is not as expected");
			setResult(FAIL);
		}

		serviceSelector = null;
		tcp = null;
		streamManager = null;
		siManager = null;
		serviceList = null;
	}

}
