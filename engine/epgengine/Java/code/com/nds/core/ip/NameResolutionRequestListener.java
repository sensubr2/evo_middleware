/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  NameResolutionRequestListener.java    				*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for Name Resolution Request Listener	  	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

/**
 * <code>NameResolutionRequestListener</code> provide interface to JEPG for
 * Name Resolution Request Response.
 */
public interface NameResolutionRequestListener {
	/**
	 * Callback method that notifies JEPG with the request status.
	 * 
	 * @param responseEvent
	 *            response event object i.e.
	 *            {@link com.nds.core.ip.NameResolutionResponseEvent}
	 */
	public void notifyNameResolutionResponse(
			NameResolutionResponseEvent responseEvent);
}
