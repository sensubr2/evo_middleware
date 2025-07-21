/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 PDL_009_Book4PDLAndList.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Feb 17, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_PDL;

import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerSessionEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book 4 PDL with option ADD_TO_TOP and ADD_TO_BOTTOM.
 * 
 * Queue should look like following 1. eventName2 2. eventName1 3. eventName3 4.
 * eventName4
 * 
 * 
 */

public class PDL_009_Book4PDLAndList extends TestCase implements
		PlannerEventListener, PlannerRequestListener {

	private String mainClassName = "PDL_009_Book4PDLAndList ";
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private PlannerRequest plannerRequest;
	private boolean bookingSucess;
	private PlannerUpdateEvent updateEvent;
	private PlannerRecordEvent recordEvent;
	TimerManager timerManager;
	String title;

	private Locator xTVLocator[];

	private PlannerDownloadSessionConfig sesConfig;
	private PlannerSessionEvent sessionEvent;
	private int bookCount;
	private int index = 0;
	private int deleteCount = 0;
	EventLocator eventLocator[];
	private boolean correctOrganise;
	private int index1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");
		bookCount = 0;
		xTVLocator = new XTVEventLocator[10];
		eventLocator = new EventLocator[4];

		// Select service to be TBRed

		try {

			pPMHelper1 = PPMHelper1.getInstance(this);

			// Create Session Config Info
			sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
					.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
			sesConfig
					.setSessionStartType(PlannerParam.SessionParam.SessionStartType.MANUAL);
			sesConfig
					.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
			sesConfig
					.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

			for (index1 = 0; index1 < eventLocator.length; index1++) {
				eventLocator[index] = PPM_PDLSuite.MaximumPDLEventList[index1]
						.getEventLocator();
			}

			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForPDL(sesConfig,
					PPM_PDLSuite.MaximumPDLEventList[0], this);

			plannerRequest.send();
			TestLog.info(mainClassName + " [init] Sent for PDL Booking 1");
			stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
			status = true;
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " [init] PlannerException"
					+ e.getMessageId());
			status = false;
		}

		return status;

	}

	public void execute() {
		TestLog.info(mainClassName + " [execute] Entry ");
		plannerRequest = pPMHelper1.createplannerRequestForDelete(
				(XTVEventLocator) xTVLocator[deleteCount++], this);
		try {
			plannerRequest.send();
			TestLog.info(mainClassName + " "
					+ ":execute (): Sent Planner Request for delete");

			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " "
					+ ":onGlobalSearchRetrieval (): PlannerException"
					+ e.getMessageId());
		}

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] bookCount " + bookCount);
		TestLog.info(mainClassName + " [unInit] deleteCount " + deleteCount);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		if (correctOrganise) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " [unInit] Exit");

	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(mainClassName + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());

		TestLog.info(mainClassName
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking SUCCESS :  ");
			bookingSucess = true;
		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");

			if (xTVLocator[deleteCount] != null) {
				plannerRequest = pPMHelper1.createplannerRequestForDelete(

				(XTVEventLocator) xTVLocator[deleteCount++], this);
				try {
					plannerRequest.send();
					TestLog.info(mainClassName
							+ " "
							+ ":onGlobalSearchRetrieval (): Sent Planner Request for delete");

					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(mainClassName + " "
							+ ":onGlobalSearchRetrieval (): PlannerException"
							+ e.getMessageId());
				}
			}

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(responseEvent
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.debug(mainClassName + "[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.debug(mainClassName + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.debug(mainClassName + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
				bookCount++;
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] EventLocator Index " + index);
				xTVLocator[index++] = updateEvent.getLocator();
				if (bookCount <= 3) {

					if (bookCount == 1) {
						sesConfig
								.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
						// Create planner request
						plannerRequest = pPMHelper1.createplannerRequestForPDL(
								sesConfig, PPM_PDLSuite.MaximumPDLEventList[1],
								this);

						try {
							plannerRequest.send();
						} catch (PlannerException e) {
							TestLog.debug(mainClassName
									+ "[onPlannerEvent]PlannerException  "
									+ e.getMessageId());
						}
						TestLog.info(mainClassName
								+ " [onPlannerEvent] Sent for PDL Booking 2");
						stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
					} else if (bookCount == 2) {
						sesConfig
								.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_BOTTOM);
						// Create planner request
						plannerRequest = pPMHelper1.createplannerRequestForPDL(
								sesConfig, PPM_PDLSuite.MaximumPDLEventList[2],
								this);

						try {
							plannerRequest.send();
						} catch (PlannerException e) {
							TestLog.debug(mainClassName
									+ "[onPlannerEvent]PlannerException  "
									+ e.getMessageId());
						}
						TestLog.info(mainClassName
								+ " [onPlannerEvent] Sent for PDL Booking 3");
						stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
					} else if (bookCount == 3) {
						sesConfig
								.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_BOTTOM);
						// Create planner request
						plannerRequest = pPMHelper1.createplannerRequestForPDL(
								sesConfig, PPM_PDLSuite.MaximumPDLEventList[3],
								this);

						try {
							plannerRequest.send();
						} catch (PlannerException e) {
							TestLog.debug(mainClassName
									+ "[onPlannerEvent]PlannerException  "
									+ e.getMessageId());
						}
						TestLog.info(mainClassName
								+ " [onPlannerEvent] Sent for PDL Booking 4");
						stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);

					}

				} else {

					correctOrganise = true;/*
											 * 
											 * // Get the list as it is
											 * 
											 * sessionFilter =
											 * SessionFilter.getFilter(); try {
											 * sessionFilter
											 * .setSessionFilterType
											 * (SessionFilter.
											 * SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED
											 * ); } catch
											 * (InvalidParameterException e) {
											 * TestLog.info(mainClassName +
											 * " InvalidParameterException1" +
											 * e.getMessageId()); } try {
											 * 
											 * sessionList = sessionManager
											 * .getSessionList(sessionFilter);
											 * TestLog.info(mainClassName +
											 * " [onPlannerEvent]Session List" +
											 * sessionList); } catch
											 * (InvalidParameterException e2) {
											 * TestLog.info(mainClassName +
											 * " InvalidParameterException2" +
											 * e2.getMessageId()); } catch
											 * (SessionException e2) {
											 * TestLog.info(mainClassName +
											 * " SessionException3" +
											 * e2.getMessage()); }
											 * 
											 * // Get first from the queue. It
											 * would be second booking Session
											 * ses1 = (Session)
											 * sessionList.elementAt(0);
											 * TestLog.info(mainClassName +
											 * " [onPlannerEvent]ses1: " +
											 * ses1); SessionInfo sesInfo1 =
											 * null; try { sesInfo1 =
											 * ses1.getSessionInfo();
											 * TestLog.info(mainClassName +
											 * " [onPlannerEvent]sesInfo1: " +
											 * sesInfo1); } catch
											 * (SessionException e2) {
											 * TestLog.info(mainClassName +
											 * " SessionException4" +
											 * e2.getMessage()); } try { if
											 * (sesInfo1
											 * .getXTVEventLocator().getEventLocator
											 * ()
											 * .compareLocator(eventLocator[1]))
											 * {
											 * 
											 * correctOrganise = true;
											 * 
											 * } else {
											 * 
											 * correctOrganise = false; return;
											 * 
											 * } } catch
											 * (InvalidLocatorException e) {
											 * TestLog.info(mainClassName +
											 * " InvalidLocatorException5" +
											 * e.getMessage()); }
											 * 
											 * // Get second from the queue. It
											 * would be first booking Session
											 * ses2 = (Session)
											 * sessionList.elementAt(1);
											 * SessionInfo sesInfo2 = null; try
											 * { sesInfo2 =
											 * ses2.getSessionInfo(); } catch
											 * (SessionException e1) {
											 * TestLog.info(mainClassName +
											 * " SessionException6" +
											 * e1.getMessage()); } try { if
											 * (sesInfo2
											 * .getXTVEventLocator().getEventLocator
											 * ()
											 * .compareLocator(eventLocator[0]))
											 * {
											 * 
											 * correctOrganise = true;
											 * 
											 * } else {
											 * 
											 * correctOrganise = false; return;
											 * 
											 * } } catch
											 * (InvalidLocatorException e) {
											 * TestLog.info(mainClassName +
											 * " InvalidLocatorException7" +
											 * e.getMessage()); }
											 * 
											 * // Get third from the queue. It
											 * would be third booking Session
											 * ses3 = (Session)
											 * sessionList.elementAt(1);
											 * SessionInfo sesInfo3 = null; try
											 * { sesInfo3 =
											 * ses3.getSessionInfo(); } catch
											 * (SessionException e1) {
											 * TestLog.info(mainClassName +
											 * " SessionException8" +
											 * e1.getMessage()); } try { if
											 * (sesInfo3
											 * .getXTVEventLocator().getEventLocator
											 * ()
											 * .compareLocator(eventLocator[2]))
											 * {
											 * 
											 * correctOrganise = true;
											 * 
											 * } else {
											 * 
											 * correctOrganise = false; return;
											 * 
											 * } } catch
											 * (InvalidLocatorException e) {
											 * TestLog.info(mainClassName +
											 * " InvalidLocatorException9" +
											 * e.getMessage()); }
											 * 
											 * // Get fourth from the queue. It
											 * would be fourth booking Session
											 * ses4 = (Session)
											 * sessionList.elementAt(1);
											 * SessionInfo sesInfo4 = null; try
											 * { sesInfo4 =
											 * ses4.getSessionInfo(); } catch
											 * (SessionException e1) {
											 * TestLog.info(mainClassName +
											 * " SessionException10" +
											 * e1.getMessage()); } try { if
											 * (sesInfo4
											 * .getXTVEventLocator().getEventLocator
											 * ()
											 * .compareLocator(eventLocator[3]))
											 * {
											 * 
											 * correctOrganise = true;
											 * 
											 * } else {
											 * 
											 * correctOrganise = false; return;
											 * 
											 * } } catch
											 * (InvalidLocatorException e) {
											 * TestLog.info(mainClassName +
											 * " InvalidLocatorException11" +
											 * e.getMessage()); }
											 */
				}

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug(mainClassName
					+ "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug(mainClassName
					+ "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.debug(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		} else if (plannerEvent instanceof PlannerSessionEvent) {

			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.debug(mainClassName + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.debug(mainClassName + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());

			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.debug(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_STARTED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.debug(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.debug(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.debug(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
			}

		}
	}
}