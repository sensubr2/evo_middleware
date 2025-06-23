/********************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             	*
*                                                                             	*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       	*
* without whose prior written permission its contents must not be published,  	*
* adapted or reproduced in any form or disclosed or issued to any third party.	*
*********************************************************************************
*                                                                             	*
*  Project Name         :  ResourcePool                                       	*
*  Task/Module Name     :  com.nds.core.epg.resourcepool                       	*
*  File Name            :  Resource.java				                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/
package com.nds.core.epg.resourcepool;

import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <CODE>Resource</CODE> is the Abstract class which is extended by the supported <CODE>ResourceSchemas</CODE> basic interface for accessing the Resources stored in ResourcePool.
 *
 * </p>
 */

public class Resource {

	public int resourceID 				= 0;
	public int resourcePoolID 			= 0;
	public byte resourcepoolSchemaID	= 0;

	public static final boolean featureEnabled = true;

	/**
	 * Method returns the Resource Pool Schema ID.
	 *
	 * @return byte Resource Pool Schema ID
	 * @see com.nds.core.epg.resourcepool.ResourceSchemas
	 */
    public byte getResourceSchemaID()
	{
        	return this.resourcepoolSchemaID;
	}

	/**
	 * Method returns the Resource ID.
	 *
	 * @return long Resource ID
	 */
    public int getResourceID()
	{
		return this.resourceID;
	}

	/**
	 * Method returns the Resource Pool ID.
	 *
	 * @return long Resource Pool ID
	 */
    public int getResourcePoolID()
	{
		return this.resourcePoolID;
	}

	/**
	 * Method returns the Resource Data.
	 *
	 * @return byte[] Resource Data
	 */
    public byte[] getData() throws ResPoolException
	{
		return getData(0, 0xFFFE);
	}

	/**
	 * Method returns the Resource Data.
	 * 
	 * @param offset
	 *            is the Offset in the actual resource data from where the bytes
	 *            need to be fetched
	 * @param size
	 *            is the number of bytes to be fetched
	 * 
	 * @return byte[] Resource Data
	 * 
	 * @throws ResourcePoolException
	 *             if resource is not found.
	 */
	public byte[] getData(final int offset, final int size) throws ResPoolException {
		//[FEATURE_RESOURCE_POOL_START]//
		if (featureEnabled) {
			byte[] resourceData = null;

			resourceData = natGetResourceData(this.resourcePoolID,
					this.resourcepoolSchemaID, this.resourceID, offset, size);

			if (resourceData == null) {
				throw new ResPoolException(ResPoolException.RESOURCE_NOT_FOUND);
			}

			return resourceData;
		} else
		//[FEATURE_RESOURCE_POOL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RESOURCE_POOL);
		}
	}

//[FEATURE_RESOURCE_POOL_START]//
private static native byte[] natGetResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, int offset, int size);
//[FEATURE_RESOURCE_POOL_END]//

}
