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
 *  File Name           :  StorageFolder.java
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
 * <code>StorageFolder</code> is concrete class which represents the Storage
 * Folder. Storage Folder class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>StorageFolder</code> class is used by EPG to get the Storage Folder
 * properties. Methods that are provided are to get storage used for the Storage
 * Folder.
 * 
 */

public class StorageFolder extends Container {

	private String storageUsed = null;

	protected StorageFolder() {
		// For restricting creation of object outside this package.
	}

	protected StorageFolder(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetStorageFolder(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns storage used of the Storage Folder
	 * 
	 * @return String that indicates storage used.
	 */
	public String getStorageUsed() {
		return this.storageUsed;
	}

	private static native int natGetStorageFolder(HNDObjectLocator loc,
			StorageFolder storageFolderObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//