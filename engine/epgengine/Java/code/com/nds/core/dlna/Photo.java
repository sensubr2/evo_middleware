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
 *  File Name           :  Photo.java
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
 * <code>Photo</code> is concrete class which represents the Photo. Photo
 * class is extended from <code> ImageItem </code>.
 * </p>
 * 
 * <p>
 * <code>Photo</code> class is used by EPG to get the class Photo
 * properties.Methods that are provided are to get album of the Photo.
 * 
 */

public class Photo extends ImageItem {

	private String album = null;

	protected Photo() {
		// For restricting creation of object outside this package.
	}

	protected Photo(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetPhoto(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns album of Photo.
	 * 
	 * @return String that indicates album.
	 */
	public String getAlbum() {
		return this.album;
	}

	private static native int natGetPhoto(HNDObjectLocator loc, Photo photoObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//