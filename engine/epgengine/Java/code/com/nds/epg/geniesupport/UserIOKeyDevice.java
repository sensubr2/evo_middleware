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
 *  File Name           :  UserIOKeyDevice.java
 *  Author              :  Basawaraj P
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.geniesupport;

public class UserIOKeyDevice extends DeviceInfo{

	/* IR(remote) key type */
	public static final int KEY_TYPE_IR = 0;

	/* FP(front panel) key type */
	public static final int KEY_TYPE_FP = 1;
	
	private int keyValue;

	private int keyType;

	public void setKeyValue(int keyValue) {

		this.keyValue = keyValue;
	}

	public void setKeyType(int keyType) {

		this.keyType = keyType;
	}

}
//[FEATURE_GENIE_SUPPORT_END]//


