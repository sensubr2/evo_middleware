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
 *  					  Implements the interfaces to load resources from Flash,
 *  					  Network and FFS.
 *  File Name           : ResourceManager.java
 *  Author              : Arunkumar C
 *  					: 
 *  Originated          :
 *
 *  Description         : JAVA interface for the Resource pool Manager.
 *  						<Todo : write the detail description>
 *******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   latishg  $$Date:   Nov 17 2006 18:26:02  $
 ******************************************************************************/
 //[FEATURE_GIRGIT_1_0_START]//
package com.nds.core.epg.ResPool;

import java.util.Vector;

import com.nds.epg.ResPool.ResourceLoadListener;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * ResourceManagerImpl is the implementation of the ResourceManager abstract
 * class.
 *
 * @author ramarajb
 *
 */
public class ResourceManagerImpl extends ResourceManager {

	/**
	 * private internal members for ResourcePool listener handler events.
	 */
	private ResourcePoolListenerHandler resourcePoolListenerHandler = null;

	/**
	 * private internal members to store the maximum number of resource pool ids.
	 */
	private final byte maxResourcePoolID = ResourcePoolConstants.RESOURCE_POOL_ID_STYLES;

	/* Listener class */
	private class ResourceLoadRequestListener {
		private byte girgitAction;

		private byte resourceLocation;
		private byte resourcePoolType;

		private String resourcePoolFileName;

		private ResourceLoadListener objNotify;

		private byte linkType;

		public ResourceLoadRequestListener(final byte girgitAction,
				final byte resourceLocation, final byte resourcePoolType,
				final String resourcePoolFileName, final ResourceLoadListener listener,
				final byte linkType) {
			this.girgitAction = girgitAction;
			this.resourceLocation = resourceLocation;
			this.resourcePoolType = resourcePoolType;
			this.resourcePoolFileName = resourcePoolFileName;
			this.objNotify = listener;
			this.linkType = linkType;
		}
	}

	/* Native Callback class */
	private class ResourcePoolListenerHandler {
		private Vector notifyResourceLoadRequestListenerList = null;

		/* Native Callback functions */
		public void loadRequestNotificationEvent(final byte resourceType,
				final short status, final Object obj) {
			byte bStatus = 0;
			if (notifyResourceLoadRequestListenerList.contains(obj)) {
				final ResourceLoadRequestListener objTmp = (ResourceLoadRequestListener) obj;
				if (status == 0) {
					bStatus = 1;
				} else {
					bStatus = 0;
				}
				objTmp.objNotify.ResLoadStatus(resourceType,
						objTmp.resourcePoolFileName, bStatus, objTmp.linkType);				
				deRegisterResourceLoadRequestListener(objTmp);
			}
		}

		/* Constructor */
		public ResourcePoolListenerHandler() {
			notifyResourceLoadRequestListenerList = new Vector(0, 5);
		}

		/* Handler Register functions */
		public void registerResourceLoadRequestListener(
				final ResourceLoadRequestListener listener) {
			if (notifyResourceLoadRequestListenerList.size() == 0) {
				if (resourcePoolListenerHandler != null) {
					natSetResourcePoolListenerHandlerCallback(resourcePoolListenerHandler);
				}
			}

			if ((resourcePoolListenerHandler != null)
					&& (notifyResourceLoadRequestListenerList
							.contains(listener) == false)) {
				notifyResourceLoadRequestListenerList.addElement(listener);
				natLoadFromNetwork(listener.girgitAction,
						listener.resourceLocation, listener.resourcePoolType,
						listener.resourcePoolFileName, listener,
						listener.linkType);
			}
		}

		/* Handler De Register functions */
		public void deRegisterResourceLoadRequestListener(
				final ResourceLoadRequestListener listener) {
			if (notifyResourceLoadRequestListenerList.size() > 0) {
				notifyResourceLoadRequestListenerList.removeElement(listener);
				if (notifyResourceLoadRequestListenerList.size() == 0) {
					natSetResourcePoolListenerHandlerCallback(null);
					resourcePoolListenerHandler = null;
				}
			}
		}
	}

	// Implementation of interface methods.
	
