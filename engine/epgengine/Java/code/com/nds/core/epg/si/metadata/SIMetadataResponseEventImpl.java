/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.si.metadata
 *  File Name           :  SIMetadataResponseEventImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si.metadata;

import com.nds.epg.si.metadata.SIMetadataList;
import com.nds.epg.si.metadata.SIMetadataRequest;
import com.nds.epg.si.metadata.SIMetadataResponseEvent;

public class SIMetadataResponseEventImpl implements SIMetadataResponseEvent {

	private SIMetadataRequest reqObj;

	private SIMetadataList dataList;

	private int status;

	protected SIMetadataResponseEventImpl(final SIMetadataRequest reqObj,
			final int status, final SIMetadataList dataList) {
		this.status = status;
		this.reqObj = reqObj;
		this.dataList = dataList;
	}

	public SIMetadataRequest getRequest() {
		return this.reqObj;
	}

	public SIMetadataList getSIMetadataList() {
		return this.dataList;
	}

	public int getRequestStatus() {
		return this.status;
	}
}
