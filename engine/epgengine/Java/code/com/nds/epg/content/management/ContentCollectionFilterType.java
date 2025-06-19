/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollectionFilterType.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

/**
 * Interface provides the filter types for querying the
 * {@link ContentCollection} objects.
 */
public interface ContentCollectionFilterType {
	/**
	 * constant indicates no filter is to be applied
	 */
	public static final int FILTER_NONE = 0;
	/**
	 * default filter for querying list of content collection. For
	 * {@link Folder} object, this will return all except those that are marked
	 * for deletion.
	 */
	public static final int FILTER_DEFAULT = 1;
	/**
	 * Filter for the Folders which have auto grouping enabled.
	 */
	public static final int FILTER_TYPE_AUTO_GROUP_ENABLED = 2;

}
