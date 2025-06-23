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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  TunerDeviceImpl.java	     	        				*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class implements tuner device interface 				*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 ****************************************************************************** */

//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

import com.nds.epg.system.transportstream.FrontEndType;

/*
 * TunerDeviceImpl is an implementation of TunerDevice interface.
 */
public class TunerDeviceImpl extends DeviceImpl implements TunerDevice {

	private int tunerType;

	private int tunerMode;

	private int isWhiteListed;

	TunerDeviceImpl() {
              super();
		this.tunerType = FrontEndType.SATELLITE;
		this.tunerMode = TunerDevice.TUNER_MODE_NONE;
		this.isWhiteListed = 0;
	}

	public int getMode() {
		return this.tunerMode;
	}

	public int getTunerType() {
		return this.tunerType;
	}

	public boolean isWhiteListed() {
		boolean isPassed = false;

		if (this.isWhiteListed != 0) {
			isPassed = true;
		}
		return isPassed;
	}

}
//[FEATURE_PLUGGABLE_DEVICE_END]//
