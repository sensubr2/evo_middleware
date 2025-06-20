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
 *  File Name           :  PlannerResponseEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all kind Planner response.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * Interface <code>PlannerResponseEvent</code> will be notified as a part of
 * planner request callback.This interface provide the method to check the
 * status of request.
 * 
 * @see PlannerManager#createPlannerRequest(PlannerRequestInfo)
 * @see PlannerRequest#registerPlannerRequestListener(PlannerRequestListener)
 * @see PlannerRequestListener#onPlannerResponse(PlannerResponseEvent)
 * 
 */

public interface PlannerResponseEvent {

	/**
	 * Method to get the status event for this response which provides the error
	 * status, description etc.
	 * 
	 * @return {@link PlannerRequestStatus}
	 */
	public int getRequestStatus();

	/**
	 * Method to get the planner request for which this response event has
	 * arrived. Once Application get the response event than application need to
	 * destroy the request using {@link PlannerRequest#destroy()}.
	 * 
	 * @return {@link PlannerRequest}.
	 */
	public PlannerRequest getPlannerRequest();

	/**
	 * Method to get the extra data associated with the planner response, if
	 * any.
	 * 
	 * @return {@link PlannerResponseExtraData}
	 */
	public PlannerResponseExtraData getExtraData();
}