//[FEATURE_GENIE_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.geniesupport
 *  File Name           :  RfFrontEndDevice.java
 *  Author              :  Basawaraj P
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.geniesupport;

public class RfFrontEndDevice extends DeviceInfo{

	/* Tuner unlock event */
	public static final int FRONT_END_UNLOCKED = 0;

	/* Tuner lock event */
	public static final int FRONT_END_LOCKED = 1;
	
	/* Tuner Device index */
	private int deviceNo;

	/* Tuner Mode (DVBS/DVBS2/DVBT) */
	private int tunerMode;

	/* Tuner events */
	private int event;

	
	public void setDeviceNo(int deviceIndex) {

		this.deviceNo = deviceIndex;
	}

	public void setMode(int mode) {

		this.tunerMode = mode;
	}

	public void setEvent(int event) {

		this.event = event;
	}

}
//[FEATURE_GENIE_SUPPORT_END]//