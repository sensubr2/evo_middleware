/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  GPRSStatusEventImpl.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Contains GPRS device status event information
 ******************************************************************************/
package com.nds.core.epg.gprs;

import com.nds.epg.gprs.GPRSStatusEvent;

/**
 * <code>GPRSStatusEvent</code> provide information for all kind of GPRS status
 * events.
 */
public class GPRSStatusEventImpl implements GPRSStatusEvent {

	private int gprsStatus;

	/*
	 * Default Constructor
	 */
	protected GPRSStatusEventImpl() {
		super();
	}

	/*
	 * Protected constructor
	 */
	protected GPRSStatusEventImpl(final int gprsStatus) {
		this.gprsStatus = gprsStatus;
	}

	public int getStatus() {
		return this.gprsStatus;
	}
}