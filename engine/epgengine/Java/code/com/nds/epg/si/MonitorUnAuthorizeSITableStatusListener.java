/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             				*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              		*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             						*
 *  Project Name		:  VMEngine                                            				*
 *  Task/Module Name	:  com.nds.epg.si										*
 *  File Name			:  MonitorUnAuthorizeSITableStatusListener.java                   *
 *  Author			:  Kalyanasundaram g                                       			*
 *  Originated			:									                  		*
 *  Description		:  Interface to deal with un authorize SI Table     			*
 
 ********************************************************************************/
 
package com.nds.epg.si;

import java.util.Vector;

/**
 * <p>
 * <code>MonitorUnAutorizeSITableStatusListener</code> will be the listener interface
 * for the Unauthorize SI table monitor.
 * </p>
 * 
 * <p>
 * The Application will implements this listener interface. So that whenever the
 * Middleware Acquisition of any un authronized DVB SI Tables which was requested
 * in the table monitor mask, this notification will send to the application.
 * </p>
  */
public interface MonitorUnAuthorizeSITableStatusListener extends SITableIdentifiers{
 	/**
	 * This method will call if any unauthorize registered SI table will arrive.
	 * @param tableId
	 *            <p>
	 *            NIT : Function will have the network id of the currently tuned
	 *            network as an input vector parmeter of listener function.
	 *            </p>
	 * 
	 * @param obj
	 */
	public void UnAuthorizeSITableAquired(int tableId, Vector obj);
}

