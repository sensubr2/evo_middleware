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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  PPBConfigImpl.java    								*
 *  Author              :  Latish G		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_IP_PDL_START]//

package com.nds.core.epg.stream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PPBConfig;

/**
 * Implementation of the PPBConfig interface
 */
public class PPBConfigImpl extends PPBConfig {

	int mode;

	int offset;

	/* KirtiK: PDL changes */
	public PPBConfigImpl(final int mode) throws InvalidParameterException {
		if ((mode != PLAYBACK_POSSIBLE_MODE_USE_DEFAULT_PARAMS)
				&& (mode != PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET1)
				&& (mode != PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET2)) {
			throw new InvalidParameterException(0, "Invalid PPB Mode");
		}

		this.mode = mode;
	}

	/* KirtiK: PDL changes - END */

	public PPBConfigImpl(final int mode, final int offset) {
		this.mode = mode;
		this.offset = offset;
	}

	public int getPPBMode() {
		return mode;
	}

	public void setPPBMode(final int mode) throws InvalidParameterException {
		if ((mode != PLAYBACK_POSSIBLE_MODE_USE_DEFAULT_PARAMS)
				&& (mode != PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET1)
				&& (mode != PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET2)) {
			throw new InvalidParameterException(0, "Invalid PPB Mode");
		}
		this.mode = mode;
	}

	public int getOffset() {
		return offset;
	}

	public void setOffset(final int offset) {
		this.offset = offset;
	}
}
//[FEATURE_IP_PDL_END]//
