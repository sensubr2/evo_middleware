/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  PortImpl.Java
 *  Author              :  Sachin Rakshe
 *  Originated          :
 *  Description         :  
 ******************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.system.Port;


public class PortImpl implements Port {

	private byte portType;
	
	public PortImpl() {
		this.portType = -1;
	}
	
	public PortImpl(final byte portType) {
		this.portType = portType;
	}

	public byte getPortType() {
		return this.portType;
	}

}
