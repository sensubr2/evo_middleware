//[FEATURE_DUPM_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfilePropertyFilterTypes.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Interface to deal with User Profile Manager property
 *                         filter types.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfilePropertyFilterTypes</code> provides different filter types
 * to application for requesting the property data.
 */
public interface UserProfilePropertyFilterTypes {

	/**
	 * Constant to indicate that the filter type is locator.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Locator} object as the corresponding value for it.
	 * </p>
	 */
	public static final int LOCATOR = 1;

	/**
	 * Constant to indicate that the filter type is profile id.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific profile.
	 * </p>
	 */
	public static final int PROFILE_ID = 2;

	/**
	 * Constant to indicate that the filter type is panel id.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific panel.
	 * </p>
	 */
	public static final int PANEL_ID = 3;

	/**
	 * Constant to indicate that the filter type is content locator id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific panel.
	 * </p>
	 */
	public static final int CONTENT_LOCATOR_ID = 4;
	/**
	 * Constant to indicate that the filter type is STAR RATING RANKING.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific filter.
	 * </p>
	 */
	public static final int STAR_RATING_RANKING = 5;

	/**
	 * Constant to indicate that the filter type is LIKE or DISLIKE.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific filter.
	 * </p>
	 */
	public static final int LIKE_OR_DISLIKE = 6;

}
//[FEATURE_DUPM_SUPPORT_END]//
