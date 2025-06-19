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
 *  File Name           :  Item.java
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
 * <code>Item</code> is a concrete class which represents Item object, which
 * is extended from <code> HNDObject </code>.
 * </p>
 * 
 * <p>
 * <code>Item</code> class is used to provide methods to EPG to get item
 * reference ID, url, bitrate, size and duration.
 * </p>
 */

public class Item extends HNDObject {

	private String refID = null;

	private String url = null;

	private String albumArtUri = null;

	protected Item() {
		// For restricting creation of object outside this package.
	}

	protected Item(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetHNDItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns the refernce ID of the item.
	 * 
	 * @return String that indicates the reference ID.
	 */
	public String getRefID() throws DLNAException {
		return this.refID;
	}

	/**
	 * Method that returns url of the item.
	 * 
	 * @return String that indicates url.
	 */
	public String getUrl() {
		return this.url;
	}

	/**
	 * Method that returns Album Art URI of the item.
	 * 
	 * @return String that indicates Album Art URI.
	 */
	public String getAlbumArtUri() {
		return this.albumArtUri;
	}

	private static native int natGetHNDItem(HNDObjectLocator loc, Item itemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//