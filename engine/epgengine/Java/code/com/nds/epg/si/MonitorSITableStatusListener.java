/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  MonitorSITableStatusListener.java                   	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI Table monitor     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Apr 17 2006 15:44:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

import java.util.Vector;

/**
 * <p>
 * <code>MonitorSITableStatusListener</code> will be the listener interface
 * for the SI table update monitor.
 * </p>
 * 
 * <p>
 * The Application will implements this listener interface. So that whenever the
 * Middleware updates its internal DVB SI database tables will be notified to
 * application, so that application will reconstruct/refresh their framework.
 * </p>
 * NIT(NetWork Information Table) table will carry the all service of the
 * currently tuned network.
 * </p>
 * <p>
 * BAT(Boqute Association Table) table will carry the all service subscribed for
 * the current user. Application can able to build the service list after BAT
 * aquisition.
 * </p>
 * <p>
 * SDT(Service Description Table) will carry all the full all service info of
 * the currently tuned transport stream.
 * </p>
 * <p>
 * EIT(Event Information Table) PF(Present/Following), EIT SCH(scheduler) and
 * EIT REF(nvod refernce) tables will carrying the event information information
 * of current/following, future, nvod reference event. Application can reterview
 * the event list from the service only after aquiring the corresponding service
 * EIT PF, EIT scheduler and EIT refernce tables.
 * <p>
 */
public interface MonitorSITableStatusListener extends SITableIdentifiers {
	/**
	 * 
	 * @param tableId
	 *            <p>
	 *            NIT : Function will have the network id of the currently tuned
	 *            network as an input vector parmeter of listener function.
	 *            </p>
	 *            <p>
	 *            BAT : Function will have the Subscriber BAT id as an input
	 *            vector parmeter of listener function.
	 *            </p>
	 *            <p>
	 *            SDT : Function will have the service locator of the currently
	 *            tuned transport as an input vector parmeter of listener.
	 *            Transport stream was representd by the service
	 *            locator(network_id, transport_id) and ignore the service id.
	 *            </p>
	 *            <p>
	 *            EIT_PF : Function will have the service locator of the service
	 *            for which eit present/following were aquired as an input
	 *            vector parmeter of listener.
	 *            </p>
	 *            <p>
	 *            EIT_REF : Function will have the service locator of the
	 *            service for which eit reference were aquired as an input
	 *            vector parmeter of listener.
	 *            </p>
	 *            <p>
	 *            EIT_SCH : Function will have the service locator and eit
	 *            schedule depth(in days) of the service for which eit scheduler
	 *            were aquired as an input vector parmeter of listener.
	 *            </p>
	 *            <p>
	 *            PDT : Function will have the auxillary private data component
	 *            type as an input vector parmeter of listener function.
	 *            </p>
	 * 
	 * @param obj
	 */
	public void siTableAquired(int tableId, Vector obj);
}
