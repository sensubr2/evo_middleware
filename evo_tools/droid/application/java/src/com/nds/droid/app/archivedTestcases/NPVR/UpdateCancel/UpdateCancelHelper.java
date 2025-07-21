/*********************************************************************************************
 *  Copyright (c) 2013  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO Video Technologies Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *********************************************************************************************
 *
 * 	 Project Name   	:	 Engine Droid         
 * 	 Task/Module Name 	:	 NPVR ITR-5
 * 	 File Name			:	 UpdateCancelHelper.java            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 November 8, 2013    
 *********************************************************************************************/

package com.nds.droid.app.testcases.NPVR.UpdateCancel;

import java.util.Hashtable;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;

public class UpdateCancelHelper {
	private static String curentClassName = "UpdateCancelHelper";
	private static UpdateCancelHelper instance = null;
	public static PlannerManager plannerManager = null;
	
	static {
		plannerManager = PlannerManager.getInstance();
		TestLog.info("plannerManager object got created");
	}
	
	public static UpdateCancelHelper getInstance() {
		if(instance == null) {
			instance = new UpdateCancelHelper();
		}
		return instance;
	}
	
	/**
	 * @param dvbService
	 * @return {@link DVBEventList} for the specified {@link DVBService}
	 * @throws InvalidParameterException
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 */
	public DVBEventList getEventList(DVBService dvbService)
			throws InvalidParameterException, InvalidEventFilterException,
			InvalidServiceException {
		TestLog.info("inside of getEventList");
		DVBEventFilter dvbEventFilter = null;
		DVBEventList dvbEventList = null;
		if (dvbService != null) {
			dvbEventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			dvbEventFilter
					.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
			dvbEventList = (DVBEventList) dvbService
					.getServiceEventList(dvbEventFilter);
		} else {
			throw new NullPointerException("dvbService is null");
		}
		return dvbEventList;
	}
	
	/**
	 * get the {@link PlannerRequestInfo} for creating {@link PlannerRequest} object
	 * 
	 * @param plannerRequestType
	 * @param reqTable
	 * @return {@link PlannerRequestInfo} to create the {@link PlannerRequest} object
	 */
	public PlannerRequestInfo getPlannerRequestInfo(int plannerRequestType, Hashtable reqTable) {
		TestLog.info(curentClassName + " getPlannerRequestInfo  start ");
		PlannerRequestInfo plannerRequestInfo = null;
		if (plannerRequestType != UpdateCancelContentFields.INVALID) {
			plannerRequestInfo = plannerManager
					.createPlannerRequestInfo(plannerRequestType);
			TestLog.info(curentClassName + "  created PlannerRequestInfo");
		}
		
		if (plannerRequestInfo != null) {
			plannerRequestInfo
				.setRequestParams(reqTable);
			TestLog.info("reqTable is set with plannerRequestInfo");
		}
		TestLog.info(curentClassName
				+ " getPlannerRequestInfo  end  plannerRequestInfo ?? "
				+ plannerRequestInfo);
		return plannerRequestInfo;

	}
	
	/**
	 * getting the {@link PlannerRequest} object through which starting the request 
	 * 
	 * @param plannerRequestInfo
	 * @param plannerRequestListener
	 * @return {@link PlannerRequest} through which sending the request to server
	 * @throws PlannerException
	 */
	public PlannerRequest getPlannerRequestInstance(PlannerRequestInfo plannerRequestInfo, 
			PlannerRequestListener plannerRequestListener) throws PlannerException {
		TestLog.info(curentClassName + " getPlannerRequestInstance  start ");
		PlannerRequest plannerRequest = null;
			if (plannerRequestInfo != null 
					&& plannerManager != null) {
	
				plannerRequest = plannerManager
						.createPlannerRequest(plannerRequestInfo);
		
				plannerRequest
						.registerPlannerRequestListener(plannerRequestListener);
				TestLog.info("PlannerRequestListener is being registered");
			} else {
				TestLog.info("plannerRequestInfo or plannerManager is null");
			}
		return plannerRequest;

	}
	
