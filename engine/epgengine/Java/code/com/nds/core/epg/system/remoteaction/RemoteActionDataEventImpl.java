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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.remoteAction					*
 *  File Name           :  RemoteActionDataEventImpl    						*
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class with all data related to remote action			*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.remoteaction;

import com.nds.epg.system.remoteaction.RemoteActionDataEvent;

public class RemoteActionDataEventImpl implements RemoteActionDataEvent {

	private Object data;
	private long handle;
	private int source;
	private int actionType;

	/*
	 * Default constructor.
	 */
	protected RemoteActionDataEventImpl() {
		this.source = 0;
		this.actionType = 0;
		this.handle = 0;
		this.data = null;
	}

	protected RemoteActionDataEventImpl(final int source, final int type,
			final Object data) {
		this.source = source;
		this.actionType = type;
		this.data = data;
	}

	public Object getData() {
		return data;
	}

	public int getSource() {
		return source;
	}

	public int getType() {
		return actionType;
	}
	
	protected void setType(final int type) {
		this.actionType = type;
	}
	
	protected void setData(final Object data) {
		this.data = data;
	}
}
