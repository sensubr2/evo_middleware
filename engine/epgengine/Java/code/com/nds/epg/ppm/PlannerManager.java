/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerManager.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Manager class for all kind booking operation on the
 *  					:  events.This manager gives an infrastructure to 
 *  					:  perform all kind of booking like local disk
 *  					:  booking, remote booking , TBR etc.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.core.epg.ppm.PlannerManagerImpl;

/**
 * <code>PlannerManager</code> is a singleton manager class to provide single
 * level operations on <code>Planner</code> like requesting for booking,
 * updating an existing booking, deleting a bookings,listen for planner
 * update,record update,remind update etc.
 * <p>
 * <strong>For example:</strong> <br>
 * If application has got the event/content list (may be outcome of global
 * search or genre based content search or DVB si event list etc.), and then
 * user select one content/event to record then application can follow the
 * following methods to book an event for recording. </br>
 * <ol>
 * <li>Create Planner manager instance using
 * {@link PlannerManager#getInstance()}</li>
 * 
 * <li>Add the record listener using mask
 * {@link PlannerManager#PLANNER_EVENT_NOTIFY_RECORD_MASK} and API
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}</li>
 * <li>Add the planner update listener using mask
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} or
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK} and API
 * {@link #addPlannerEventListener(int, PlannerEventListener)}</li>
 * <li>Add the reminder listener using the mask
 * {@link PlannerManager#PLANNER_EVENT_NOTIFY_REMINDER_MASK} and API
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}</li>
 * <li>Create the <code>PlannerRequestInfo</code> with the required request type
 * by calling {@link PlannerManager#createPlannerRequestInfo(int)} with
 * {@link PlannerParam.BookingType}</li>
 * <li>Create a hash table and set the key value pair. Key should be
 * PlannerRequestParamType and value should be respective expected object. This
 * is will set all the parameter required for selected request type in hash.For
 * example for request type BOOK required parameters are locator,booking type,
 * target type etc.</li>
 * <li>Set the hash in planner request info by calling
 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])}
 * <li>Create the {@link PlannerRequest} object by calling
 * {@link PlannerManager#createPlannerRequest(PlannerRequestInfo)}</li>
 * <li>Once created the <code>PlannerRequest</code> object, application should
 * set <code>PlannerRequestListener</code> by calling
 * {@link PlannerRequest#registerPlannerRequestListener(PlannerRequestListener)}
 * method.</li>
 * <li>Send the planner request with the above created request object by calling
 * {@link PlannerRequest#send()}</li>
 * <li>Wait for notification from the PPM (Personal Planner Manager).</li>
 * <li>Once the response is available, application will be notified via
 * {@link PlannerRequestListener#onPlannerResponse(PlannerResponseEvent)}</li>
 * <li>Application shall call {@link PlannerResponseEvent#getRequestStatus()}
 * method to get the response status object i.e. {@link PlannerRequestStatus}.</li>
 * <li>If the status received is {@link PlannerRequestStatus#SUCCESS} than
 * application can conclude that requested booking is done successfully.</li>
 * <li>If there is any booking conflict then request status will be notified as
 * {@link PlannerRequestStatus#RESOURCE_CONFLICT}. Application shall further use
 * URCM module to resolve conflicts.</li>
 * <li>Once conflict is resolved all the above operation / steps will be
 * repeated once again to complete the booking.</li>
 * <li>On any planner update application will receive notification via
 * {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerUpdateEvent}</li>
 * <li>On any schedule recording status update application will receive
 * notification via {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerRecordEvent}</li>
 * <li>On any reminder notification application will receive notification via
 * {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerReminderEvent}</li>
 * <li>If the planner request status received is
 * {@link PlannerRequestStatus#FAILED} etc.(i.e. other than SUCCESS) than
 * application can display an error pop-up to the viewer with the error code.</li>
 * </ol>
 * </p>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * *** <B>USECASE -1 . BOOK an event for recording on network. (NETWORK PVR)</B> *******
 *  public class NPVRBookSample implements PlannerRequestListener,
 *      ConflictListener, PlannerEventListener, ConflictResolutionListener {
 * 	
 * 	ConflictController controller = null;
 * 	ConflictInfo info = null;
 * 
 * 	public NPVRBookSample() {
 * 
 *      // <B>Step 0: Create planner manager instance and register all listener
 *      // on boot-up.Please note these listener are not specific to booking ,
 *      // these are general
 *      // update listener which application should hook on boot-up itself</B>
 *      ResourceConflictManager rcmgr = ResourceConflictManager.getInstance();
 * 		PlannerManager pManager = PlannerManager.getInstance();
 *      rcmgr.addConflictListener(this);
 *      pManager.addPlannerEventListener(
 *              PlannerManager.PLANNER_EVENT_NOTIFY_REMINDER_MASK, this);
 *      pManager.addPlannerEventListener(
 *              PlannerManager.PLANNER_EVENT_NOTIFY_RECORD_MASK, this);
 * 		// <B>Step 1: Create planner request info.</B>
 * 		PlannerRequestInfo reqInfo = pManager
 * 				.createPlannerRequestInfo(PlannerRequestType.BOOK);
 *      Hashtable[] tableArray = new Hashtable[1];
 *      Hashtable reqTable = tableArray[0];
 *      Object dvbEventLocator;
 *      // set the event locator of the event which user want to book for nPVR
 *      // recording.
 *      reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
 *              dvbEventLocator);
 * 		// set the target type
 * 		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
 *              new Integer(PlannerParam.TargetType.NETWORK_PVR));
 * 		// set the booking type
 * 		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
 *              new Integer(PlannerParam.BookingType.RECORD));
 * 		// set the hash table in planner request info
 *      reqInfo.setRequestParams(tableArray);
 * 		// <B>Step 2: Create the planner request object.</B>
 * 		PlannerRequest requestObj = null;
 * 		try {
 * 			requestObj = pManager.createPlannerRequest(reqInfo);
 * 		} catch (PlannerException e) {
 * 			// Auto-generated catch block
 * 			e.printStackTrace();
 * 		}
 *      // <B>Step 3: register the response listener.This will be invoked after
 *      // planner request send operation.</B>
 * 		requestObj.registerPlannerRequestListener(this);
 * 		// <B>Step 4: Perform the execute/send operation on request</B>
 * 		try {
 * 			requestObj.send();
 * 		} catch (PlannerException e) {
 * 			// Auto-generated catch block
 * 			e.printStackTrace();
 * 		}
 * 	}
 * 
 *  // <B>Step 5: Application will be notified on below method on planner
 *  // response</B>
 *  // if there is no conflict in system for asked booking.If there is conflict
 *  // than this callback will come after <B>step 6</B>.
 *  public void onPlannerResponse(PlannerResponseEvent event) {
 * 		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS) {
 * 			// SUCESSFULLY NETWORK PVR BOOKING DONE.
 * 		} else if (event.getRequestStatus() == PlannerRequestStatus.RESOURCE_CONFLICT) {
 * 			// BOOKING CONFLICT, resolve conflict with URCM, and then retry booking again 
 * 		} else {
 * 			// Display OSD to user with error code as operation is failed.
 * 		}
 * 	}
 * 
 * 
 *  public void onPlannerEvent(PlannerEvent plannerEvent) {
 *      // Handle planner events such as reminder, record etc
 * 
 * 	}
 * 
 *  </B>***** USECASE -2 . Update the property of existing booking. *****</B>
 * // <I>Follow <B>Step 0 </B><B>Step1 </B> with {@link PlannerRequestType#UPDATE} and set
 * // all the required parameters in hash</I>
 * // <I>Follow <B>Step 2 </B>,<B>Step 3 </B>,<B>Step 4 </B>,<B>Step 5 </B>
 * // respectively.Please note there won't be any conflict notification during
 * // update operation </I>
 * 
 * <B>***** USECASE -3 . Delete an existing booking/recorded content. *</B>
 * // <I>Follow <B>Step 0 </B> <B>Step 1 </B> with {@link PlannerRequestType#CANCEL_BOOKING} and set
 * // all the required parameters in hash</I>
 * // <I>Follow <B>Step 2 </B>,<B>Step 3 </B>,<B>Step 4 </B>,<B>Step 5 </B>
 * // respectively.Please note there won't be any conflict notification during
 * // delete operation </I>
 * 
 * </pre>
 * <p>
 * <B> ----------------- CALL's FLOW SEQUENCES-------</B>
 * </p>
 * <p>
 * <B></B>Personal Planner Manager Init Sequence<br>
 * </p>
 * <p>
 * <img src=
 * "http://doogle:90/Download.aspx?ObjectID=!V3!INDMPRODUCTION1!C!D$27800!D"/>
 * </p>
 * <p>
 * <B></B> Booking Sequence<br>
 * </p>
 * <p>
 * <img src=
 * "http://doogle:90/Download.aspx?ObjectID=!V3!INDMPRODUCTION1!C!D$27789!D" />
 * </p>
 * <p>
 * <B></B>Series booking sequence<br>
 * </p>
 * <p>
 * <img src=
 * "http://doogle:90/Download.aspx?ObjectID=!V3!INDMPRODUCTION1!C!D$27791!D" />
 * </p>
 * <p>
 * <B></B>Upgrade an existing booking to series sequence<br>
 * </p>
 * <p>
 * <img src=
 * "http://doogle:90/Download.aspx?ObjectID=!V3!INDMPRODUCTION1!C!D$27799!D " />
 * </p>
 * 
 */
