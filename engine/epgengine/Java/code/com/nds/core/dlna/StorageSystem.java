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
 *  File Name           :  StorageSystem.java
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
 * <code>StorageSystem</code> is concrete class which represents the Storage
 * System. Storage System class is extended from <code> Container </code>.
 * </p>
 * 
 * <p>
 * <code>StorageSystem</code> class is used by EPG to get the Storage System
 * item properties. Methods that are provided are to get total storage, storage
 * used,storage free, storage max partition and storage medium of the
 * StorageSystem.
 * 
 */

public class StorageSystem extends Container {

	private String storageTotal = null;

	private String storageUsed = null;

	private String storageFree = null;

	private String storageMaxPartition = null;

	private String storageMedium = null;

	protected StorageSystem() {
		// For restricting creation of object outside this package.
	}

	protected StorageSystem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetStorageSystem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns total storage of the Storage System.
	 * 
	 * @return String that indicates total storage.
	 */
	public String getStorageTotal() {
		return this.storageTotal;
	}

	/**
	 * Method that returns storage used by the Storage System.
	 * 
	 * @return String that indicates storage used.
	 */
	public String getStorageUsed() {
		return this.storageUsed;
	}

	/**
	 * Method that returns storage medium of the Storage System.
	 * 
	 * @return String that indicates storage medium .
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns storage free .
	 * 
	 * @return String that indicates storageFree.
	 */
	public String getStorageFree() {
		return this.storageFree;
	}

	/**
	 * Method that returns storage max partition of the Storage System.
	 * 
	 * @return String that indicates storage max partition.
	 */
	public String getStorageMaxPartition() {
		return this.storageMaxPartition;
	}

	private static native int natGetStorageSystem(HNDObjectLocator loc,
			StorageSystem storageSystemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//