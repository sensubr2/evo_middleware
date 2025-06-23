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
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    : com.nds.core.dlna
 *  File Name           :  DLNADeviceBrowseFilter .java
 *  Author              : Mohan T
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>DeviceBrowseFilter</code> class provides options to get filtered
 * response for device browsing. Application shall set filter parameters through
 * methods exposed here. This filter object will be set along with other browse
 * parameters through
 * {@link BrowseRequestParams#setFilter(DLNADeviceBrowseFilter filter)}
 * </p>
 */
public class DLNADeviceBrowseFilter {

	private int[] objectTypes;

	/**
	 * Method to set type of objects that needs to be filtered in the browse
	 * response.
	 *
	 * @param objectTypes {@link DLNAObjectType} for various object
	 *            types supported.
	 * @throws IllegalArgumentException
	 * 			- If the array object is NULL or Undefined object Type or array length is 0.
	 */
	public void setObjectType(int[] objectTypes)
			throws IllegalArgumentException {
		int i;
		if ((objectTypes == null) || (objectTypes.length == 0)) {
			throw new IllegalArgumentException();
		}

		for (i = 0; i < objectTypes.length; i++) {
			if ((objectTypes[i] < DLNAObjectType.DLNA_ITEM) || (objectTypes[i] > DLNAObjectType.DLNA_PRIVATE_ALL_ROOT)) {
				throw new IllegalArgumentException(" Undefined Object type");
			}
		}
		this.objectTypes = new int[objectTypes.length];
		System.arraycopy(objectTypes, 0, this.objectTypes, 0,
				objectTypes.length);
	}

	/**
	 * Method to get type of objects that are set to be filtered.
	 *
	 * @return array of object types
	 * @see {@link DLNAObjectType}
	 * for various object types supported.
	 */
	public int[] getObjectType() {
		return this.objectTypes;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//

