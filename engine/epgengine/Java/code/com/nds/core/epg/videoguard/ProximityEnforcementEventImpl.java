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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  ProximityEnforcementEventImpl.java           		*
 *  Author              :  Ruchid                                      			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Proximity CA event   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   Ruchid  $$Date:   27 june 2010 23:10:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.ProximityEnforcementEvent;

public class ProximityEnforcementEventImpl implements ProximityEnforcementEvent {

	private int eventID;

	public ProximityEnforcementEventImpl(final int eventID) {
		this.eventID = eventID;
	}

	public int getID() {
		return eventID;
	}
}
