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
 *  File Name           :  PlannerRequest.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all Planner Request.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerRequest</code> provide interface to application for setting the
 * information that is associated like <code>PlannerRequestInfo</code>, and
 * <code>PlannerRequestListener</code>.
 * 
 * <p>
 * Application can make use of the same <code>PlannerRequest</code> object just
 * by changing either of the above request parameters. <br>
 * This gives flexibility to application of using the same request object if
 * only 1 request parameter is changed instead of creating a new request object
 * completely, provided request type is same.
 * </p>
 * 
 * @see PlannerRequestInfo
 * @see PlannerRequestListener
 */
public interface PlannerRequest {
	/**
	 * Method to execute the planner request.
	 * 
	 * <p>
	 * This call will send a query to the PPM(personal planner manager) for
	 * requested planner operation. <br>
	 * </p>
	 * <p>
	 * This is an asynchronous call and once the response from PPM is available,
	 * application will be notified with the
	 * {@link PlannerRequestListener#onPlannerResponse(PlannerResponseEvent)}
	 * call-back method.
	 * </p>
	 * 
	 * @throws PlannerException
	 *             If no parameters are set in the <code>requestObj</code> or
	 *             previous request is not completed yet or send fails.
	 */
	public void send() throws PlannerException;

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
	 * 
	 * @throws PlannerException
	 *             If any error occurred while destroying the request like
	 *             Unrecognized request object or request is already destroyed
	 *             etc.
	 */
	public void destroy() throws PlannerException;

	/**
	 * Method to register the planner request listener.
	 * 
	 * <p>
	 * When response is available, application will be notified using this
	 * Registered listener
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link PlannerRequestListener}
	 * @throws IllegalArgumentException
	 *             If input is null
	 */
	public void registerPlannerRequestListener(
			PlannerRequestListener reqListener);

	/**
	 * Method to get the {@link PlannerRequestInfo} object set with this request
	 * object.
	 * 
	 * @return {@link PlannerRequestInfo}
	 */
	public PlannerRequestInfo getRequestInfo();
}
