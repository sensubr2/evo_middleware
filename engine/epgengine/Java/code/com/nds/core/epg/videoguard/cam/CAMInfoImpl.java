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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.cam									*
 *  File Name           :  CAMInfoImpl.java     								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  CAM related Info					          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Dec 15 2006 15:47:46  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_CAM_START]//

package com.nds.core.epg.videoguard.cam;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.cam.CAMException;
import com.nds.epg.videoguard.cam.CAMInfo;

public class CAMInfoImpl implements CAMInfo {

	// The description of CAM
	private String description;

	/* CAM identifier */
	private int id;

	/* CAM status: CAM_INSERTED, CAM_REMOVED or CAM_INITIALISING */
	private int status;

	// Determines whether the CAM is enabled or not
	private int enabledFlag;

	// Determines whether CAM is NDS CAM or not
	private int ndsCamFlag;

	public CAMInfoImpl(int CAMId) throws InvalidParameterException,
			CAMException {
		if (CAMId < 0) {
			throw new InvalidParameterException(0);
		}
		id = CAMId;
		if (natGetCAMInfo(this) != JNI.OK) {
			throw new CAMException(CAMException.CAM_INFO_NOT_AVAILABLE);
		}
	}

	public String getDescription() {
		return description;
	}

	public int getID() {
		return id;
	}

	public int getStatus() {
		return status;
	}

	public boolean isEnabled() {
		if (enabledFlag != JNI.FALSE) {
			return true;
		}
		return false;
	}

	public boolean isNDSCAM() {
		if (ndsCamFlag != JNI.FALSE) {
			return true;
		}
		return false;
	}

	private static native int natGetCAMInfo(CAMInfoImpl camInfo);

}
//[FEATURE_CAM_END]//
