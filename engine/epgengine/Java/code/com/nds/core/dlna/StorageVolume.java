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
 *  File Name           :  StorageVolume.java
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
 * <code>StorageVolume</code> is concrete class which represents the Storage
 * Volume. StorageVolume class is extended from <code> Container </code> .
 * </p>
 * 
 * <p>
 * <code>StorageVolume</code> class is used by EPG to get the Storage Volume
 * properties. Methods that are provided are to get total storage, storage
 * used,storage free and storage medium of the StorageVolume.
 * 
 */

public class StorageVolume extends Container {

	private String storageTotal = null;

	private String storageUsed = null;

	private String storageFree = null;

	private String storageMedium = null;

	protected StorageVolume() {
		// For restricting creation of object outside this package.
	}

	protected StorageVolume(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetStorageVolume(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns total storage of the Storage Volume.
	 * 
	 * @return String that indicates storageTotal.
	 */
	public String getStorageTotal() {
		return this.storageTotal;
	}

	/**
	 * Method that returns storage used by the Storage Volume.
	 * 
	 * @return String that indicates storage used.
	 */
	public String getStorageUsed() {
		return this.storageUsed;
	}

	/**
	 * Method that returns storage medium of the Storage Volume.
	 * 
	 * @return String that indicates storageMedium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns free storage..
	 * 
	 * @return String that indicates storage free.
	 */
	public String getStorageFree() {
		return this.storageFree;
	}

	private static native int natGetStorageVolume(HNDObjectLocator loc,
			StorageVolume storageVolumeObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//