public abstract class PlannerManager {
	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get the
	 * booking notification[i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_BOOKED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK = 0X0001;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get the
	 * planner event cancellation notification[i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_CANCELLED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK = 0X0002;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get the
	 * planner event Update(property change) notification [i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_UPDATED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK = 0X0004;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get record
	 * notifications [i.e. {@link PlannerRecordEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_RECORD_MASK = 0X0008;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get
	 * reminder related notifications [i.e. {@link PlannerReminderEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_REMINDER_MASK = 0X0010;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get
	 * content session status related notifications [i.e.
	 * {@link PlannerSessionEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK = 0X0020;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link #addPlannerEventListener(int, PlannerEventListener)} to get all
	 * planner related notification. [i.e]: <li>{@link PlannerUpdateEvent}</li>
	 * <li>{@link PlannerRecordEvent}</li> <li>{@link PlannerReminderEvent}</li>
	 * <li>{@link PlannerSessionEvent}</li>
	 */
	public static final int PLANNER_EVENT_NOTIFY_ALL_MASK = 0XFFFF;

	/*
	 * Holds the PlannerManager instance.
	 */
	private static PlannerManager instance;

	/* Default constructor */
	protected PlannerManager() {
		/* singleton so making constructor protected */
	}

	/**
	 * <code>PlannerManager</code> class is a singleton, so do not allow access
	 * to constructor but do offer a <code>getInstance()</code> method.
	 * 
	 * <p>
	 * <code>PlannerManager</code> is a singleton class which manage all
	 * operation on planner like booking,booking update etc.
	 * </p>
	 * 
	 * @return the instance of <code>PlannerManager</code>.
	 */
	public static PlannerManager getInstance() {

		if (instance == null) {
			instance = new PlannerManagerImpl();
		}
		return instance;
	}

	/**
	 * Method to get the <code>PlannerRequestInfo</code> object.<br>
	 * Application can pass the required request type and can get the request
	 * info object which can be used further to set the request input parameters
	 * etc.
	 * <p>
	 * 
	 * @param plannerRequestType
	 *            from {@link PlannerRequestType}
	 * @return {@link PlannerRequestInfo}
	 * @throws IllegalArgumentException
	 *             : if input is other then request type defined in
	 *             {@link PlannerRequestInfo}.
	 */
	public abstract PlannerRequestInfo createPlannerRequestInfo(
			int plannerRequestType);

	/**
	 * Method to create the <code>PlannerRequest</code> object.
	 * 
	 * <p>
	 * <code>PlannerRequest</code> object can be used to set information that is
	 * associated with request object like <code>PlannerRequestInfo</code> and
	 * <code>PlannerRequestListener</code>. <br>
	 * Application can make use of the same <code>PlannerRequest</code> object
	 * just by changing either of the above request parameters for same request
	 * types.
	 * </p>
	 * 
	 * @param reqInfo
	 *            object {@link PlannerRequestInfo}.
	 * 
	 * @return {@link PlannerRequest}, planner request object.
	 * 
	 * @throws IllegalArgumentException
	 *             If input parameters is null.
	 * @throws PlannerException
	 *             If any error occurred while create the planner request.
	 */
	public abstract PlannerRequest createPlannerRequest(
			PlannerRequestInfo reqInfo) throws PlannerException;

	/**
	 * Method to add the listener for planner event notifications.
	 * 
	 * @param plannerNotificationMask
	 *            <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_RECORD_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_REMINDER_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_ALL_MASK}
	 *            <p>
	 * @param listener
	 *            : {@link PlannerEventListener}
	 * @throws IllegalArgumentException
	 *             Invalid input mask.[Other than above listed
	 *             plannerNotificationMask] or if listener object is null.
	 */
	public abstract void addPlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener);

	/**
	 * Method to remove the planner event listener when planner notification are
	 * no more required.
	 * 
	 * @param plannerNotificationMask
	 *            <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_RECORD_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_REMINDER_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_ALL_MASK}
	 *            <p>
	 * @param listener
	 *            : {@link PlannerEventListener}
	 * @throws IllegalArgumentException
	 *             Invalid input mask.[Other than above listed
	 *             plannerNotificationMask] Or if listener object is null.
	 */
	public abstract void removePlannerEventListener(
			int plannerNotificationMask, PlannerEventListener listener);

}
