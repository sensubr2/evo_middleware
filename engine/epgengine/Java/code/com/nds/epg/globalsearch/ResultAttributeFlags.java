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
 *  File Name           :  ResultAttributeFlags.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>ResultAttributeFlags</code> interface provide Application the result
 * attribute flags.
 * 
 */
public interface ResultAttributeFlags {

	/**
	 * Result Attribute Invalid.
	 */
	public final int NONE = 0x00;

	/**
	 * Flag to indicate result is an Order-ahead Pay-Per-View event or asset.
	 */
	public final int OPPV = 0x01;

	/**
	 * Flag to indicate result is an Impulse Pay-Per-View event or asset.
	 */
	public final int IPPV = 0x02;

	/**
	 * Flag to indicate result is a series event or asset.
	 */
	public final int SERIES = 0x04;

	/**
	 * Flag to indicate result is Standard Definition event or asset.
	 */
	public final int SD = 0x08;

	/**
	 * Flag to indicate result is High Definition event or asset.
	 */
	public final int HD = 0x10;

	/**
	 * Flag to indicate result is a 3D event or asset.
	 */
	public final int EVENT_3D = 0x20;

	/**
	 * Flag to indicate result is a XPUSH event.
	 */
	public final int PUSH = 0x40;

	/**
	 * Flag to indicate result is an user recorded event.
	 */
	public final int USER_RECORDED = 0x80;

	/**
	 * Flag to indicate result is a Progressive- Download asset.
	 */
	public final int PDL = 0x100;

	/**
	 * Flag to indicate result is a Clear asset.
	 */
	public final int CLEAR = 0x200;

	/**
	 * Flag to indicate result is a Subscription asset.
	 */
	public final int SUBSCRIPTION = 0x400;

	/**
	 * Flag to indicate result is a Single asset.
	 */
	public final int SINGLE_ASSET = 0x800;

	/**
	 * Flag to indicate result is a Collapsed asset.
	 */
	public final int COLLAPSED_ASSET = 0x1000;

	/**
	 * Flag to indicate result is a Collection asset.
	 */
	public final int COLLECTION_ASSET = 0x2000;

	/**
	 * Flag to indicate result is a Group asset.
	 */
	public final int GROUP_ASSET = 0x4000;

	/**
	 * Flag to indicate result is an asset with a single offer.
	 */
	public final int SINGLE_OFFER = 0x8000;

	/**
	 * Flag to indicate result is a Premium Content asset.
	 */
	public final int PREMIUM_CONTENT = 0x10000;

	/**
	 * Flag to indicate result is a Long tail asset.
	 */
	public final int LONG_TAIL = 0x20000;

	/**
	 * Flag to indicate result is an adult event or asset.
	 */
	public final int EVENT_IS_ADULT = 0x40000;
}
//[FEATURE_GLOBAL_SEARCH_END]//