	/**
	 * Method to destroy planner request.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <i><b>mandatory</b></i> call to be made
	 * by application when <code>PlannerRequest</code> object is no longer in
	 * use. This call will ensure that the resources allocated for this object
	 * are flushed completely. <br>
	 * Once destroyed, application will not get any response, if it is in queue.
	 * <br>
	 * @throws PlannerException
	 *             If any error occurred while destroying the request like
	 *             Unrecognized request object or request is already destroyed
	 *             etc.
	 */
	public boolean destroyPlannerRequest(PlannerRequest plannerRequest) 
		throws PlannerException {
		boolean isDestroyed = false;
		if(plannerRequest != null) {
			plannerRequest.destroy();
			isDestroyed = true;
		}
		return isDestroyed;
	}
	
	/**
	 * destroying the instance of this class
	 */
	public void destroyInstance() {
		if(instance != null) {
			instance =null;
		}
	}
	
	/**
	 * listener to be registered for receiving PlannerEvent Notifications
	 * 
	 * @param plannerNotificationMask
	 * @param plannerEventListener
	 */
	public void registerEventListener(int plannerNotificationMask, PlannerEventListener plannerEventListener) {
		TestLog.info("entering registerEventListener()");
		if ((plannerManager != null)
				&& (plannerEventListener != null)
				&& (plannerNotificationMask != UpdateCancelContentFields.INVALID)) {
			plannerManager
				.addPlannerEventListener(plannerNotificationMask, plannerEventListener);
			TestLog.info("addPlannerEventListener() is registered");
		} else {
			TestLog
			.info(" Not Registered plannerEventListener");
		}
	}
	
	/**
	 * get required table for record booking
	 * 
	 * @param dvbEvent
	 * @return {@link Hashtable} which is required for record booking 
	 */
	public Hashtable getRequiredTableForRecording(DVBEvent dvbEvent) {
		Hashtable reqTable = new Hashtable();
		EventLocator dvbEventLocator = dvbEvent.getEventLocator();
		if(dvbEventLocator != null) {
		// set dvbEventLocator
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), dvbEventLocator);
		
