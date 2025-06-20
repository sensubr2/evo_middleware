//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  PurchaseCredentialsUpdateEventImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.PurchaseCredentialsUpdateEvent;

public class PurchaseCredentialsUpdateEventImpl implements PurchaseCredentialsUpdateEvent{

    /**
	 * QR code call back status
	 */
	private int ppvType;
	/**
	 * QR code call back status
	 */
	private byte updateStatus;

	PurchaseCredentialsUpdateEventImpl(final byte status, final int ppvType)
	{
		this.updateStatus = status;
        this.ppvType = ppvType;
	}
	public byte getUpdateStatus() {
		return updateStatus;
	}
	
	public int getPpvType(){
		return ppvType;
	}
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//