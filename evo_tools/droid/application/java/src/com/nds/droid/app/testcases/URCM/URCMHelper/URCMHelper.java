package com.nds.droid.app.testcases.URCM.URCMHelper;

import java.util.Hashtable;

import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingRecurrence;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.rcm.ResourceConflictManager;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.rcm.ConflictType;

/**
 * Helper methods added which is used across URCM test cases
 * 
 * */
public class URCMHelper {

	private static URCMHelper instance;
	public static ResourceConflictManager conflictManager = null;

	private static String curentClassName = "URCMHelper";

	static {
		conflictManager = ResourceConflictManager.getInstance();
	}

	/**
	 * while creating instance register required listener
	 * */
	public URCMHelper(ConflictListener conflictListener) {
		TestLog.info(curentClassName + " Constuctor");
		TestLog.info(" Registering for ConflictListener");

		if (conflictManager != null) {

			if (conflictListener != null) {
				conflictManager.addConflictListener(ConflictType.DISK_IMMEDIATE
						| ConflictType.DISK_PREDICTED
						| ConflictType.TUNER_IMMEDIATE
						| ConflictType.TUNER_PREDICTED
						| ConflictType.TUNER_PREDICTED_STARTTIME_REMINDERS
						| ConflictType.DISK_SAVE, conflictListener);
				TestLog.info(" Registering for PlannerEventListener");
			} else {
				TestLog.info(" Not Registering plannerEventListener");
			}
		} else {

			TestLog.info(" plannerManager is NULL");
		}

		TestLog.info(curentClassName + " Constuctor end");
	}

	public static URCMHelper getInstance(ConflictListener conflictListener) {
		TestLog.info("instance" + instance);
		if (instance == null) {
			instance = new URCMHelper(conflictListener);
		}
		return instance;
	}

	public boolean destroyInstances(ConflictListener conflictListener) {
		boolean status = false;
		TestLog.info(curentClassName + " destroyInstances  start");
		if (conflictManager != null) {

			if (conflictListener != null)
				conflictManager
						.removeConflictListener(
								ConflictType.DISK_IMMEDIATE
										| ConflictType.DISK_PREDICTED
										| ConflictType.TUNER_IMMEDIATE
										| ConflictType.TUNER_PREDICTED
										| ConflictType.TUNER_PREDICTED_STARTTIME_REMINDERS
										| ConflictType.DISK_SAVE,
								conflictListener);

			status = true;

		}

		if (instance != null) {
			instance = null;
			status = true;
		}
		TestLog.info(curentClassName + " destroyInstances  end " + status);
		return status;

	}