	public void loadFlashResource(final byte fileMode, final byte resourcePoolType,
			final String resourcePoolFileName, final byte linkType)
			throws ResourcePoolException {		
		try{
		loadFromPersistentStore(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
								ResourcePoolConstants.RESOURCE_POOL_LOCATION_FFS,resourcePoolType,resourcePoolFileName,linkType);
		}catch(InvalidParameterException e)
		{
			e.printStackTrace();
		}		
	}
	
	public void loadDSMCCResource(final byte resourcePoolType,
			final String resourcePoolFileName, final ResourceLoadListener objNotify,
			final byte linkType) throws ResourcePoolException {
		final ResourceLoadRequestListener listener = new ResourceLoadRequestListener(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
				ResourcePoolConstants.RESOURCE_POOL_LOCATION_DSMCC, resourcePoolType, resourcePoolFileName, objNotify, linkType);
		if (resourcePoolListenerHandler == null) {
			resourcePoolListenerHandler = new ResourcePoolListenerHandler();
		}
		resourcePoolListenerHandler
				.registerResourceLoadRequestListener(listener);
	}
	
	public boolean saveDSMCCResourceToFFS(final byte resourcePoolType,
			final String resourcePoolFileName, final byte linkType)
			throws ResourcePoolException {

		boolean flag = false;
		try {
			flag = saveToPersistentStore(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FFS, resourcePoolType,
					resourcePoolFileName, linkType);
		} catch (InvalidParameterException e) {			
			e.printStackTrace();
		}

		// System.out.println("BB :: ResourceManagerImpl.saveDSMCCResourceToFFS() : flag = " + flag);
		if (flag == false) {
			// System.out.println("BB :: ResourceManagerImpl.saveDSMCCResourceToFFS() : throwing exception");
			throw new ResourcePoolException(0, "Invalid paramater");
		}
		return flag;
	}
	
	public byte[] getResource(final byte resourcePoolLocation, final byte resourcePoolType,
			final int ResourceId, final byte linkType) throws ResourcePoolException {
		final byte[] data = getResource(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, resourcePoolLocation,
				resourcePoolType, ResourceId, linkType);
		if (data == null) {
			throw new ResourcePoolException(0, "Invalid paramater");
		}
		return data;
	}
	
	public byte[] getResource(final byte resourcePoolLocation, final byte resourcePoolType,
			final int ResourceId, final byte linkType, final int offSet, final int size)
							  throws ResourcePoolException {
		final byte[] data = getResource(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, resourcePoolLocation,
								  resourcePoolType, ResourceId, linkType, offSet, size);
		if (data == null) {
			throw new ResourcePoolException(0, "Invalid paramater");
		}
		return data;
	}
	
	public int getVersion(final byte resourcePoolType) throws ResourcePoolException {
		final int ret = getVersion(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
							 ResourcePoolConstants.VERSION_TYPE_FILE,
							 resourcePoolType);		
		return ret;
	}
	
