/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  
 *  File Name           :  BrowseResponseListener.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>BrowseResponseListener</code> is an interface which represents browse
 * response listener.
 * </p>
 * 
 * <p>
 * <code>BrowseResponseListener</code> interface is used to provide response
 * receipt to the EPG that contains <code> BrowseResponseEvent </code>.
 * BrowseResponseEvent consist of Request Status, <code> DLNADevice </code>,
 * <code> HNDObjectList </code> and other details.
 * </p>
 * <p>
 * This listener should be resgistered through
 * {@link DLNADeviceBrowser#browseRequest(BrowseRequestParams, BrowseResponseListener)}
 * </p>
 */

public interface BrowseResponseListener {

	/**
	 * Indicates that the Browse Request is successful.
	 */
	public static final int BROWSE_REQUEST_SUCCEEDED = 0;

	/**
	 * Indicates that the Browse Request operation failed.
	 */
	public static final int BROWSE_REQUEST_FAILED = 1;

	/**
	 * Indicates that the Browse Request is successful, but no results found.
	 */
	public static final int BROWSE_REQUEST_RESULT_EMPTY = 2;

	/**
	 * Callback method, called on reciept of response for browse request made by
	 * Application.
	 * 
	 * @param browseResponseEvent
	 *            Gives details of the response for browse request.
	 */
	public void browseResponseReceived(BrowseResponseEvent browseResponseEvent);

}
//[FEATURE_MEDIA_EXTENDER_END]//