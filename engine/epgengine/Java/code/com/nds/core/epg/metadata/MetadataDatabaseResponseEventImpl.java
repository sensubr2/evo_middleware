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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataDatabaseResponseEventImpl.java
 *  Author              :  Sunil Kumar R
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.MetadataDatabaseResponseEvent;


public class MetadataDatabaseResponseEventImpl implements
		MetadataDatabaseResponseEvent {

	private int loadStatus;
	private int failureReason;
	private int failureCode;
	
	protected MetadataDatabaseResponseEventImpl(final int loadStatus, final int failureReason, final int failureCode){
		this.loadStatus = loadStatus;
		this.failureReason = failureReason;
		this.failureCode = failureCode;
	}
	
	/* (non-Javadoc)
	 * @see com.nds.epg.metadata.MetadataDatabaseResponseEvent#getLoadStatus()
	 */
	public int getLoadStatus() {
		return this.loadStatus;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.metadata.MetadataDatabaseResponseEvent#getFailureReason()
	 */
	public int getFailureReason() {
		return this.failureReason;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.metadata.MetadataDatabaseResponseEvent#getFailureCode()
	 */
	public int getFailureCode() {
		return this.failureCode;
	}
	
}
