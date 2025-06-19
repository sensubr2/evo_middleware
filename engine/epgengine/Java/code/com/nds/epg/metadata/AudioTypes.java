//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  AudioTypes.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>AudioTypes</code> provides interface to application for getting the
 * different audio types.
 * 
 * <p>
 * Audio types can be get as part of {@link BaseContent#getAudioType()}
 * </p>
 */
public interface AudioTypes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate that there is no audio associated with this content.
	 */
	public static final int NO_SOUND = 0x01;

	/**
	 * Constant to indicate that there is mono audio track associated with this
	 * content.
	 */
	public static final int MONO = 0x02;

	/**
	 * Constant to indicate that there is stereo audio track associated with
	 * this content.
	 */
	public static final int STEREO = 0x04;

	/**
	 * Constant to indicate that there is suround audio track associated with
	 * this content.
	 */
	public static final int SURROUND = 0x08;

	/**
	 * Constant to indicate that there is dolby digital audio track associated
	 * with this content.
	 */
	public static final int DOLBY_DIGITAL = 0x10;

	/**
	 * Constant to indicate that there is dolby prologic audio track associated
	 * with this content.
	 */
	public static final int DOLBY_PROLOGIC = 0x20;

	/**
	 * Constant to indicate that there is movie theatre audio track associated
	 * with this content.
	 */
	public static final int MOVIE_THEATRE = 0x40;

	/**
	 * Constant to indicate that there is dolby digital plus audio track associated
	 * with this content.
	 */
	public static final int DOLBY_DIGITAL_PLUS = 0x80;
}
//[FEATURE_RICH_METADATA_END]//
