/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NDS Core EPG Engine
 *  Task/Module Name    : Resource pool.
 *  File Name           : ResourceManager.java
 *  Author              : Arunkumar C
 *  Originated          :
 *
 *  Description         : JAVA interface for the Resource pool Manager.
 *
 *******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   ajaym  $$Date:   Apr 27 2007 18:50:40  $
 ******************************************************************************/

package com.nds.epg.ResPool;
//[FEATURE_GIRGIT_1_0_START]//
import com.nds.core.epg.ResPool.ResourceManagerImpl;
//[FEATURE_GIRGIT_1_0_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>ResourceManager</code> is the singleton managerial class for the
 * resource pool. Resource pool package provides a java interface to get the
 * application assets(in the resource pool) like image,strings,screens etc from
 * the specified storage location like flash, ram, dsmcc, hdd etc .
 * </p>
 * <p>
 * This interface will take the responsibility of loading(if required caching)of
 * whole Resources pool.
 * </p>
 * <p>
 * This infrastructure will supports the implementation of Dynamic Updates of the
 * Application(is written in java) look and feel.
 * <p>
 */
public abstract class ResourceManager {

	/**
	 * static instance holding <code>ResourceManager</code> object.
	 */
	private static ResourceManager _Instance = null;

	public static final boolean featureEnabled = true;

