/* ******************************************************************************
 *           Copyright (c) 2006       : CISCO - News Digital Systems            *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  SideloadInfoImpl.java                                *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to return the transcode event info         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

//[FEATURE_SYNC_AND_GO_START]//
package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.SideloadInfo;
import com.nds.epg.appbase.Locator;

public class SideloadInfoImpl implements SideloadInfo {

	private XTVEventLocatorImpl evtLoc;

	/* Indicates current transcode state of 
	 * the event
	 */
	private int transcodeState;

	/* Indicates current transfer state of
	 * the event
	 */
	private int transferState;

	public SideloadInfoImpl() {
		this.evtLoc = new XTVEventLocatorImpl();
		transcodeState = 0;
		transferState = 0;
	}

	public Locator getLocator() {
		return this.evtLoc;
	}

	public int getTranscodeState() {
		return this.transcodeState;
	}

	public int getTransferState() {
		return this.transferState;
	}
}
//[FEATURE_SYNC_AND_GO_END]//