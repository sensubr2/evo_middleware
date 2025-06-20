/* ***************************************************************************
    Copyright (c) Synamedia Limited 2019

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.xtvsi
 *  File Name           :  CancelOptionImpl.java
 *  Author              :  Deepika Kini
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVManager;

public class CancelOptionImpl implements CancelOption {
	private int deleteType;

	private int preference;

	private int targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;

	private boolean isExplicit;

	CancelOptionImpl() {
		this.deleteType = 0;
		this.isExplicit = false;
		this.preference = DELETION_PREF_TYPE_SIGNUP;
		this.targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;
	}

	CancelOptionImpl(final int deleteType, final int preference,
			final boolean isExplicit) {
		this.deleteType = deleteType;
		this.isExplicit = isExplicit;
		this.preference = preference;
		this.targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#setDeleteType()
	 */
	public void setDeleteType(final int deleteType) {

		if ((deleteType < DELETE)
				|| (deleteType > ARCHIVE_STREAM_CONTENT)) {
			throw new IllegalArgumentException();
		}

		this.deleteType = deleteType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#getDeleteType()
	 */
	public int getDeleteType() {

		return this.deleteType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#setDeletionPreference()
	 */
	public void setDeletionPreference(final int preference) {

		if ((preference < DELETION_PREF_TYPE_SERIES)
				|| (preference > DELETION_PREF_TYPE_PDL_GROUP)) {
			throw new IllegalArgumentException();
		}
		this.preference = preference;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#getDeletionPreference()
	 */
	public int getDeletionPreference() {
		return this.preference;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#includeExplicitBooking()
	 */
	public void includeExplicitBooking(final boolean isExplicit) {
		this.isExplicit = isExplicit;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.xtvsi.CancelOption#getIncludeExplicitBooking()
	 */
	public boolean getExplicitBookingOption() {
		return this.isExplicit;
	}
	
	public int getTargetType() {
		return this.targetType;
	}

	public void setTargetType(int targetType) {
		if ((targetType < XTVManager.TARGET_TYPE_LOCAL_PVR) || (targetType > XTVManager.TARGET_TYPE_HOME_NETWORK_PVR)) {
			throw new IllegalArgumentException();
		}
		this.targetType = targetType;
	}
}