	/**
	 * Method returns singleton instance of the resource manager package.
	 *
	 * @return <code>ResourceManager</code> instance.
	 */
	public static ResourceManager getInstance() {
//[FEATURE_GIRGIT_1_0_START]//
		if(featureEnabled)
		{
			if (_Instance == null)
			{
				_Instance = new ResourceManagerImpl();
			}
			return _Instance;
		} else
//[FEATURE_GIRGIT_1_0_END]//
		{	
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_GIRGIT_1_0);
		}
	}

	/**
	 * Method loads the resource from Flash into the Engine
	 * resource pool framework.
	 *
	 * @param resourceType
	 *            is the identifier for the resource pools like images,
	 *            strings,...
	 * @param resourceFileName
	 *            is the resource pool file name thats need to be loaded.
	 * @param linkType
	 *			  indicates whether the resource is base type or link type
	 * @throws InvalidParameterException
	 */
	public abstract void loadFlashResource(byte resourceType,
			String resourceFileName, byte linkType) throws ResourcePoolException;
	
	/**
	 * @deprecated
	 * New interface loadFromPersistentStore() should be used to load DU/Theme
	 * from FFS or Disk
	 */
	public abstract void loadFlashResource(byte fileMode,byte resourcePoolType,
			String resourcePoolFileName, byte linkType) throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface loadFromNetwork() should be used to load DU/Theme from DSMCC
	 * carousel or HTTP server. 
	 */
	public abstract void loadDSMCCResource(byte resourcePoolType,
			String resourcePoolFileName, ResourceLoadListener listener, byte linkType)
			throws ResourcePoolException;
	
	/**
	 * @deprecated
	 * New interface saveToPersistentStore() should be used to save DU/Theme
	 * to FFS or Disk
	 */
	public abstract boolean saveDSMCCResourceToFFS(byte resourcePoolType,
			String resourcePoolFileName,byte linkType) throws ResourcePoolException;


	/**
	 * @deprecated
	 * New interface getResource() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used.
	 */
	public abstract byte[] getResource(byte resourcePoolLocation,
			byte resourcePoolType, int ResourceId, byte linkType) throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface getResource() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used.
	 */
	public abstract byte[] getResource(byte resourcePoolLocation,
			byte resourcePoolType, int ResourceId, byte linkType, int offSet, int size) throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface getVersion() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used. versionType can be
	 * used to differentiate between serial version and file version.
	 */
	public abstract int getVersion(byte resourcePoolType)
			throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface getVersion() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used. versionType can be
	 * used to differentiate between serial version and file version.
	 */
	public abstract int getSerialVersion(byte resourcePoolType)
			throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface free() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used.
	 */
	public abstract void free(byte resourcePoolCacheType, byte resourcePoolType, byte linkType)
			throws ResourcePoolException;

	/**
	 * @deprecated
	 * New interface IsResourceLoaded() with additional parameter girgitAction to
	 * differentiate between DU and Themes should be used.
	 */
	public abstract int IsResourceLoaded(byte resourcePoolLocation, byte linkType);
		
	/**
	 * @deprecated
	 * New interface getResourceFileNames() should be used to get the DU or Theme
	 * files loaded from DSMCC.
	 */
	public abstract String getResourceFileName(byte resourcePoolLocation, byte resourcePoolType, byte LinkType) 
			throws ResourcePoolException;


	/**
	* Method loads the Resource from network.
	*
	* @param girgitAction
	*			  is the flag to differentiate between Theme and DU
	* @param resourceLocation
	*			 is the location from which the resource is to be loaded like DSMCC,HTTP.
	* @param resourceType
	*			 is the identifier for the resource type like images, strings,...
	* @param resourceFileName
	*			 is the resource file name that needs to be loaded.
	* @param listener
	*			 is the callback object to notify the asynchronous load of the resource.
	* @param linkType
	*			 indicates whether the resource is base type or link type.
	* @throws ResourcePoolException
	* @throws InvalidParameterException
	*/
		public abstract void loadFromNetwork(byte girgitAction, byte resourceLocation,
												  byte resourceType, String resourceFileName,
												  ResourceLoadListener listener,byte linkType)
												  throws ResourcePoolException, InvalidParameterException;

	/**
	* Method loads the Resource from Persistent Store.
	*
	* @param girgitAction
	*			  is the flag to differentiate between Theme and DU
	* @param resourceLocation
	*			 is the location from which the is to be loaded like FLASH,FFS,Disk,USB
	* @param resourceType
	*			 is the identifier for the resource type like images, strings,...
	* @param resourceFileName
	*			 is the resource file name that needs to be loaded.
	* @param linkType
	*			 indicates whether the resource is base type or link type
	* @throws ResourcePoolException
	* @throws InvalidParameterException
	*/
		public abstract void loadFromPersistentStore(byte girgitAction, byte resourceLocation,
													  byte resourceType, String resourceFileName,
													  byte linkType) throws ResourcePoolException, InvalidParameterException;

	/**
	* Method saves the Resource to Persistent Store.
	*
	* @param girgitAction
	*			 is the flag to differentiate between Theme and DU
	* @param resourceLocation
	*			 is the location to which the is to be saved like FFS,Disk
	* @param resourceType
	*			 is the identifier for the resource type like images, strings,...
	* @param resourceFileName
	*			 is the resource file name that needs to be saved.
	* @param linkType
	*			 indicates whether the resource is base type or link type
	* @throws ResourcePoolException
	* @throws InvalidParameterException
	*/
		public abstract boolean saveToPersistentStore(byte girgitAction, byte resourceLocation,
													byte resourceType, String resourceFileName,
													byte linkType) throws ResourcePoolException, InvalidParameterException;


	/**
	* Method re loads all the resources parsed by engine for the given girgit Action from respool cache
	*
	* @param girgitAction
	*			  is the flag to differentiate between Theme and DU, Girgit Action AD is not supported for reload
	*
	* @throws ResourcePoolException - LOAD_FAILED --if load fails for any resource parsed by engine for the given girgit Action
	*
	* @throws ResourcePoolException - RESOURCEPOOL_NOT_AVAILABLE --if resource pool not available in engine cache for the given girgit Action	
	*
	* @throws InvalidParameterException if girgitAction is not supported
	*/
	public abstract void reLoad(byte girgitAction) throws ResourcePoolException, InvalidParameterException;
	

	/**
	 * Returns the resource data for the specified <code>ResourceId</code>
	 * from the specified <code>resourcePoolLocation</code> and
	 * <code>resourcePoolType</code>.
	 *
	 * @param girgitAction
	 * 			  is the flag to differentiate between Theme and DU
	 * @param resourceLocation
	 *            is the resource pool storage location like ram, flash, hdd,
	 *            etc
	 * @param resourceType
	 *            is the identifier for the resource pools like images,
	 *            strings,...
	 * @param resourceId
	 *            is the identifier of the resource in the resource pool.
	 * @param linkType
	 *			  indicates whether the resource is base type or link type
	 * @return the byte array of the associated resource.
	 * @throws ResourceNotFoundException
	 */
	public abstract byte[] getResource(byte girgitAction, byte resourceLocation,
			byte resourceType, int resourceId, byte linkType) throws ResourcePoolException;

	/**
	 * Returns the resource data for the specified <code>ResourceId</code>
	 * from the specified <code>resourcePoolLocation</code> and
	 * <code>resourcePoolType</code>.
	 *
	 * @param girgitAction
	 *			  is the flag to differentiate between Theme and DU
	 * @param resourceLocation
	 *            is the resource pool storage location like ram, flash, hdd,
	 *            etc
	 * @param resourceType
	 *            is the identifier for the resource pools like images,
	 *            strings,...
	 * @param ResourceId
	 *            is the identifier of the resource in the resource pool.
	 * @param linkType
	 *			  indicates whether the resource is base type or link type
	 * @param offSet
	 *			  the location of the offset from which the data has to be read
	 * @param size
	 *			  size of the data to be read from the offset
	 * @return the byte array of the associated resource.
	 * @throws ResourceNotFoundException
	 */
	public abstract byte[] getResource(byte girgitAction, byte resourceLocation,
			byte resourceType, int resourceId, byte linkType, int offset, int size) throws ResourcePoolException;

	/**
	 * Method returns the current version of the resource bundle maintained by Engine.
	 *
	 * @param girgitAction
	 *			  is the flag to differentiate between Theme and DU
	 * @param resourceType
	 *            is the identifier for the resource pools like images,
	 *            strings,...
	 * @return the current resource version.
	 * @throws InvalidParameterException
	 */
	public abstract int getVersion(byte girgitAction, byte versionType, byte resourceType)
			throws ResourcePoolException;

	/**
	 * Method frees Resource info maintained in the engine cache.
	 * 
	 * @param girgitAction
	 *            is the flag to differentiate between Theme and DU
	 * @param resourcePoolCacheType
	 *            is the resource pool location.Possible values are in the range
	 *            of ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH to
	 *            ResourcePoolConstants.RESOURCE_POOL_LOCATION_HTTP
	 * @param resourceype
	 *            is the identifier for the resource pools like images,
	 *            strings,...
	 * @param linkType
	 *            indicates whether the resource is base type or link type
	 * @throws InvalidParameterException
	 */
	public abstract void free(byte girgitAction, byte resourcePoolCacheType, byte resourceType, byte linkType)
			throws ResourcePoolException;

	/**
	 * Gives the Resource Loaded status of Each Resource for the given
	 * resourcePoolLocation.
	 * @param girgitAction
	 * 			  is the flag to differentiate between Theme and DU
	 * @param resourceLocation
	 *            is the resource pool storage location like flash, dsmcc, etc
	 *
	 * @return int - Each Bit of this will indicate loaded status of Each
	 *         resource. Here is the bits corresponding to resource files to be
	 *         parsed
	 *
	 * Bit to be set for screen resource file public final int Bit_0 = 1;
	 *
	 * Bit to be set for image resource file public final int Bit_1 = 2;
	 *
	 * Bit to be set for string resource file public final int Bit_2 = 4;
	 *
	 * Bit to be set for graphics resource file public final int Bit_3 = 8;
	 *
	 * Bit to be set for global resource file public final int Bit_4 = 16;
	 *
	 * int 0 will be returned when resourcePoolLocation is other than FLASH and
	 * DSMCC.
	 * @ throws InvalidParameterException
	 *
	 * @see ResourcePoolConstants
	 */
	public abstract int IsResourceLoaded(byte girgitAction, byte resourceLocation, byte linkType) throws InvalidParameterException;

	/**
	 * Method to set the link type
	 *
	 * @param linkType
	 *				is the link Type
	 * @throws ResourcePoolException
	 * 				if the value of link type is negative or greater than 255,
	 * 			    the function throws ResourcePoolException
	 */
	public abstract void setLinkType(byte linkType)
			throws ResourcePoolException;

	/**
	 * Method to get the link type
	 *
	 * @param
	 *
	 * @return linkType
	 */
	public abstract byte getLinkType();

	/**
	 * Method used to set the Language type
	 *
	 * @param langType
	 *			The language id of the string languange
	 *	@param  update
	 *			True: The language is changed
	 *			False: intialize the language type
	 * This API needs to be called before Load Resource call is made. Otherwise String Load will fail.
	 * The langType passed as param is GIGO to Engines.
	 */

	  public abstract void setStringLanguageType(byte langType, byte update) throws ResourcePoolException;

    /**
	* Method used to set the Language type for the given resource pool location.
	*
	* @param girgitAction
	* 			is the flag to differentiate between Theme, DU and AD
	* @param langType
	*			The language type of the string
	* @param update
	*			True: The language is changed
	*			False: initialize the language type
	* @throws ResourcePoolException
	* @throws InvalidParameterException
	*
	* This API needs to be called before Load Resource call is made. Otherwise String Load will fail.
	* The langType passed as param is GIGO to Engines.
	*/
	public abstract void setStringLanguageType(byte girgitAction, byte langType, byte update) throws ResourcePoolException, InvalidParameterException;

    /**
	 * Method used to get the string for a resource Id
	 *
	 * @param ResourceId
	 *			The Id of the string required
	 */

	public abstract String getStringResource(int resourceId) throws ResourcePoolException;

	/**
	* Method used to get string resource for the given resource pool location.
	*
	* @param girgitAction
	*			is the flag to differentiate between Theme, DU and AD.
	* @param ResourceId
	*			The Id of the string required
	* @throws ResourcePoolException
	* @throws InvalidParameterException
	*/
	public abstract String getStringResource(byte girgitAction, int resourceId) throws ResourcePoolException, InvalidParameterException;

	/**
	 * Method used to get the resource file names loaded from network.
	 *
	 * @param girgitAction
	 * 			is the flag to differentiate between Theme and DU	
	 */
	public abstract String[] getResourceFileNames(byte girgitAction);

	/**
	 * Method used to Delete the file from FFS.
	 *
	 * @param resourceFileName
	 *			is the resource file name that needs to be deleted from FFS.
	 * @throws ResourcePoolException
	 */
	public abstract void DeleteFromFFS(String resourceFileName) throws ResourcePoolException;

	/**
	 * Method used to abort the girgit action which is in progress
	 * 
	 * @param girgitAction
	 *			is the flag to differentiate between Theme, DU and AD.
	 * @throws InvalidParameterException
	 */
	public abstract void abortLoadFromNetwork(byte girgitAction) throws InvalidParameterException;

}

