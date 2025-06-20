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
 *  File Name           :  PlannerRequestType.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all kind Planner request types.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * Interface <code>PlannerRequestType</code> provides the request type which can
 * formed to planner manager.
 * 
 * @see PlannerManager#createPlannerRequestInfo(int plannerRequestType)
 */
public interface PlannerRequestType {
	/**
	 * Add event for booking
	 */
	public static final int BOOK = 1;

	/**
	 * Update the properties of existing booking like last view position etc.
	 */
	public static final int UPDATE = 2;

	/**
	 * Cancel the booking.
	 */
	public static final int CANCEL_BOOKING = 3;
	/**
	 * Session control operation.This request type can be used to manage the
	 * session related to download or transcode.
	 * 
	 */
	public static final int SESSION_CONTROL = 4;

	/**
	 * Request to get data.
	 *
	 * For this request application must set the parameter
	 * {@link PlannerRequestParamType#FETCH_DATA_TYPE} and the possible data
	 * requests are {@link PlannerParam.FetchDataType}<br>
	 */
	public static final int FETCH = 5;

}