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
 *  File Name           :  ContentType.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>ContentType</code> interface provide Application of the Content types
 * on which filtering can be applied.
 * 
 * <p>
 * The content could be of following types:
 * <ol>
 * <li>Audio content only.</li>
 * <li>Video content only.</li>
 * <li>All contents.</li>
 * </ol>
 * </p>
 */
public interface ContentType {

	/**
	 * Content type Audio only.
	 */
	public static final int AUDIO_ONLY = 1;

	/**
	 * Content Type Video only.
	 */
	public static final int VIDEO_ONLY = 2;

	/**
	 * Content Type All
	 */
	public static final int ALL = 3;
}
//[FEATURE_GLOBAL_SEARCH_END]//
