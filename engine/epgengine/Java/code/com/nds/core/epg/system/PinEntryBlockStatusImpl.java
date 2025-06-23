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
 *  Task/Module Name    :  com.nds.core.epg.system								    *
 *  File Name           :  PinEntryBlockStatusImpl.java  				            *
 *  Author              :  Manmohan Dasari		                                *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with  Pin Block Timer Expiry           *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system;

import com.nds.epg.system.PinEntryBlockStatus;

public class PinEntryBlockStatusImpl implements PinEntryBlockStatus {
	private int remainingTime;

	PinEntryBlockStatusImpl(final int remainingTime) {
		this.remainingTime = remainingTime;
	}

	public int getRemainingTime() {
		return this.remainingTime;
	}

}
