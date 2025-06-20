/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.epg.system                  			*
 *  File Name           :  TimeUpdateEventImpl.java	     	        			*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system;

import com.nds.epg.system.TimeUpdateEvent;

/*
 * This class is used to notify time update information to Application.
 * It gives the time type information.
 */
public class TimeUpdateEventImpl implements TimeUpdateEvent {

	/* time type (LOCAL_TIME or/and UTC_TIME) */
	private int type;

	/*
	 * Default constructor
	 */
	protected TimeUpdateEventImpl() {
		/* Default Constructor */
	}

	protected TimeUpdateEventImpl(final int type) {
		this.type = type;
	}

	public int getType() {
		return this.type;
	}
}