	public PlannerRequest[] createBookingConflictRequest(Event event1,
			Event event2, Event event3, PPMHelper1 ppmHelper1,
			PlannerRequestListener planReqListener) {
		PlannerRequest plannerRequest[] = null;
		Hashtable reqTable[] = null;
		if (event3 != null) {
			plannerRequest = new PlannerRequest[3];
			reqTable = new Hashtable[3];
		} else {
			plannerRequest = new PlannerRequest[2];
			reqTable = new Hashtable[2];
		}

		EventLocator eventLocator1 = null;
		EventLocator eventLocator2 = null;
		EventLocator eventLocator3 = null;
		PlannerRequestInfo plannerRequestInfo = null;

		eventLocator1 = event1.getEventLocator();
		eventLocator2 = event2.getEventLocator();
		if (event3 != null)
			eventLocator3 = event3.getEventLocator();

		// Event one Request
		reqTable[0] = new Hashtable();
		reqTable[0].clear();
		reqTable[0].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator1);
		reqTable[0].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[0].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		if (event3 != null) {
			reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
		} else {
			reqTable[0].put(new Integer(
					PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
					false));
			reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.REMIND));

		}
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[0]);
		plannerRequest[0] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event two Request
		reqTable[1] = new Hashtable();
		reqTable[1].clear();
		reqTable[1].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator2);
		reqTable[1].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[1].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		if (event3 != null) {
			reqTable[1].put(new Integer(
					PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
					false));
			reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
		} else {
			reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.REMIND));
		}
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[1]);
		plannerRequest[1] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);
		
		// Event three Request
		if (event3 != null) {
			reqTable[2] = new Hashtable();
			reqTable[2].clear();
			reqTable[2].put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator3);
			reqTable[2].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable[2].put(new Integer(
					PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
					BookingStrategy.SCHEDULE));
			reqTable[2].put(new Integer(
					PlannerRequestParamType.BOOKING_RECURRENCE), new Integer(
					BookingRecurrence.SINGLE));
			reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable[2]);
			plannerRequest[2] = ppmHelper1.getPlannerRequestInstance(
					planReqListener, plannerRequestInfo);
		}
		return plannerRequest;
	}

	public PlannerRequest[] createBookingConflictRequestIgnoreConflict(
			Event event1, Event event2, Event event3, PPMHelper1 ppmHelper1,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest[] = new PlannerRequest[3];
		Hashtable reqTable[] = new Hashtable[3];
		EventLocator eventLocator1 = null;
		EventLocator eventLocator2 = null;
		EventLocator eventLocator3 = null;
		PlannerRequestInfo plannerRequestInfo = null;

		if (event1 != null || event2 != null && event3 != null) {

			eventLocator1 = event1.getEventLocator();
			eventLocator2 = event2.getEventLocator();
			eventLocator3 = event3.getEventLocator();

		}

		// Event one Request
		reqTable[0] = new Hashtable();
		reqTable[0].clear();
		reqTable[0].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator1);
		reqTable[0].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		reqTable[0].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[0].put(new Integer(PlannerRequestParamType.IGNORE_CONFLICT),
				new Boolean(true));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[0]);
		plannerRequest[0] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event two Request
		reqTable[1] = new Hashtable();
		reqTable[1].clear();
		reqTable[1].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator2);
		reqTable[1].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[1].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		reqTable[1].put(new Integer(PlannerRequestParamType.IGNORE_CONFLICT),
				new Boolean(true));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[1]);
		plannerRequest[1] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event three Request
		reqTable[2] = new Hashtable();
		reqTable[2].clear();
		reqTable[2].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator3);
		reqTable[2].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[2].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		reqTable[2].put(new Integer(PlannerRequestParamType.IGNORE_CONFLICT),
				new Boolean(true));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[2]);
		plannerRequest[2] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);
		return plannerRequest;
	}

	public PlannerRequest[] createLongIntitiatorBookingConflictRequest(
			Event event1, Event event2, Event event3, Event event4,
			Event eventLongInitiator, PPMHelper1 ppmHelper1,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest[] = new PlannerRequest[5];
		Hashtable reqTable[] = new Hashtable[5];
		EventLocator eventLocator1 = null;
		EventLocator eventLocator2 = null;
		EventLocator eventLocator3 = null;
		EventLocator eventLocator4 = null;
		EventLocator eventLocator5 = null;
		PlannerRequestInfo plannerRequestInfo = null;

		if (event1 != null && event2 != null && event3 != null
				&& event4 != null && eventLongInitiator != null) {

			eventLocator1 = event1.getEventLocator();
			eventLocator2 = event2.getEventLocator();
			eventLocator3 = event3.getEventLocator();
			eventLocator4 = event4.getEventLocator();
			eventLocator5 = eventLongInitiator.getEventLocator();

		} else
			return null;

		// Event one Request
		reqTable[0] = new Hashtable();
		reqTable[0].clear();
		reqTable[0].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator1);
		reqTable[0].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[0].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[0]);
		plannerRequest[0] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event two Request
		reqTable[1] = new Hashtable();
		reqTable[1].clear();
		reqTable[1].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator2);
		reqTable[1].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[1].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[1]);
		plannerRequest[1] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event three Request
		reqTable[2] = new Hashtable();
		reqTable[2].clear();
		reqTable[2].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator3);
		reqTable[2].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[2].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[2]);
		plannerRequest[2] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event four Request
		reqTable[3] = new Hashtable();
		reqTable[3].clear();
		reqTable[3].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator4);
		reqTable[3].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[3].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[3].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[3].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[3]);
		plannerRequest[3] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event five Request
		reqTable[4] = new Hashtable();
		reqTable[4].clear();
		reqTable[4].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator5);
		reqTable[4].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[4].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[4].put(
				new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.SINGLE));
		reqTable[4].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[4]);
		plannerRequest[4] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);
		return plannerRequest;
	}

	public PlannerRequest[] createBookingConflictRequestReminderLongInitiator(
			Event event1, Event event2, Event event3, PPMHelper1 ppmHelper1,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest[] = new PlannerRequest[3];
		Hashtable reqTable[] = new Hashtable[3];
		EventLocator eventLocator1 = null;
		EventLocator eventLocator2 = null;
		EventLocator eventLocator3 = null;
		PlannerRequestInfo plannerRequestInfo = null;

		eventLocator1 = event1.getEventLocator();
		eventLocator2 = event2.getEventLocator();
		eventLocator3 = event3.getEventLocator();

		// Event one Request
		reqTable[0] = new Hashtable();
		reqTable[0].clear();
		reqTable[0].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator1);
		reqTable[0].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[0].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.REMIND));
		reqTable[0].put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[0]);
		plannerRequest[0] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event two Request
		reqTable[1] = new Hashtable();
		reqTable[1].clear();
		reqTable[1].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator2);
		reqTable[1].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[1].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.REMIND));
		reqTable[1].put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[1]);
		plannerRequest[1] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);

		// Event three Request
		reqTable[2] = new Hashtable();
		reqTable[2].clear();
		reqTable[2].put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator3);
		reqTable[2].put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable[2].put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.REMIND));
		reqTable[2].put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));
		plannerRequestInfo = ppmHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable[2]);
		plannerRequest[2] = ppmHelper1.getPlannerRequestInstance(
				planReqListener, plannerRequestInfo);
		return plannerRequest;
	}
}
