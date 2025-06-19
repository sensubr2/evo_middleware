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
 *  File Name           :  SourceType.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>SourceType</code> interface provides the source values in which the
 * search can be performed.
 * </p>
 *
 */
public interface SourceType {

	/**
	 * If this option is selected, then the search will take place in all
	 * possible sources available which could include VOD, PDL, SI, Recordings
	 * etc.
	 */
	public static final int ALL = 0xfffffff;

	/**
	 * If this option is selected, then the search will take place for only
	 * Broadcasted events.
	 */
	public static final int BROADCAST = 0x00000001;

	/**
	 * If this option is selected, then the search will take place for only
	 * recorded/downloaded events.
	 */
	public static final int RECORDED = 0x00000002;

	/**
	 * If this option is selected, then the search will take place on VOD
	 * catalogue only.
	 */
	public static final int VOD = 0x00000004;

	/**
	 * If this option is selected, then the search will take place on PDL
	 * catalogue only.
	 */
	public static final int PDL = 0x00000008;

	/**
	 * If this option is selected, then the search will take place on Restart TV
	 * catalogue only.
	 */
	public static final int RESTART_TV = 0x00000010;

	/**
	 * If this option is selected, then the search will take place on Catchup TV
	 * catalogue only.
	 */
	public static final int CATCHUP_TV = 0x00000020;

	/**
	 * If this option is selected, then the search will take place on DLNA
	 * assets only.
	 */
	public static final int DLNA = 0x00000040;

	//public static final int VOD_LIBRARY = 0x00000080; Not required for evolution.

	/**
	 * If this option is selected, then the search will take place on GROUP
	 * content only.
	 */
	//public static final int GROUP = 0x000000100; Not required for EVOLUTION.

	/**
	 * If this option is selected, then the search will take place on Purchased
	 * HEP assets assets only.
	 */
	public static final int PURCHASE_HISTORY = 0x000000200;
}
//[FEATURE_GLOBAL_SEARCH_END]//
