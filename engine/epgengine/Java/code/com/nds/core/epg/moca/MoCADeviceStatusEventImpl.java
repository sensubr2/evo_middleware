/*****************************************************************************
 *
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.moca
 *  File Name           :  MoCADeviceStatusEventImpl.java
 *  Author              :  Jai Patel
 *  Originated          :  01/07/2018
 *
 ******************************************************************************/
package com.nds.core.epg.moca;

import com.nds.epg.moca.MoCADeviceStatusEvent;

public class MoCADeviceStatusEventImpl implements MoCADeviceStatusEvent {

	public int handle = 0;
	public int event = 0;


	public MoCADeviceStatusEventImpl(int handle, int event) {
		this.handle = handle;
		this.event = event;
	}

	public int getEvent() {
		return this.event;
	}

	public Object getData() {
		return null;
	}

}
