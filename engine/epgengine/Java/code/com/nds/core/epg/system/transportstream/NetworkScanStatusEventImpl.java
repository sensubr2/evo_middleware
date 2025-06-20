/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name            :  EPGEngine                                        *
 *  Task/Module Name        :  com.nds.core.epg.system.transportstream          *
 *  File Name               :  NetworkScanStatusEventImpl.java                  *
 *  Author                  :  Ravichandranr                                    *
 *  Originated              :                                                   *                                                                            
 *  Description             :  Interface that provides Scan result information  *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:       $$Author:        $$Date:       $                           *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.Locator;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.SignalInformationEvent;

public class NetworkScanStatusEventImpl implements NetworkScanStatusEvent {
	SignalInformationEvent curTsSignalInfo;
	DeliveryDescriptor curDelDescriptor;
	Locator loc;
	int status;
	int nwType;
	int totalTs;
	int curTsIndex;
	int curTsLockStatus;
	
	NetworkScanStatusEventImpl(final Locator loc, final int status, final int nwType, final int totalTs,
			final int curTsIndex) {
		this.loc = loc;
		this.status = status;
		this.nwType = nwType;
		this.totalTs = totalTs;
		this.curTsIndex = curTsIndex;
	}
	
	NetworkScanStatusEventImpl(final Locator loc, final int status, final int nwType, final int totalTs,
			final int curTsIndex, final int curTsLockStatus, final SignalInformationEvent curTsSignalInfo,
			final DeliveryDescriptor curDelDescriptor) {
		this(loc, status, nwType, totalTs, curTsIndex);
		this.curTsLockStatus = curTsLockStatus;
		this.curTsSignalInfo = curTsSignalInfo;
		this.curDelDescriptor = curDelDescriptor;
	}

	public int getCurrentTSScanIndex() {
		return curTsIndex;
	}

	public Locator getLocator() {
		return loc;
	}

	public int getNetworkType() {
		return nwType;
	}

	public int getScanStatus() {
		return status;
	}

	public int getTotalTSToScan() {
		return totalTs;
	}

	public int getCurrentTSLockStatus() {
		return curTsLockStatus;
	}

	public SignalInformationEvent getCurrentTSSignalInformationEvent() {
		return curTsSignalInfo;
	}

	public DeliveryDescriptor getCurrentDelDescriptor() {
		return curDelDescriptor;
	}
	
}
