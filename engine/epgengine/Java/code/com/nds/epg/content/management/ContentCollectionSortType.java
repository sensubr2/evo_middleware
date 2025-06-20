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
 *  File Name           :  ContentCollectionSortType.java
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
 * Interface provides the sort types for listing the {@link ContentCollection}
 * objects.
 */
public interface ContentCollectionSortType {
	/**
	 * Indicates no specific sort option is set for getting the list of
	 * collection.
	 */
	public static final int SORT_TYPE_NONE = 0;
	/**
	 * Sort Option for a content collection based on the creation date.
	 */
	public static final int SORT_TYPE_CREATION_DATE = 1;

	/**
	 * Sort option for a content collection based on the name.
	 */
	public static final int SORT_TYPE_NAME = 2;

}
