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
 *  File Name           :  PlannerRequestStatus.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all kind Planner request status.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * 
 * Interface <code>PlannerRequestStatus</code> provides the possible status of
 * planner request.
 * 
 * @see PlannerRequest#registerPlannerRequestListener(PlannerRequestListener)
 * @see PlannerRequestListener#onPlannerResponse(PlannerResponseEvent)
 * @see PlannerResponseEvent#getRequestStatus()
 * 
 */
public interface PlannerRequestStatus {
	/**
	 * Constant to indicate that request executed successfully.
	 */
	public static final int SUCCESS = 0;
	/**
	 * Constant to indicate that request is failed, reason unknown.
	 */
	public static final int FAILED = 1;
	/**
	 * Constant to indicate that booking failed, reason already booked.
	 */
	public static final int ALREADY_BOOKED = 2;
	/**
	 * Constant to indicate that booking failed, reason booking limit reached.
	 */
	public static final int MAXIMUM_BOOKINGS = 3;
	/**
	 * Constant to indicate that booking failed, reason collection booking
	 * (signup - sseries, push) limit reached.
	 */
	public static final int MAXIMUM_COLLECTION_BOOKING = 4;
	/**
	 * Constant to indicate that booking failed, reason system time not
	 * available.
	 */
	public static final int SYSTEM_TIME_NOT_AVAILABLE = 5;
	/**
	 * Constant to indicate that booking failed, reason not subscribed as PVR.
	 */
	public static final int NO_PVR_SUBSCRIPTION = 6;
	/**
	 * Constant to indicate that booking failed, reason PVR is not ready.
	 */
	public static final int PVR_NOT_READY = 7;
	/**
	 * Constant to indicate that booking failed, reason smart card is not
	 * inserted.
	 */
	public static final int CARD_NOT_PRESENT = 8;
	/**
	 * Constant to indicate that booking failed, reason smart card is not
	 * paired.
	 */
	public static final int CARD_NOT_PAIRED = 9;
	/**
	 * Constant to indicate that booking failed, reason service not recordable.
	 */
	public static final int SERVICE_NOT_RECORDABLE = 10;
	/**
	 * Constant to indicate that booking failed, reason event not recordable.
	 */
	public static final int EVENT_NOT_RECORDABLE = 11;
	/**
	 * Constant to indicate that booking is failed because of reason is service
	 * not subscribed.
	 */
	public static final int SERVICE_NOT_SUBSCRIBED = 12;
	/**
	 * Constant to indicate that booking failed, reason conflict.
	 */
	public static final int RESOURCE_CONFLICT = 13;
	/**
	 * Constant to indicate that requested functionality failed, as request
	 * parameters were invalid.
	 */
	public static final int INVALID_REQUEST_PARAMETER = 14;
	/**
	 * Constant to indicate that request failed, as session provider / MSP is
	 * busy, retry the operation.
	 */
	public static final int SESSION_PROVIDER_BUSY = 15;
	/**
	 * Constant to indicate that request failed, exceeded the maximum number of
	 * sessions.
	 */
	public static final int MAXIMUM_SESSIONS = 16;

	/**
	 * Constant to indicate that request failed, as there was communication
	 * error between client STB and headend.
	 */
	public static final int COMMUNICATION_ERROR = 17;

	/**
	 * Constant to indicate that request failed, as there was internal server
	 * error at headend side.
	 */
	public static final int INTERNAL_SERVER_ERROR = 18;

	/**
	 * Constant to indicate that request failed, as its not yet implemented.
	 */
	public static final int NOT_IMPLEMENTED = 19;

	/**
	 * Constant to indicate that request failed, as associated service is not
	 * available.
	 */
	public static final int SERVICE_UNAVAILABLE = 20;

	/**
	 * Constant to indicate that request failed, due to erroneous request
	 * format.
	 */
	public static final int BAD_REQUEST = 21;

	/**
	 * Constant to indicate that request failed, as it is not authorized.
	 */
	public static final int NOT_AUTHORIZED = 22;

	/**
	 * onstant to indicate that request failed, as booking it is not authorized.
	 */
	public static final int BOOKING_NOT_AUTHORIZED = 23;

	/**
	 * Constant to indicate that booking request failed, due to DISK conflict.
	 */
	public static final int DISK_SPACE_CONFLICT_DETECTED = 24;

	/**
	 * Constant to indicate that booking request failed, due to TUNER conflict.
	 */
	public static final int TUNER_CONFLICT_DETECTED = 25;

	/**
	 * Constant to indicate that booking request failed, due to PVR conflict.
	 */
	public static final int PVR_CONFLICTS = 26;

	/**
	 * Constant to indicate that request failed, as accociated privacy check
	 * with the request had failed.
	 */
	public static final int PRIVACY_CHECK_FAILED = 27;

	/**
	 * Constant to indicate that request failed, as it is forbidden.
	 */
	public static final int FORBIDDEN = 28;

	/**
	 * Constant to indicate that request failed, because of non existence of CDS
	 * object id.
	 */
	public static final int OBJECT_ID_DOES_NOT_EXIST = 29;

	/**
	 * Constant to indicate that request failed, because of non existence of
	 * resource.
	 */
	public static final int RESOURCE_DOES_NOT_EXIST = 30;

	/**
	 * Constant to indicate that request failed, as HTTP header was invalid.
	 */
	public static final int INVALID_HEADER = 31;

	/**
	 * Constant to indicate that request failed, because of transaction timed
	 * out. Remote PVR could not be contacted via the network to execute the
	 * requested action
	 */
	public static final int TRANSACTION_TIMEOUT = 32;

	/**
	 * Constant to indicate that request failed, because of missing metatdata.
	 * CDVR catalogue subsystem couldn't provide metadata information.
	 */
	public static final int METADATA_MISSING = 33;

	/**
	 * Constant to indicate that request is partial success with multiple request, reason unknown.
	 */
	public static final int PARTIAL = 34;
}