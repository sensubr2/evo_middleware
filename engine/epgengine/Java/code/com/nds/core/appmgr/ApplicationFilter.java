/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                          	*
 *  Task/Module Name    :  code.com.nds.core.appmgr								*
 *  File Name           :  ApplicationFilter.java              					*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Different application Filters	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.appmgr;

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>ApplicationFilter</code> provides an interface for the Applications
 * to be set while retrieving the Applications List.
 *
 */
public class ApplicationFilter {

//[FEATURE_OVERLAY_APP_START]//
	/**
	 * Application filter mask.
	 */
	private int applicationFilterMask;

	/**
	 * Application state.
	 */
	private int state;

	/**
	 * Application type
	 */
	private int type;

	/**
	 * Application mode
	 */
	private int mode;
//[FEATURE_OVERLAY_APP_END]//

	/**
	 * Application state mask.
	 *
	 * Application mast which represents state
	 */
	public static final int APP_FILTER_MASK_APP_STATE = 0x01;

	/**
	 * Application type mask.
	 *
	 * Application mast which represents the type of application loading
	 */
	public static final int APP_FILTER_MASK_APP_TYPE = 0x02;

	/**
	 * Application mode mask.
	 *
	 * Application mast which represents the application excution mode
	 */
	public static final int APP_FILTER_MASK_APP_MODE = 0x04;

	/**
	 * Application state loading mask.
	 *
	 * Application has requested to start and in prcoess of loading.
	 */
	public static final int APP_STATE_LOADING_MASK = 0x01;

	/**
	 * Application state active focussed mask.
	 *
	 * Application is Active, Visible & in Focus.
	 */
	public static final int APP_STATE_FOCUSSED_MASK = 0x02;

	/**
	 * Application state active unfocussed mask.
	 *
	 * Application is Active, Visible & Not in Focus.
	 */
	public static final int APP_STATE_UNFOCUSSED_MASK = 0x04;

	/**
	 * Application state pasued mask.
	 *
	 * Application is Not active, Visible & Not in focus.
	 */
	public static final int APP_STATE_PAUSED_MASK = 0x08;

	/**
	 * Application state hidden/Minimized mask.
	 *
	 * Application is Active, Not visible & Not in Focus.
	 */
	public static final int APP_STATE_HIDDEN_MASK = 0x10;

	/**
	 * Application type Event bound mask
	 */
	public static final int APP_TYPE_EVENT_BOUND_MASK = 0x01;

	/**
	 * Application type servcie bound mask
	 */
	public static final int APP_TYPE_SERVICE_BOUND_MASK = 0x02;

	/**
	 * Service unbound application type mask
	 */
	public static final int APP_TYPE_SERVICE_UNBOUND_MASK = 0x04;

	/**
	 * An StandAlone default/Master application execution mode mask
	 */
	public static final int APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK = 0x01;

	/**
	 * An Overlay Application execution mode mask
	 */
	public static final int APP_EXECUTION_MODE_OVERLAY_MASK = 0x02;

	/**
	 * An StandAlone application execution mode mask
	 */
	public static final int APP_EXECUTION_MODE_STANDALONE_MASK = 0x04;

	/**
	 * An application running in the share OSD execution mode mask
	 */
	public static final int APP_EXECUTION_MODE_SHARE_OSD_MASK = 0x08;

	/**
	 * Method returns the instance of Application Filter with default value.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public ApplicationFilter() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.state = 0;
			this.type = 0;
			this.mode = 0;
			this.applicationFilterMask = 0;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Sets the state of the application in the filter.
	 * <li> This method can be used in conjuction with any other set methods of
	 * this class</li>
	 *
	 * @param state
	 *            Application state mask values. ({@link ApplicationFilter#APP_STATE_LOADING_MASK}/
	 *            {@link ApplicationFilter#APP_STATE_FOCUSSED_MASK}/
	 *            {@link ApplicationFilter#APP_STATE_UNFOCUSSED_MASK}/
	 *            {@link ApplicationFilter#APP_STATE_PAUSED_MASK}/
	 *            {@link ApplicationFilter#APP_STATE_HIDDEN_MASK} /
	 *            {@link ApplicationFilter#APP_STATE_ALL_MASK})
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void setState(int state) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (state < 0) {
				throw new IllegalArgumentException("Invalid application state mask");
			}
			this.state |= state;
			this.applicationFilterMask |= APP_FILTER_MASK_APP_STATE;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the state of the application which is set in the filter.
	 *
	 * @return int - Application state mask set from
	 *         {@link ApplicationFilter#setType}
	 *
	 * @see ApplicationFilter#APP_STATE_LOADING_MASK
	 * @see ApplicationFilter#APP_STATE_FOCUSSED_MASK
	 * @see ApplicationFilter#APP_STATE_UNFOCUSSED_MASK
	 * @see ApplicationFilter#APP_STATE_PAUSED_MASK
	 * @see ApplicationFilter#APP_STATE_HIDDEN_MASK
	 * @see ApplicationFilter#APP_STATE_ALL_MASK
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getState() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.state;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Sets the type of the application in the filter.
	 * <li> This method can be used in conjuction with any other set methods of
	 * this class</li>
	 *
	 * @param appTypeMask
	 *            Application type mask values. ({@link ApplicationFilter#APP_TYPE_EVENT_BOUND_MASK}/
	 *            {@link ApplicationFilter#APP_TYPE_SERVICE_BOUND_MASK}/
	 *            {@link ApplicationFilter#APP_TYPE_SERVICE_UNBOUND_MASK})
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void setType(int appTypeMask) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (appTypeMask < 0) {
				throw new IllegalArgumentException("Invalid application type mask");
			}
			this.type |= appTypeMask;
			this.applicationFilterMask |= APP_FILTER_MASK_APP_TYPE;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the type of the application which is set in the filter.
	 *
	 * @return int Application type mask value
	 *
	 * @see ApplicationFilter#APP_TYPE_EVENT_BOUND_MASK
	 * @see ApplicationFilter#APP_TYPE_SERVICE_BOUND_MASK
	 * @see ApplicationFilter#APP_TYPE_SERVICE_UNBOUND_MASK
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getType() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.type;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Sets the execution mode of the application.
	 * <li> This method can be used in conjuction with any other set methods of
	 * this class</li>
	 *
	 * @param appModeMask
	 *            Application execution mode mask values. ({@link ApplicationFilter#APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK}/
	 *            {@link ApplicationFilter#APP_EXECUTION_MODE_OVERLAY_MASK}/
	 *            {@link ApplicationFilter#APP_EXECUTION_MODE_STANDALONE_MASK}/
	 *            {@link ApplicationFilter#APP_EXECUTION_MODE_SHARE_OSD_MASK})
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void setMode(int appModeMask) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (appModeMask < 0) {
				throw new IllegalArgumentException("Invalid application mode mask");
			}
			this.mode |= appModeMask;
			this.applicationFilterMask |= APP_FILTER_MASK_APP_MODE;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the execution mode mask of the application which is set in the
	 * filter.
	 *
	 * @return int Application mode mask value
	 *
	 * @see ApplicationFilter#APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK
	 * @see ApplicationFilter#APP_EXECUTION_MODE_OVERLAY_MASK
	 * @see ApplicationFilter#APP_EXECUTION_MODE_STANDALONE_MASK
	 * @see ApplicationFilter#APP_EXECUTION_MODE_SHARE_OSD_MASK
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getMode() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.mode;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}
}