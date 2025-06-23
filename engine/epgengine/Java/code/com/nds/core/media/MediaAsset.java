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
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.media
 *  File Name           :  MediaAsset.java
 *  Author              :  Supreet Kaur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   supkaur  $$Date: $
 *
 ******************************************************************************/
package com.nds.core.media;

public class MediaAsset extends com.nds.core.media.Asset {

	/**
	 * Media asset type i.e. audio or video.
	 */
	private int assetType;

	/**
	 * MediaAsset Constructor
	 */
	public MediaAsset() {
		this.assetType= 0;
	}
}


