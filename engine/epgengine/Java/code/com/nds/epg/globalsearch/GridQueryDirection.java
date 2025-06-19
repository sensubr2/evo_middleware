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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GridQueryDirection.java
 *  Author              :  Maudhuri Gautam
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>GridDirection</code> interface provides the Grid direction values in which the
 * search can be performed.
 * </p>
 *
 */
public interface GridQueryDirection {

	/**
	 * If this option is selected, then the search will take place for forward
	 * grid events.
	 */
	public static final int GRID_QUERY_DIRECTION_FORWARD = 0x00000001;

	/**
	 * If this option is selected, then the search will take place for reverse
	 * grid events.
	 */
	public static final int GRID_QUERY_DIRECTION_REVERSE = 0x00000002;		
}
//[FEATURE_GLOBAL_SEARCH_END]//
