/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  PersistentStoreImpl.java
 *  Author              :  raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.core.epg.system.NVRAMImpl;

public abstract class NVRAM {

	private static NVRAM _Instance = null;

	protected NVRAM() {
		/* Default constructor */
	}

	public static NVRAM getInstance() {
		if (_Instance == null) {
			_Instance = (NVRAM) new NVRAMImpl();
		}
		return _Instance;
	}

	public abstract void clearNvram();
}
