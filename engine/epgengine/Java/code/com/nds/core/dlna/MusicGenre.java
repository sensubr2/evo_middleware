/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  
 *  File Name           :  MusicGenre.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>MusicGenre</code> is concrete class which represents the MusicGenre
 * container. MusicGenre class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>MusicGenre</code> class is used by EPG to get the MusicGenre item
 * properties.
 * 
 */

public class MusicGenre extends Genre {

	protected MusicGenre() {
		// For restricting creation of object outside this package.
	}

	protected MusicGenre(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMusicGenre(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	private static native int natGetMusicGenre(HNDObjectLocator loc,
			MusicGenre genreObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//