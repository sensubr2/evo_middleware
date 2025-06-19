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
 *  File Name           :  PlannerRequestListener.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Listener Interface class for all Planner Request response.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerRequestListener</code> interface is used to handle planner
 * response events that are triggered to indicate the status of the planner
 * request.
 * 
 * <P>
 * Application will get notified with the registered listener via
 * {@link PlannerRequest#registerPlannerRequestListener(PlannerRequestListener)}
 * . <br>
 * On receiving the call-back, application need to get the status object via
 * {@link PlannerResponseEvent#getRequestStatus()}. <br>
 * If the request status returned by
 * {@link PlannerResponseEvent#getRequestStatus()} method is
 * {@link PlannerRequestStatus#SUCCESS}, it indicate the request sent previously
 * for the planner operation is completed and the expected out data is
 * available. <br>
 * 
 * @see PlannerResponseEvent
 * @see PlannerRequest
 */
public interface PlannerRequestListener {
	/**
	 * Call-back method that notifies application with the planner request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link PlannerResponseEvent}
	 * @see PlannerResponseEvent
	 */
	public void onPlannerResponse(PlannerResponseEvent responseEvent);
}
