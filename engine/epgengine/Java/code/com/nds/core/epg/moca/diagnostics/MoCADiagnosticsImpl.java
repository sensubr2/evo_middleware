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
 *  File Name           :  MoCASettingsImpl.java
 *  Author              :  Madesh
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.moca.diagnostics;

import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.moca.diagnostics.MoCADeviceInfo;
import com.nds.epg.moca.diagnostics.MoCADiagnostics;
import com.nds.epg.moca.diagnostics.MoCAInterfaceInfo;
import com.nds.epg.moca.diagnostics.MoCANetworkInfo;

public class MoCADiagnosticsImpl implements MoCADiagnostics {

	public MoCANetworkInfo getNetworkInfo() throws DiagnosticsException {
		return new MoCANetworkInfoImpl();
	}

	public MoCAInterfaceInfo getInterfaceInfo() throws DiagnosticsException {
		return new MoCAInterfaceInfoImpl();
	}

	public MoCADeviceInfo getDeviceInfo() throws DiagnosticsException {
		return new MoCADeviceInfoImpl();
	}
}