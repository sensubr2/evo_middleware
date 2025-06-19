/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod2.CableAsset class
 *  File Name           :  CableAsset.java
 *  Author              :  Senapathy T
 *  Originated          :  Senapahty T,  Nov 5, 2007
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.vod;


/**
 * This class is used to hold the session related parameter that are specific to
 * IP scenario.
 */
public class IPSessionParam extends SessionParameters {

	public IPSessionParam() {

		/*
		 * call the base class constructor to check whether the Feature VOD is
		 * supported or not. Base class throws FeatureNotSupportedException
		 */
		super();

		/*
		 * If the default value is not overridden by EPG Engine wont set the
		 * group id with core.
		 */
		this.groupID = -1;
	}
}
