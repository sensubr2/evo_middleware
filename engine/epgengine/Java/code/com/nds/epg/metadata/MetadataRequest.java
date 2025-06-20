/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataRequest.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataRequest</code> provide interface to application for setting the
 * information that is associated like <code>RequestInfo</code>,
 * <code>ParamBag</code> and <code>MetadataRequestListener</code>.
 * 
 * <p>
 * Application can make use of the same <code>MetadataRequest</code> object just
 * by changing either of the above request parameters. <br>
 * This gives flexibility to application of using the same request object if
 * only 1 request parameter is changed instead of creating a new request object
 * completely.
 * </p>
 * 
 * @see RequestInfo
 * @see ParamBag
 * @see MetadataRequestListener
 */
public interface MetadataRequest {

	/**
	 * Method to send the metadata request.
	 * 
	 * <p>
	 * This call will send a query to the server for fetching the metadata. <br>
	 * Property Identifier list are provided as part of
	 * {@link #updateParamBag(ParamBag)} method and the content information for
	 * which the metadata needs to be fetched is provided as part of
	 * {@link #updateRequestInfo(RequestInfo)} method explicitly by application.
	 * </p>
	 * <p>
	 * This is an asynchronous call and once the response from server is
	 * available, application will be notified with the
	 * {@link MetadataRequestListener#notifyMetadataResponse(MetadataResponseEvent)}
	 * callback method.
	 * </p>
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Application can use this method again after
	 * changing any of the mandatory parameters. In that case application need
	 * to make sure that the previous request is cancelled i.e.
	 * {@link #cancel()} if previous request was not yet completed. If it was
	 * completed then application can ignore calling {@link #cancel()} method.
	 * </p>
	 * 
	 * @throws MetadataException
	 *             If no parameters are set in the <code>requestObj</code> or
	 *             previous request is not completed yet.
	 */
	public void send() throws MetadataException;

	/**
	 * Method is to cancel the already sent metadata request.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>This is mandatory call for application if they
	 * want to use the same request object for querying again with updated
	 * properties. If previous request was already completed then application
	 * can ignore calling this method.
	 * </p>
	 * 
	 * @throws MetadataException
	 *             If request was not send previously or request was already
	 *             completed.
	 */
	public void cancel() throws MetadataException;

	/**
	 * Method to destroy metadata request.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <i><b>mandatory</b></i> call to be made
	 * by application when <code>MetadataRequest</code> object is no longer in
	 * use. This call will ensure that the resources allocated for this object
	 * are flushed completely. <br>
	 * Once destroyed, application will not get any response, if it is in queue.
	 * <br>
	 * Application can still make use of the previous responses till those are
	 * not explicitly destroyed.
	 * </p>
	 * 
	 * @throws MetadataException
	 *             If any error occurred while destroying the request like
	 *             unrecognised request object or request is already destroyed
	 *             etc.
	 */
	public void destroy() throws MetadataException;

	/**
	 * Method to update the request info object.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Application can call this method when they want to
	 * re-use this object with different properties. <br>
	 * If called while the previous request was not completed, this method will
	 * throw exception.
	 * </p>
	 * 
	 * @param reqInfo
	 *            {@link RequestInfo}
	 * @throws IllegalArgumentException
	 *             If input is null
	 * @throws MetadataException
	 *             If previous request is still in progress.
	 */
	public void updateRequestInfo(RequestInfo reqInfo)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to update the param bag.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Application can call this method when they want to
	 * re-use this object with different properties. <br>
	 * If called while the previous request was not completed, this method will
	 * throw exception.
	 * </p>
	 * 
	 * @param reqParamBag
	 *            {@link ParamBag}
	 * @throws IllegalArgumentException
	 *             If input is null
	 * @throws MetadataException
	 *             If previous request is still in progress.
	 */
	public void updateParamBag(ParamBag reqParamBag)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to register the metadata request listener.
	 * 
	 * <p>
	 * When response is available, application will be notified using this
	 * reqistered listener
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link MetadataRequestListener}
	 * @throws IllegalArgumentException
	 *             If input is null
	 */
	public void registerMetadataRequestListener(
			MetadataRequestListener reqListener)
			throws IllegalArgumentException;

	/**
	 * Method to get the parameters bag set with this request object.
	 * 
	 * @return {@link ParamBag}
	 */
	public ParamBag getParamBag();

	/**
	 * Method to get the {@link RequestInfo} object set with this request
	 * object.
	 * 
	 * @return {@link RequestInfo}
	 */
	public RequestInfo getRequestInfo();
}