	public void free(final byte resourcePoolCacheType, final byte resourcePoolType,
			final byte linkType) throws ResourcePoolException {
		free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,resourcePoolCacheType,
			 resourcePoolType,linkType);		
	}
	
	public int IsResourceLoaded(final byte resourcePoolLocation, final byte linkType) {
		int ret = 0;
		try {
			ret = IsResourceLoaded(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,resourcePoolLocation, linkType);
		} catch (InvalidParameterException e) {			
			e.printStackTrace();
		}
		return ret;
	}	
	
	public String getResourceFileName(final byte resourcePoolLocation, final byte resourcePoolType, final byte LinkType)
	throws ResourcePoolException{
	String[] resourcePoolFileName = null;
	resourcePoolFileName = getResourceFileNames(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES);
	if(resourcePoolFileName == null){
		throw new ResourcePoolException(0, "String is Null");
	}
	return resourcePoolFileName[0];
}	
	
	public int getSerialVersion(final byte resourcePoolType) throws ResourcePoolException{
		final int ret = getVersion(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
				 			 ResourcePoolConstants.VERSION_TYPE_SERIAL,resourcePoolType);		
		return ret;
	}
	
	public void loadFlashResource(final byte resourcePoolType,final String resourcePoolFileName,
			final byte linkType) throws ResourcePoolException
	{
	    if(resourcePoolType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS ||
           resourcePoolType > maxResourcePoolID)
        {
            throw new ResourcePoolException(0, "Invalid Resource Type");
        }
	    final int ret = natLoadFlashResource(resourcePoolType, resourcePoolFileName,
				linkType);
		if (ret != 0) {
			throw new ResourcePoolException(0, "loadFlashResource Failed");
		}
	}

		public void loadFromNetwork(final byte girgitAction, final byte resourceLocation,
				final byte resourceType, final String resourceFileName,
				final ResourceLoadListener objNotify,final byte linkType)
										throws ResourcePoolException, InvalidParameterException {
         if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS || 
            resourceType > maxResourcePoolID)
         {
            throw new InvalidParameterException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
            girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
         {
            throw new InvalidParameterException(0, "Invalid Girgit Action");
         }
         if(resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_DSMCC &&
             resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_HTTP)
         {
            throw new InvalidParameterException(0, "Invalid Resource Location");
	}

         final ResourceLoadRequestListener listener = new ResourceLoadRequestListener(
    				girgitAction, resourceLocation, resourceType, resourceFileName, objNotify, linkType);
		if (resourcePoolListenerHandler == null) {
			resourcePoolListenerHandler = new ResourcePoolListenerHandler();
		}
		resourcePoolListenerHandler
				.registerResourceLoadRequestListener(listener);

	}

	public void loadFromPersistentStore(final byte girgitAction, final byte resourceLocation,
			final byte resourceType, final String resourceFileName,
			final byte linkType) throws ResourcePoolException, InvalidParameterException {

        if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS || 
            resourceType > maxResourcePoolID)
         {
            throw new InvalidParameterException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
            girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
         {
            throw new InvalidParameterException(0, "Invalid Girgit Action");
         }
         if(resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH &&
		resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_FFS &&
            resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_DISK)
         {
            throw new InvalidParameterException(0, "Invalid Resource Location");
         }
         final int ret = natLoadFromPersistentStore(girgitAction, resourceLocation, resourceType, resourceFileName, linkType);
    		if (ret != 0) {
    			throw new ResourcePoolException(0, "loadFromPersistentStore Failed");
    		}        
	}

	public boolean saveToPersistentStore(final byte girgitAction, final byte resourceLocation,
			final byte resourceType, final String resourceFileName,
			final byte linkType) throws ResourcePoolException, InvalidParameterException {
      if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS || 
            resourceType > maxResourcePoolID)
         {
            throw new InvalidParameterException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
            girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
         {
            throw new InvalidParameterException(0, "Invalid Girgit Action");
         }
         if(resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_FFS &&
          resourceLocation != ResourcePoolConstants.RESOURCE_POOL_LOCATION_DISK)
            {
            throw new InvalidParameterException(0, "Invalid Resource Location");
            }
         final boolean flag = natSaveToPersistentStore(girgitAction, resourceLocation, resourceType,
												resourceFileName, linkType);

		if (flag == false) {
			throw new ResourcePoolException(0, "saveToPersistentStore Failed");
		}
		return flag;
	}
	
	public void reLoad(final byte girgitAction) throws ResourcePoolException, InvalidParameterException {
		
         int retValue = JNI.ERROR;
         
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
                girgitAction > ResourcePoolConstants.RESOURCE_TYPE_THEMES)
            {
                throw new InvalidParameterException(0, "Invalid Girgit Action for reload");
            }
    
            retValue = natReLoad(girgitAction);

        if(retValue == JNI.PARAM_ERROR) {           
                throw new ResourcePoolException(ResourcePoolException.RESOURCEPOOL_NOT_AVAILABLE);
        }else if (retValue != JNI.OK) {
            throw new ResourcePoolException(ResourcePoolException.LOAD_FAILED);
        }
	}

	public byte[] getResource(final byte girgitAction, final byte resourceLocation, final byte resourceType,
			final int ResourceId, final byte linkType) throws ResourcePoolException {
		if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS ||
            resourceType > maxResourcePoolID)
         {
            throw new ResourcePoolException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
           girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
        {
            throw new ResourcePoolException(0, "Invalid Girgit Action");
        }
         final byte[] data = natGetResourceDataFromID(girgitAction, resourceLocation,
				resourceType, ResourceId, linkType);
		if (data == null) {
			throw new ResourcePoolException(0, "getResource Failed");
		}
		return data;
	}

	public byte[] getResource(final byte girgitAction, final byte resourceLocation, final byte resourceType,
			final int ResourceId, final byte linkType, final int offSet, final int size)
			throws ResourcePoolException {
		if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS ||
            resourceType > maxResourcePoolID)
         {
            throw new ResourcePoolException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
           girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
        {
            throw new ResourcePoolException(0, "Invalid Girgit Action");
        }
         final byte[] data = natGetResourceDataFromIDOffset(girgitAction, resourceLocation,
													 resourceType, ResourceId, linkType,
													 offSet, size);
		if (data == null) {
			throw new ResourcePoolException(0, "getResource Failed");
		}
		return data;
	}

	public int getVersion(final byte girgitAction, final byte versionType, final byte resourceType) throws ResourcePoolException {
        if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS ||
            resourceType > maxResourcePoolID)
         {
            throw new ResourcePoolException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
            girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
         {
            throw new ResourcePoolException(0, "Invalid Girgit Action");
         }
         if(versionType < ResourcePoolConstants.VERSION_TYPE_SERIAL ||
           versionType > ResourcePoolConstants.VERSION_TYPE_FILE)
        {
            throw new ResourcePoolException(0, "Invalid Version Type");
        }
         final int ret = natGetResourceVersion(girgitAction, versionType, resourceType);
		if (ret < 0) {
			throw new ResourcePoolException(0, "getVersion Failed");
		}
		return ret;
	}

	public void free(final byte girgitAction, final byte resourceLocation, final byte resourceType,
			final byte linkType) throws ResourcePoolException {
		if(resourceType < ResourcePoolConstants.RESOURCE_POOL_ID_SCREENS ||
            resourceType > maxResourcePoolID)
         {
            throw new ResourcePoolException(0, "Invalid Resource Type");
         }
         if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
         girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
    {
            throw new ResourcePoolException(0, "Invalid Girgit Action");
         }
         if(resourceLocation < ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH ||
            resourceLocation > ResourcePoolConstants.RESOURCE_POOL_LOCATION_HTTP)
         {
            throw new ResourcePoolException(0, "Invalid Resource Location");
    }
         final int ret = natFreeResourceCache(girgitAction, resourceLocation, resourceType,
				linkType);
		if (ret != 0) {
			throw new ResourcePoolException(0, "free Failed");
		}
	}

	/**
	 * Gives the Resource Loaded status of Each Resource for the given
	 * resourcePoolLocation.
	 *
	 * @param resourcePoolLocation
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
	 * @see ResourcePoolConstants
	 */
	public int IsResourceLoaded(final byte girgitAction, final byte resourceLocation, final byte linkType) throws InvalidParameterException{
	    if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
           girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
        {
            throw new InvalidParameterException(0, "Invalid Resource Type");
        }
		return natIsResourceLoaded(girgitAction, resourceLocation, linkType);
	}

	/**
	 * Method used to set the link type from the application
	 *
	 * @param linkType
	 *            indicates the value of the link type. The application sets the
	 *            link type 0 for the base resource file and any other value
	 *            less 255 for different skin types.
	 */

	public void setLinkType(final byte linkType) throws ResourcePoolException {
		if (linkType < 0 || linkType > 255) {
			throw new ResourcePoolException(linkType, "Invalid Link Type");
		}
		natSetLinkType(linkType);
	}
	/**
	 * Method to get the link type
	 *
	 * @param
	 *
	 * @return linkType
	 */
	public byte getLinkType(){
		return (byte)natGetLinkType();
	}	
	/**
	 * Method used to set the Language type
	 *
	 * @param langType
	 *			The language type of the string
	 *	@param  update
	 *			True: The language is changed
	 *			False: intialize the language type
	 * This API needs to be called before Load Resource call is made. Otherwise String Load will fail.
	 * The langType passed as param is GIGO to Engines.
	 */

	public void setStringLanguageType(final byte langType, final byte update) throws ResourcePoolException
       {
			if (natSetStringLanguageType(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, langType, update)== JNI.ERROR)
			{
				throw new ResourcePoolException(0, "Parser Error");
			}
       }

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

	public void setStringLanguageType(final byte girgitAction, final byte langType, final byte update) throws ResourcePoolException, InvalidParameterException
	{
		if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
		   girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
		{
		   throw new InvalidParameterException(0, "Invalid Girgit Action");
		}

		if (natSetStringLanguageType(girgitAction, langType, update)== JNI.ERROR)
		{
			throw new ResourcePoolException(0, "Parser Error");
		}
	}

	/**
	 * Method used to get the string for a resource Id
	 *
	 * @param ResourceId
	 *			The Id of the string required
	 */
	
	public String getStringResource(final int ResourceId) throws ResourcePoolException
	{
		if(ResourceId <= 0)
		{
			throw new ResourcePoolException(0, "Invalid parameter");
		}

		final String strResource = natGetStringResource(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, ResourceId);
		if (strResource == null)
		{
			throw new ResourcePoolException(0, "Invalid parameter");
		}
		return strResource;
	}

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

	public String getStringResource(final byte girgitAction, final int resourceId) throws ResourcePoolException, InvalidParameterException
	{

		if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
		   girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
		{
		   throw new InvalidParameterException(0, "Invalid Girgit Action");
		}

		if(resourceId <= 0)
		{
			throw new InvalidParameterException(0, "Invalid resource id");
		}

		final String strResource = natGetStringResource(girgitAction, resourceId);
		if (strResource == null)
		{
			throw new ResourcePoolException(0, "Invalid parameter");
		}

		return strResource;
	}

	public String[] getResourceFileNames(final byte girgitAction){
		String[] fileName = null;
		byte numFiles = 0;	
		
		 numFiles = natGetNumberOfResourceFiles(girgitAction);		  
		 if(numFiles != 0){
		  	fileName = new String[numFiles];
			natGetResourceFileNames(girgitAction, fileName);
		 }		
		return fileName;
		}
	
	public void DeleteFromFFS(final String resourceFileName) throws ResourcePoolException{
		if (natDeleteFromFFS(resourceFileName) != JNI.OK){
			throw new ResourcePoolException(0, "Invalid parameter");
		}
	}

	public void abortLoadFromNetwork(final byte girgitAction) throws InvalidParameterException{
		if(girgitAction < ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES ||
		   girgitAction > ResourcePoolConstants.RESOURCE_TYPE_AD)
		{
		   throw new InvalidParameterException(0, "Invalid Girgit Action");
		}
		natAbortLoadFromNetwork(girgitAction);
	}

	
	private native static int natLoadFromNetwork(
			byte girgitAction, byte resourceLocation, byte resourceType, String resourceFileName, 
			ResourceLoadRequestListener listener, byte linkType);

	private native static int natLoadFromPersistentStore(
			byte girgitAction, byte resourceLocation, byte resourceType,
			String resourceFileName, byte linkType);

	private native static boolean natSaveToPersistentStore(
			byte girgitAction, byte resourceLocation,
			byte resourceType, String resourceFileName, byte linkType);

	 private native static int natLoadFlashResource(
			byte resourcePoolType, String resourceFileName, byte linkType);

	private native static int natGetResourceVersion(byte girgitAction, byte versionType, 
			byte resourceType);

	private native static int natFreeResourceCache(byte girgitAction, byte resourceLocation, byte resourceType, byte linkType);

	private native static byte[] natGetResourceDataFromID(byte girgitAction, 
			byte resourceLocation, byte resourceType, int ResourceId,
			byte linkType);

	private native static byte[] natGetResourceDataFromIDOffset(byte girgitAction, 
			byte resourceLocation, byte resourceType, int ResourceId,
			byte linkType, int offSet, int size);

	 private native static void natSetResourcePoolListenerHandlerCallback(
			ResourcePoolListenerHandler resourcePoolListenerHandler);

	private native static int natIsResourceLoaded(byte girgitAction, 
			byte resourceLocation, byte linkType);

	 private native static void natSetLinkType(byte linkType);

	 private native static int natSetStringLanguageType(byte girgitAction, byte langType, byte update);

	 private native static String natGetStringResource(byte girgitAction, int ResourceId);

	 private native static int natDeleteFromFFS(String resourceFileName);

	private native static void natGetResourceFileNames(byte girgitAction,
			String[] fileName);

	private native static byte natGetNumberOfResourceFiles(byte girgitAction);
    
	 private native static int natGetLinkType();

	 private native static void natAbortLoadFromNetwork(byte girgitAction);

 	 private native static int natReLoad(byte girgitAction);
}
//[FEATURE_GIRGIT_1_0_END]//

