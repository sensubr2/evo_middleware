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
 *  File Name           :  SearchCriteriaFlags.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.core.content.ContentSourceType;

/**
 * <p>
 * <code>SearchCriteriaFlags</code> interface lists out the event filtering
 * criteria flags for finer level of filtering.
 * </p>
 * 
 */
public interface SearchCriteriaFlags {
	
	/**
	 * Criteria flags NONE.
	 */
	public final int FLAG_NONE = 0x0000;

	/**
	 * Flag to filter Standard Definition events or assets.
	 */
	public final int FLAG_SD_EVENT = 0x00001;

	/**
	 * Flag to filter High Definition events or assets.
	 */
	public final int FLAG_HD_EVENT = 0x00002;

	/**
	 * Flag to filter 3-D Assets/Events.
	 */
	public final int FLAG_3D_CONTENT = 0x00004;

	/**
	 * Flag to filter Impulse Pay-Per-View events or assets.
	 */
	public final int FLAG_IPPV = 0x00008;

	/**
	 * Flag to filter Order ahead Pay-Per-View events or assets.
	 */
	public final int FLAG_OPPV = 0x00010;

	/**
	 * Flag to filter clear events or assets.
	 */
	public final int FLAG_CLEAR = 0x00020;

	/**
	 * Flag to filter scrambled events or assets.
	 */
	public final int FLAG_SCRAMBLED = 0x00040;

	/**
	 * Flag to filter subscription based assets.
	 */
	public final int FLAG_SUBSCRIPTION = 0x00080;

	/**
	 * Flag to filter XPUSH events.
	 */
	public final int FLAG_PUSH = 0x00100;

	/**
	 * Flag to filter Progressive-Download assets.
	 */
	public final int FLAG_PDL = 0x00200;

	/**
	 * Flag to filter user recorded events.
	 */
	public final int FLAG_RECORDED = 0x00400;

	/**
	 * Flag to filter series events or assets.
	 */
	public final int FLAG_SERIES_EVENT = 0x00800;

	/**
	 * Flag to filter subtitled events or assets.
	 */
	public final int FLAG_SUBTITLED_EVENT = 0x01000;

	/**
	 * Flag to filter Close captioned events.
	 */
	public final int FLAG_CLOSE_CAPTIONED_EVENT = 0x02000;

	/**
	 * Flag to filter Assets with metadata only.
	 */
	public final int FLAG_METADATA_ASSETS_ONLY = 0x04000;

	//GSA has exposed GSA_SEARCH_CRITERIA_FLAG_WATCHED = 0x08000 which is
	//not EVOLUTION requirement it is specifically for FUSION. 
	//Hence not exposed to EPG.
	
	/**
	 * Flag to filter adult content.
	 *
	 * <p>
	 * If application want the adult content to be displayed as part of search
	 * results, then application need to set this flag. If not set, then adult
	 * content will not be displayed by default.
	 * </p>
	 */
	public final int FLAG_ADULT_CONTENT = 0x10000;

	// GSA has exposed GSA_SEARCH_CRITERIA_FLAG_ONE_OFF_CONTENT = 0x20000U which
	// is
	//not EVOLUTION requirement it is specifically for FUSION. 
	//Hence not exposed to EPG.
	
	/**
	 * Flag to filter content with stereo audio format.
	 */
	public final int FLAG_AUDIO_FORMAT_STEREO = 0x40000;

	/**
	 * Flag to filter content with multi-channel audio format.
	 */
	public final int FLAG_AUDIO_FORMAT_MULTI_CHANNEL = 0x80000;

	/**
	 * Flag to filter paid content.
	 */
	public final int FLAG_PAID_CONTENT = 0x100000;

	/**
	 * Flag to filter Catchup Tv content.<br>
	 * This flag is applicable for source type
	 * {@link ContentSourceType#TYPE_VOD} only.
	 */
	public final int FLAG_CATCHUP_TV_CONTENT = 0x200000;
	
	/**
	 * Flag to filter the content purchased through Head End Purchase (HEP).
	 */
	public final int FLAG_DOMAIN_PURCHASE = 0x400000;

	/**
	 * Flag to filter Restart Tv content.<br>
	 * This flag is applicable for source type
	 * {@link ContentSourceType#TYPE_VOD} only.
	 */
	public final int FLAG_RESTART_TV_CONTENT = 0x800000;
	
	/**
	 * Flag to filter catchup available tv content. This flag is applicable for
	 * source type {@link ContentSourceType#TYPE_BROADCAST} only.
	 */
	public final int FLAG_CATCHUP_AVAILABLE_TV_CONTENT = 0x1000000;
	
	/**
	 * Flag to filter 4k UHD events or assets. 
	 */
	public final int FLAG_UHD_4K_EVENT = 0x2000000;
	
	/**
	 * Flag to filter Non-Catchup Tv content.<br>
	 * This flag is applicable for source type
	 * {@link ContentSourceType#TYPE_VOD} only.
	 */
	public final int FLAG_NON_CATCHUP_TV_CONTENT = 0x4000000;

	/**
	 * Flag to filter Non-Restart Tv content.<br>
	 * This flag is applicable for source type
	 * {@link ContentSourceType#TYPE_VOD} only.
	 */
	public final int FLAG_NON_RESTART_TV_CONTENT = 0x8000000;

	/**
	 * Flag to filter UHD HDR10 events or assets.
	 */
	public final int FLAG_UHD_HDR10_EVENT = 0x10000000;

	/**
	 * Flag to filter UHD HDR10 PLUS events or assets.
	 */
	public final int FLAG_UHD_HDR10_PLUS_EVENT = 0x20000000;

	/**
	 * Flag to filter UHD HLG events or assets.
	 */
	public final int FLAG_UHD_HLG_EVENT = 0x40000000;
}
//[FEATURE_GLOBAL_SEARCH_END]//
