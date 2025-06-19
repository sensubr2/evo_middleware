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
 *  Task/Module Name    :  com.nds.core.epg.si                  				*
 *  File Name           :  ServiceListUpdateEventImpl.java	     	        	*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	* 
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si;

import com.nds.epg.si.ServiceListUpdateEvent;

/*
 * This Class is used to notify service list update information to Application.
 * It gives the source and status values.
 */
public class ServiceListUpdateEventImpl implements ServiceListUpdateEvent {

	/* service source */
	private int source;

	/* service Status */
	private int status;

	/* Table Mask */
	private int tableMask;

	/*
	 * Default constructor
	 */
	protected ServiceListUpdateEventImpl() {
		/* Default Constructor */
	}

	/*
	 * Constructs
	 */
	protected ServiceListUpdateEventImpl(final int source, final int status, final int tableMask) {
		this.source = source;
		this.status = status;
		this.tableMask = tableMask;
	}

	/*
	 * Method to get source.
	 */
	public int getSource() {
		return this.source;
	}

	/*
	 * Method to get status.
	 */
	public int getStatus() {
		return this.status;
	}

	/*
	 * Method to get tableMask.
	 */
	public int getTableType() {
		return this.tableMask;
	}

}
