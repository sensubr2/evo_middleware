/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.streamState
 *  File Name               :   streamStateSuite.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.streamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;

import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.system.PVRException;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;
import com.nds.epg.droid.DroidConfig;
import java.io.IOException;



/**
 * </strong> <Strong><h1>Test Suite for Stream State to record 3 events</h1>
 * </Strong><br>
 * <strong>Steps:</strong><br>
 * <p>
 * <ol>
 * <li>create pvrControl instance and setRecordGuardTime</li>
 * <li>Register TimerListener and RecordListener</li>
 * <li>Record 3 events catch the notification in RecordListner Call back</li>
 * </ol>
 * </p>
 */
public class streamStateSuite extends Suite implements TimerListener,
		RecordListener {

	TimerManager timerManager = TimerManager.getInstace();
	private RecordHelper firstRecordHelper;
	private RecordHelper secondRecordHelper;
	private RecordHelper thirdRecordHelper;
	private ServiceSelector serviceSelector;
	private ServiceList serviceList;
	private DVBService firstService;
	private DVBEventFilter eventFilter;
	private DVBEventList firstEventList;
	private DVBEvent firstServiceEvent;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent xtvEvent;
	private PVRControl pvrControl;
	private int checkCondition = 0;
	private boolean serviceListStatus;
	public static final int FORWARD = 2000;
	public static final int REVERSE = -2000;
	public static final int FASTFORWARD = 4000;
	public static final int PLAY = 1000;
	public static final int STALL_6_MIN = 6 * 60 * 1000;
	public static final int STALL_2_MIN = 2 * 60 * 1000;
	public static final int STALL_30_SEC = 30 * 1000;
	public static final int STALL_ZERO = 0;
	public static final int STALL_1_MIN = 60 * 1000;
	public static final int STALL_30_MIN = 30 * 60 * 1000;
	public static final int STALL_20_MIN = 20 * 60 * 1000;
	public static final int FILTER_DURATION = 6 * 60 * 60;
	ServiceList servList = null;
	private Service service = null;
	public static int indexOfRec1Service = 0;
	public static int indexOfRec2Service = 0;
	public static int indexOfRec3Service = 0;

	public static int streamStateService_SI = 0;
	public static int streamStateService_Rec1 = 0;
	public static int streamStateService_Rec2 = 0;
	public static int streamStateService_Rec3 = 0;
	public static int serviceFilterMask = 0;

	int indexOfService = 0;

	private SystemManager systemManager = null;
	private static final String TEST_NAME = "streamStateSuite";

	// Original values to restore at cleanup
	private int originalStartGuardTime = 0;
	private int originalEndGuardTime = 0;
	private int originalRBDuration = 0;
	private boolean originalValuesCaptured = false;
	private boolean restoreOriginalValuesSuccess = false;

	// Guard time types
	private static final int GUARD_TIME_TYPE_START = 0;
	private static final int GUARD_TIME_TYPE_END = 1;

	public void init(TestCaseParam param) {

		TestLog.info("SUITE->Inside init");
	
		// Get SystemManager instance
		systemManager = SystemManager.getInstance();
		if (systemManager == null) {
			TestLog.debug(TEST_NAME + " CRITICAL: SystemManager is null");
			setResult(FAIL);
			return;
		}
		else
		{
			TestLog.debug(TEST_NAME + " SystemManager retrieved successfully");
		}

		/* read streamState specific cfg params from droid.cfg file */
		readDroidCfgParam();

//[FEATURE_XTV_TWO_STEP_INIT_START]//
		try {
			int systemState = systemManager.getSystemState();
			TestLog.debug("[streamStateSuite][init()] systemState = "
							+systemState);
			if (systemState != SystemState.PVR_MODE)
			{
				TestLog.debug("[streamStateSuite][init()] Calling enableTwoStepPVRInit()");
				TwoStepPVRInitHelper.enableTwoStepPVRInit();
			}
		} catch (PVRException e) {
			TestLog.debug("[streamStateSuite][init()] PVRException ::" + e.getExceptionID());
		}
//[FEATURE_XTV_TWO_STEP_INIT_END]//
		try {
			pvrControl = systemManager.getXTVControl();
			originalStartGuardTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_START);
			originalEndGuardTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_END);
			originalRBDuration = pvrControl.getRBDuration();

			if ((originalStartGuardTime >= 0)
					&& (originalEndGuardTime >= 0)
					&& (originalRBDuration >= 0))
			{
				originalValuesCaptured = true;
				TestLog.info("SUITE-> Setting originalValuesCaptured = true !!!!");
			}
			else
			{
				TestLog.info("SUITE-> Invalid values for originalStartGuardTime, originalEndGuardTime or originalRBDuration !!!!");
			}
			
			TestLog.debug(TEST_NAME + " Current PVR values:");
			TestLog.debug(TEST_NAME + "   Start Guard Time: " + originalStartGuardTime + " ms (" + (originalStartGuardTime / 60000) + " min)");
			TestLog.debug(TEST_NAME + "   End Guard Time: " + originalEndGuardTime + " ms (" + (originalEndGuardTime / 60000) + " min)");
			TestLog.debug(TEST_NAME + "   RB Duration: " + originalRBDuration + " ms (" + (originalRBDuration / 60000) + " min)");
			pvrControl.setRecordGuardTime(300 * 1000, GUARD_TIME_TYPE_END);
			systemManager.setXTVControl(pvrControl);
		} catch (PersistentStoreException e1) {
			TestLog.info("SUITE->PersistentStoreException "
					+ e1.getExceptionID());

		} catch (InvalidParameterException e) {
			TestLog.info("SUITE-> InvalidParameterException "
					+ e.getMessageId());
		}

		/* tune to a service to ensure EIT is acquired */
		ServiceSelector serviceSelector = new ServiceSelector();
		servList = serviceSelector.getServiceList();
		try {
			serviceSelector.tuneToChannel(streamStateService_SI);
		} catch (IllegalArgumentException e) {
			 TestLog.debug(" [streamStateSuite][init()] Exception Caught:IllegalArgumentException"
			    		+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			 TestLog.debug(" [streamStateSuite][init()] Exception Caught:ServiceNotFoundException"
			    		+ e.getMessage());
		} catch (InvalidLocatorException e) {
			 TestLog.debug(" [streamStateSuite][init()] Exception Caught:InvalidLocatorException"
			    		+ e.getMessage());
		} catch (StreamException e) {
			 TestLog.debug(" [streamStateSuite][init()] Exception Caught:StreamException"
			    		+ e.getMessage());
		}
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException");
		}

		TestLog.info("SUITE->TimerManager : Wait for 2 mins");
		// Wait for to get waitTimeComplete call back
		timerManager.setWaitTime(STALL_2_MIN);
		// Suite will wait for 6min Default
		stall(STALL_6_MIN);
	}

	public void waitTimeComplete() {

		TestLog.info("SUITE->Inside waitComplete()");
		cancelRecording();
		TestLog.info("streamStateSuite.waitTimeComplete()");
		if (!serviceListStatus) {
			serviceSelector = new ServiceSelector();

			try {
				serviceList = serviceSelector
						.createServiceList(serviceFilterMask);
			} catch (FeatureNotSupportedException e) {
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				e.printStackTrace();
			} catch (InvalidServiceFilterException e) {
				e.printStackTrace();
			}

			TestLog.info("SUITE->serviceList size is : " + serviceList.size());

		}
		if (serviceList.size() > 0) {
			serviceListStatus = true;
		}
		TestLog.info("SUITE OUTSIDE ->serviceList size is : "
				+ serviceList.size());
	try {

		indexOfRec1Service = serviceList.findService(streamStateService_Rec1);
		indexOfRec2Service = serviceList.findService(streamStateService_Rec2);
		indexOfRec3Service = serviceList.findService(streamStateService_Rec3);
		TestLog.debug("[streamStateSuite][init()] indexOfRec1Service = " + indexOfRec1Service);
		TestLog.debug("[streamStateSuite][init()] indexOfRec2Service = " + indexOfRec2Service);
		TestLog.debug("[streamStateSuite][init()] indexOfRec3Service = " + indexOfRec3Service);
		indexOfService = serviceList.findService(streamStateService_SI);
		service = (Service) serviceList.elementAt(indexOfService);
		
		TestLog.debug("[streamStateSuite][init()] indexOfService for SI= " + indexOfService);
		TestLog.debug(" [streamStateSuite][init()] Service name = " + service.getServiceName());
	} catch (IllegalArgumentException e) {
		 TestLog.debug(" [streamStateSuite][init()] Exception Caught:IllegalArgumentException" + e.getMessage());
	} catch (ServiceNotFoundException e) {
		 TestLog.debug(" [streamStateSuite][init()] Exception Caught:ServiceNotFoundException" + e.getMessage());
    }
	  catch (InvalidServiceException e) {
		 TestLog.debug(" [streamStateSuite][init()] Exception Caught:InvalidServiceException" + e.getMessage());
	}
		firstRecordHelper = new RecordHelper();
		try {
			firstRecordHelper.registerRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog
					.info("SUITE->InvalidParameterException : "
							+ e.getMessage());
		}

		switch (checkCondition) {
		case 0:
			TestLog.info("SUITE-> 1st recordings");
			doRecording(indexOfRec1Service);
			break;
		case 1:
			TestLog.info("SUITE-> 2nd recordings");
			doRecording(indexOfRec2Service);
			break;
		case 2:
			TestLog.info("SUITE-> 3rd recordings");
			doRecording(indexOfRec3Service);
			break;

		case 3:
			TestLog
					.info("SUITE-> streamStateSuite.waitTimeComplete() inside all true");
			try {
				firstRecordHelper.deRegisterRecordListener(this, null);
			} catch (InvalidParameterException e) {
				TestLog
						.info("SUITE-> streamStateSuite.waitTimeComplete() deregistering");
				e.getMessageId();
			}
			timerManager.deRegisterTimerListener(this);
			stall(STALL_ZERO);
			break;
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("SUITE->Got recordNotification  : ");

		TestLog.info("SUITE->Got recordNotification  : Event ID : "
				+ ((XTVEventLocator) eventLocator).getXTVEventId()
				+ ": type : " + type + "reason : " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("SUITE-> streamStateSuite.recordNotification()");
			TestLog.info("SUITE-> TimerManager : Wait for 1 min");
			TestLog
					.info("SUITE-> streamStateSuite.recordNotification()-->Record started in record notification call back");

			timerManager.setWaitTime(STALL_1_MIN);
		}
		if (type == RecordNotificationType.RECORD_STOPED) {
			TestLog
					.info("SUITE-> streamStateSuite.recordNotification() stopped");

		}

	}

	public void doRecording(int index) {

		TestLog.info("SUITE->Initialise recording");

		try {

			TestLog
					.info("SUITE->registerRecordListener for first record event");

			if (serviceList.size() > 0) {

				firstService = (DVBService) serviceList.elementAt(index);

				eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventFilter.setEventFilterDuration(FILTER_DURATION);

				firstEventList = (DVBEventList) firstService
						.getServiceEventList(eventFilter);

				TestLog.info("SUITE->firstEventList size is : "
						+ firstEventList.size());

				if (firstEventList.size() > 0) {
					firstServiceEvent = (DVBEvent) firstEventList.elementAt(0);

					firstRecordHelper.addXTVBooking(firstServiceEvent,
							BookingType.SCHEDULER_RECORD);
					this.checkCondition++;

				}
			}

		} catch (InvalidParameterException e) {
			TestLog
					.info("SUITE->InvalidParameterException : "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessage());
		} catch (FeatureNotSupportedException e) {
			TestLog.info("SUITE->FeatureNotSupportedException : "
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.info("SUITE->InvalidServiceException : " + e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.info("SUITE->InvalidEventFilterException : "
					+ e.getMessage());
		} catch (ConflictException e) {
			TestLog.info("SUITE->ConflictException : " + e.getMessage());
		}

	}

	public void cancelRecording() {

		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

		try {
			xtvEventList = (XTVEventList) XTVManager
					.getInstance()
					.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : "+ e.getMessage());
			e.printStackTrace();
			xtvEventList = null;
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessage());
			e.printStackTrace();
			xtvEventList = null;
		}

		if (xtvEventList == null) {
			TestLog.info("SUITE->xtvEventList is null - no events to cancel");
			return;
		}

		TestLog.info("SUITE->xtvEventList size : " + xtvEventList.size());

		if (xtvEventList.size() == 0) {
			TestLog.info("SUITE->No XTV events to cancel");
			return;
		}

		for (int i = 0; i < xtvEventList.size(); i++) {
			xtvEvent = (XTVEvent) xtvEventList.elementAt(i);

			if (xtvEvent == null) {
				TestLog.info("SUITE->xtvEvent at index " + i + " is null, skipping");
				continue;
			}

			try {
				XTVManager.getInstance().cancelXTVEvent(
						xtvEvent.getEventLocator(),
						CancelOption.USER_RECORD_SUSPEND);

				TestLog.info("SUITE->Cancelled event: " + xtvEvent.getEventLocator());
				TestLog.info("SUITE-> CANCELLED SUCCESSFULLY ");
			} catch (InvalidParameterException e) {
				TestLog.info("SUITE->InvalidParameterException : "
						+ e.getMessage());
			} catch (BookingException e) {
				TestLog.info("SUITE->BookingException : " + e.getMessage());
			}

		}

		TestLog.info("SUITE-> streamStateSuite.cancelRecording() DONE");

	}


	/***  Restore original values */
	
	private boolean restoreOriginalValues() {
		TestLog.debug(TEST_NAME + " restoreOriginalValues: Restoring original PVR values");

		if (systemManager == null || pvrControl == null) {
			TestLog.debug(TEST_NAME + "   ERROR: systemManager or pvrControl is null !!!!");
			return false;
		}
		
		try {
			// Restore start guard time
			pvrControl.setRecordGuardTime(originalStartGuardTime, GUARD_TIME_TYPE_START);
			TestLog.debug(TEST_NAME + "   Restored Start Guard Time to: " + originalStartGuardTime + " ms");
			
			// Restore end guard time
			pvrControl.setRecordGuardTime(originalEndGuardTime, GUARD_TIME_TYPE_END);
			TestLog.debug(TEST_NAME + "   Restored End Guard Time to: " + originalEndGuardTime + " ms");
			
			// Restore RB duration (if it was modified)
			// Note: Current test doesn't modify RB duration, but included for completeness
			pvrControl.setRBDuration(originalRBDuration, true);
			TestLog.debug(TEST_NAME + "   Restored RB Duration to: " + originalRBDuration + " ms");
			
			// Commit the changes
			systemManager.setXTVControl(pvrControl);
			TestLog.debug(TEST_NAME + "   Original values committed to persistent store");
			
			// Verify restoration
			pvrControl = systemManager.getXTVControl();
			if (pvrControl == null) {
				TestLog.debug(TEST_NAME + "   ERROR: PVRControl is null after restoration");
				return false;
			}
			
			int verifyStart = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_START);
			int verifyEnd = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_END);
			int verifyRB = pvrControl.getRBDuration();
			
			if (verifyStart != originalStartGuardTime || verifyEnd != originalEndGuardTime || verifyRB != originalRBDuration) {
				TestLog.debug(TEST_NAME + "   WARNING: Verification mismatch after restoration");
				TestLog.debug(TEST_NAME + "     Start: Expected=" + originalStartGuardTime + ", Got=" + verifyStart);
				TestLog.debug(TEST_NAME + "     End: Expected=" + originalEndGuardTime + ", Got=" + verifyEnd);
				TestLog.debug(TEST_NAME + "     RB: Expected=" + originalRBDuration + ", Got=" + verifyRB);
				return false;
			}
			
			TestLog.debug(TEST_NAME + " Step 4 completed successfully - Original values restored");
			return true;
			
		} catch (PersistentStoreException e) {
			TestLog.debug(TEST_NAME + " PersistentStoreException restoring values: " + e.getMessage());
			e.printStackTrace();
			return false;
		} catch (InvalidParameterException e) {
			TestLog.debug(TEST_NAME + " InvalidParameterException restoring values: " + e.getMessage());
			e.printStackTrace();
			return false;
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " Exception restoring values: " + e.getMessage());
			e.printStackTrace();
			return false;
		}
	}


	public void unInit() {
		TestLog.info("SUITE->Inside uninit");

		try {

			TestLog.info("SUITE-> Restoring original values ");

			if(originalValuesCaptured)
			{
				restoreOriginalValuesSuccess = restoreOriginalValues();

				if(!restoreOriginalValuesSuccess)
				{
					TestLog.info("SUITE-> Restoring of original values FAILED !!!!");
					setResult(FAIL);
				}
				else
				{
					TestLog.info("SUITE-> Restoring of original values SUCCESS ");
				}
			}
			else
			{
				TestLog.info("SUITE-> restoreOriginalValues() not called as originalValuesCaptured is false !!!!");
			}
			TestLog.info("SUITE->deleting records ");

			if (firstRecordHelper != null) {
				firstRecordHelper.deleteAllRecords();
			}
			if (secondRecordHelper != null) {
				secondRecordHelper.deleteAllRecords();
			}
			if (thirdRecordHelper != null) {
				thirdRecordHelper.deleteAllRecords();
			}

		} catch (InvalidParameterException e) {
			TestLog.info("SUITE->InvalidParameterException : "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("SUITE->BookingException : " + e.getMessageId());
		}

		timerManager = null;
		firstRecordHelper = null;
		secondRecordHelper = null;
		thirdRecordHelper = null;
		serviceSelector = null;
		serviceList = null;
		firstService = null;
		eventFilter = null;
		firstEventList = null;
		firstServiceEvent = null;
		xEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
		pvrControl = null;

	}


	private void readDroidCfgParam() {
		int status = 0;
		DroidConfig droidCfg = new DroidConfig();
	
			TestLog.debug(" [streamStateSuite][readDroidCfgParam()] start");
			try {
				status = droidCfg.openDroidCfgFile();
				TestLog.debug("[streamStateSuite][readDroidCfgParam()] status while file opening is = " + status);
	
				/* Get the streamState test values from droid.cfg */
				try {
					streamStateService_SI = droidCfg.getInteger("STREAMSTATE", "STREAMSTATE_SERVICE_SI");
					streamStateService_Rec1 = droidCfg.getInteger("STREAMSTATE", "STREAMSTATE_SERVICE_REC1");
					streamStateService_Rec2 = droidCfg.getInteger("STREAMSTATE", "STREAMSTATE_SERVICE_REC2");
					streamStateService_Rec3 = droidCfg.getInteger("STREAMSTATE", "STREAMSTATE_SERVICE_REC3");
					serviceFilterMask = droidCfg.getInteger("STREAMSTATE", "STREAMSTATE_TEST_SERV_FILTER_MASK");

	
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] streamStateService_SI = "
							 +streamStateService_SI);
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] streamStateService_Rec1 = "
							 +streamStateService_Rec1);
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] streamStateService_Rec2 = "
							 +streamStateService_Rec2);
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] streamStateService_Rec3 = "
							 +streamStateService_Rec3);
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] serviceFilterMask = "
							 +serviceFilterMask);
				} catch (IllegalArgumentException e) {
					TestLog.debug("[streamStateSuite][readDroidCfgParam()] IllegalArgumentException while reading STREAMSTATE: "
									+ e.getMessage());
					e.printStackTrace();
				}
	
				status = droidCfg.closeFile();
				TestLog.debug("[streamStateSuite][readDroidCfgParam()] status while file closing is = " + status);
			} catch (IOException e) {
				TestLog.debug("[streamStateSuite][readDroidCfgParam()] IOException while openDroidCfgFile or closeFile call "
								+ e.getMessage());
				e.printStackTrace();
			} catch (InvalidParameterException e1) {
				TestLog.debug("[streamStateSuite][readDroidCfgParam()] InvalidParameterException while openDroidCfgFile or closeFile call "
								+ e1.getMessage());
				e1.printStackTrace();
			}
			TestLog.debug(" [streamStateSuite][readDroidCfgParam()] end");
		}


}
