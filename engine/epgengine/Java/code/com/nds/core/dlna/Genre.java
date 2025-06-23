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
 *  File Name           :  Genre.java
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
 * <code>Genre</code> is concrete class which represents the Genre. Genre
 * class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>Genre</code> class is used by EPG to get the Genre item properties.
 * Methods that are provided are long description, description of the Genre.
 * 
 */

public class Genre extends Container {

	private String longDescription = null;

	private String description = null;

	protected Genre() {
		// For restricting creation of object outside this package.
	}

	protected Genre(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetGenre(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns long description of Genre.
	 * 
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns description of Genre.
	 * 
	 * @return String that indicates description.
	 */
	public String getDescription() {
		return this.description;
	}

	private static native int natGetGenre(HNDObjectLocator loc, Genre genreObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//