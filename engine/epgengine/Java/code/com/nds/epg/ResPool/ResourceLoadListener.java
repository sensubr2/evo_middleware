/*****************************************************************************

 NDS Java EPG Engine interface   ( c ) 2 0 0 5   N D S   L t d

 Project			:	Java EPG Engine
 Component			:	Resource Pool
 Author				:	Suresh Gopathy
 Description		:	Application Listener to Resource Manager

 ****************************************************************************/

package com.nds.epg.ResPool;

/**
 * <p>
 * ResourceLoadListener
 * Application implements this Interface to get notified of the Asynchronous Resource
 * Load from Carousal.
 *
 */

 public interface ResourceLoadListener {
/**
 * Method to return the load status of the resource pool object.
 * @param fileType
 * 			is the identifier for the resource pools like images,
 *          strings,...
 * @param strFileName
 *			is the filename of the resource pool
 * @param loadStatus
 * 			is the identifier indicating the LoadStatus of the resource
 * @param linkType
 * 			is the identifier indicating the linkType of the resource
 */
	public void ResLoadStatus(byte fileType, String strFileName, byte loadStatus, byte linkType);
}
