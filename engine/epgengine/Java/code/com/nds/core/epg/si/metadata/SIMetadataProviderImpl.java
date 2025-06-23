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
 *  File Name           :  SIMetadataProviderImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.si.metadata;

import java.util.Hashtable;
import com.nds.epg.si.metadata.SIMetadataProvider;
import com.nds.epg.si.metadata.SIMetadataRequest;

public class SIMetadataProviderImpl implements SIMetadataProvider {

	public static final long INVALID_HANDLE = 0xFFFFFFFF;

	public SIMetadataRequest createSIMetadataRequest(final int reqType,
			final Hashtable reqFilter, final int[] property)
			throws IllegalArgumentException {
		if ((reqFilter == null) || (property == null)) {
			throw new IllegalArgumentException();
		}

		if ((reqType != SIMetadataProvider.SI_METADATA_REQUEST_TYPE_EVENT)
				|| (property.length == 0)) {
			throw new IllegalArgumentException();
		}
		return new SIMetadataRequestImpl(reqType, reqFilter, property);
	}
}
