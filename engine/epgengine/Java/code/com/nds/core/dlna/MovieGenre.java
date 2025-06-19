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
 *  File Name           :  MovieGenre.java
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
 * <code>MovieGenre</code> is concrete class which represents the MovieGenre
 * container. MovieGenre class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>MovieGenre</code> class is used by EPG to get the MovieGenre item
 * properties.
 * 
 */

public class MovieGenre extends Genre {

	protected MovieGenre() {
		// For restricting creation of object outside this package.
	}

	protected MovieGenre(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMovieGenre(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	private static native int natGetMovieGenre(HNDObjectLocator loc,
			MovieGenre genreObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//