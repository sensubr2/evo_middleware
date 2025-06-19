//[FEATURE_GLOBAL_SEARCH_START]//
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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ContentOriginFilterImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.core.content.ContentOriginType;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.SourceType;

public class ContentOriginFilterImpl extends ContentOriginFilter {

	private int[] originTypes;
	private int source;

	protected ContentOriginFilterImpl() {
		source = 0;
		originTypes = null;
	}

	public ContentOriginFilterImpl(final int sourceType) {
		if ((sourceType != SourceType.BROADCAST) &&
				(sourceType != SourceType.RECORDED) &&
				(sourceType != SourceType.VOD) &&
				(sourceType != SourceType.PDL) &&
				(sourceType != SourceType.RESTART_TV) &&
				(sourceType != SourceType.CATCHUP_TV) &&
				(sourceType != SourceType.DLNA)) {
			throw new IllegalArgumentException();
		}
		
		source = sourceType;
		originTypes = null;
	}

	public ContentOriginFilterImpl(
			final ContentOriginFilterImpl contentOriginfilter) {
		source = ((ContentOriginFilterImpl) contentOriginfilter).source;
		this.originTypes = new int[contentOriginfilter.originTypes.length];
		System.arraycopy(contentOriginfilter.originTypes, 0, this.originTypes,
				0, contentOriginfilter.originTypes.length);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.Source#setOrigin(int[])
	 */
	public void setOrigin(final int[] origin) {
		if ((origin == null) || (origin.length == 0)) {
			throw new IllegalArgumentException();
		}
		
		for (int count = 0; count < origin.length; count++) {
			if ((origin[count] != ContentOriginType.LOCAL) &&
					(origin[count] != ContentOriginType.HOME_NETWORK) &&
					(origin[count] != ContentOriginType.REMOTE_NETWORK)) {
				throw new IllegalArgumentException();
			}
		}
		this.originTypes = origin;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.Source#getSource()
	 */
	public int getSourceType() {
		return this.source;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.Source#getOrigin()
	 */
	public int[] getOrigin() {
		return this.originTypes;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