		TestLog.info("PlannerRequestParamType.DVB_EVENT_INFORMATION not set");
		// set the event
	//	reqTable.put(new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION), dvbEvent);

		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));
		
		// set the booking BOOKING_RECURRENCE
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE), new Integer(PlannerParam.BookingRecurrence.SINGLE));
		
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY), new Integer(BookingStrategy.SCHEDULE));
		
		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE), new Integer(PlannerParam.BookingType.RECORD));
		}
		return reqTable;
	}
	
	/**
	 * get required table for remind/auto-tune booking 
	 * 
	 * @param dvbEvent
	 * @param autoTuneOption will be true for auto-tune otherwise false
	 * @return {@link Hashtable} for remind/auto-tune booking
	 */
	public Hashtable getRequiredTableForRemind(DVBEvent dvbEvent, boolean autoTuneOption) {
		Hashtable reqTable = new Hashtable();
		DVBEventLocator dvbEventLocator = (DVBEventLocator) dvbEvent
										.getEventLocator();
		if(dvbEventLocator != null) {
			
		// set the Locator
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), dvbEventLocator);
		
		// set the DVB_EVENT_INFORMATION
	//	reqTable.put(new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION), dvbEvent);

		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));
		
		// set the target BOOKING_RECURRENCE
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE), new Integer(PlannerParam.BookingRecurrence.SINGLE));
		
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY), new Integer(BookingStrategy.SCHEDULE));

		// set the booking option
		reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(autoTuneOption));

		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE), new Integer(BookingType.REMIND));
		}
		return reqTable;
	}
	
	/**
	 * get required table for updating the event for KEEP or LOCK option
	 * 
	 * @param dvbEvent
	 * @param plannerRequestParamTypeForKeepOrLock
	 * @param status
	 * @return {@link Hashtable} for updating KEEP or LOCK option
	 */
	public Hashtable getRequiredTableForUpdateEvent(DVBEvent dvbEvent, int plannerRequestParamTypeForKeepOrLock, boolean status) {
		Hashtable reqTable = new Hashtable();
		
		//creating locatorImpl as dummy locator, will be decided later what it would be?
		LocatorImpl locatorImpl = new LocatorImpl("PEP:dummyuri", Locator.LOCATOR_TYPE_XTV_EVENT , ContentOriginType.REMOTE_NETWORK);
		
		if((plannerRequestParamTypeForKeepOrLock != UpdateCancelContentFields.INVALID)
				&& (locatorImpl != null)) {
			
		// need to confirm what is needed to be set instead of locatorImpl for updating ?
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), locatorImpl);
		
		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));

		// set the booking type
		reqTable.put(new Integer(plannerRequestParamTypeForKeepOrLock), new Boolean(status));
		}
		return reqTable;
	}
	
	/**
	 * get required table for updating last viewed position
	 * 
	 * @param dvbEvent
	 * @param plannerRequestParamTypeForLastViewedPosition
	 * @param lastViewedPosition
	 * @return {@link Hashtable}  for updating last viewed position
	 */
	public Hashtable getRequiredTableForLastViewedPosition(DVBEvent dvbEvent, int plannerRequestParamTypeForLastViewedPosition,
				int lastViewedPosition) {
		Hashtable reqTable = new Hashtable();
		
		//creating locatorImpl as dummy locator, will be decided later what it would be?
		LocatorImpl locatorImpl = new LocatorImpl("PEP:dummyuri", Locator.LOCATOR_TYPE_XTV_EVENT , ContentOriginType.REMOTE_NETWORK);
		
		if((plannerRequestParamTypeForLastViewedPosition != UpdateCancelContentFields.INVALID)
				&& (locatorImpl != null)) {
			
			// need to confirm what is needed to be set instead of locatorImpl for updating ?
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), locatorImpl);
			
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));
	
			// set the booking type
			reqTable.put(new Integer(plannerRequestParamTypeForLastViewedPosition), new Integer(lastViewedPosition));
		}
		return reqTable;
	}
	
	/**
	 * get required table for canceling the event
	 * 
	 * @param dvbEvent
	 * @return {@link Hashtable}  for canceling the event
	 */
	public Hashtable getRequiredTableForCancel(DVBEvent dvbEvent) {
		Hashtable reqTable = new Hashtable();
		
		//creating locatorImpl as dummy locator, will be decided later what it would be?
		LocatorImpl locatorImpl = new LocatorImpl("PEP:dummyuri", Locator.LOCATOR_TYPE_XTV_EVENT , ContentOriginType.REMOTE_NETWORK);
		
		if(locatorImpl != null) {
			// need to confirm what is needed to be set instead of locatorImpl for updating ?
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), locatorImpl);
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));
	
			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE), new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		}
		return reqTable;
	}
	
	/**
	 * Generic method to print required exception
	 * 
	 * @param exception
	 * @param className
	 */
	public static void PrintException(Exception exception, String block) {
		TestLog.info(curentClassName + " PrintException() entry ");
		exception.printStackTrace();
		if (exception instanceof ObjectNotCreatedException) {
			TestLog.info("ObjectNotCreatedException in "+block);
		} else if (exception instanceof InvalidParameterException) {
			TestLog.info("InvalidParameterException in "+block);
		} else if (exception instanceof InvalidServiceException) {
			TestLog.info("InvalidServiceException in "+block);
		} else if (exception instanceof InvalidEventFilterException) {
			TestLog.info("InvalidEventFilterException in "+block);
		} else if (exception instanceof PlannerException) {
			PlannerException plannerException = (PlannerException) exception;
			TestLog.info("PlannerException in and id : "+block+ " " +plannerException.getMessageId());	
		} else if (exception instanceof IndexOutOfBoundsException) {
			TestLog.info("IndexOutOfBoundsException in "+block);
		} else if (exception instanceof NullPointerException) {
			TestLog.info("NullPointerException in "+block);
		} else if (exception instanceof IllegalArgumentException) {
			TestLog.info("IllegalArgumentException in "+block);
		} else if (exception instanceof Exception) {
			TestLog.info("Exception in "+block);
		}
		TestLog.info(curentClassName + " PrintException() exit");
	}
}
