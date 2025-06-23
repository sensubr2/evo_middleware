/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  CollapsedInfoImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.CollapsedInfo;

/**
 * <code>CollapsedInfo</code> provides interface to Application for getting
 * the information related to collapse like collapse id and Title of the
 * programme which is represented in the collapse list.
 */
public class CollapsedInfoImpl implements CollapsedInfo {

	/*
	 * Collapse title.
	 */
	private String collapsedTitle;

	/*
	 * Collapse id. Unique id to represent the collapse list.
	 */
	private String collapseId;

	/*
	 * Protected constructor to ensure Application cannot instantiate the object
	 * of <code>CollapsedInfo</code>.
	 */
	protected CollapsedInfoImpl() {
		collapseId = null;
		collapsedTitle = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.content.CollapsedInfo#getCollapseId()
	 */
	public String getCollapseId() {
		return this.collapseId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.content.CollapsedInfo#getCollapsedTitle()
	 */
	public String getCollapsedTitle() {
		return this.collapsedTitle;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	public boolean equals(final Object obj) {
		boolean equal = false;

		if ((obj != null) && (obj instanceof CollapsedInfoImpl)) {
			final String tempCollapseId = ((CollapsedInfoImpl) obj).getCollapseId();
			if (!isEmptyString(collapseId) && !isEmptyString(tempCollapseId)) {
				equal = collapseId.trim().equals(tempCollapseId.trim());
			}
		}
		return equal;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#hashCode()
	 */
	public int hashCode() {
		return this.collapseId.trim().hashCode();

	}

	private boolean isEmptyString(final String str) {
		return ((null == str) || ("".equals(str.trim())));
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
