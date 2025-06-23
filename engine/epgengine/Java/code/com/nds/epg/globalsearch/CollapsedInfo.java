//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  CollapsedInfo.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>CollapsedInfo</code> provides interface to Application for getting the
 * information related to collapsed result set like collapse id and Title of the
 * result which is represented in the collapse list.
 */
public interface CollapsedInfo {

	/**
	 * Method returns the Collapsed Id.
	 *
	 * @return the collapseId, unique collapsed list identifier, for identifying
	 *         the collapsed result set. null, if collapseId is not available.
	 */
	public String getCollapseId();

	/**
	 * Method returns the title of the collapsed group.
	 *
	 * @return the title of the collapsed group
	 */
	public String getCollapsedTitle();
}
//[FEATURE_GLOBAL_SEARCH_END]//
