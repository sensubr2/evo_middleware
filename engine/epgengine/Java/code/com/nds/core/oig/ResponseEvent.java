/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  ResponseEvent.java   	                  	       	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a Interface for the propagating the			*
 *  					   OIG response to registered object by application.	*										*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
* <P>
* Interface used to get a request with the corresponding response.
* As a part of Response event call back application will get the response object.
* </P>
*/
public interface ResponseEvent {
	/**
	 * <P>
	 * Gets the status.
	 * </P>
	 */
	public int getStatus();

	/**
	 * <P>
	 * Gets the transaction ID for request-response.
	 * </P>
	 */
	public int getID();

	/**
	 * <P>
	 * Gets the response type.
	 * </P>
	 */
	public int getType();

	/**
	 * <P>
	 * Gets the reponse.
	 * </P>
	 */
	public Response getResponse();
}
//[FEATURE_IP_OIG_CLIENT_END]//
