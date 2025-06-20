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
*  File Name            :  ResourcePool.Java			                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.JNI;


/**
 * <p>
 *
 * <CODE>ResourcePool</CODE> defines an object that pools resources of Girgit specific
 * as well as generic schema types.
 * Conceptually ResourcePool is a semi-structural database which stores resources of a set of pre defined schemas.
 * ResourcePool is created/destroyed/retrieved via ResourcePoolManager.
 *
 * </p>
 * <p>
 */
public class ResourcePool {

	private ResourcePoolUpdateHandler resourcePoolUpdateHandler = null;

	private int 		resourcePoolID      =   0;

	/*Image Mirror Type*/
	public static final int IMAGE_MIRROR_TYPE_NO_MIRROR	= 0;

	public static final int IMAGE_MIRROR_TYPE_MIRROR		= 1;


	public static final boolean featureEnabled = true;

	private class ResourcePoolUpdateHandler {

		private ResourcePoolUpdateListener resourcePoolUpdateListener;

		private ResourcePool resourcePool;

		private int resourceSchemaMask;

		private boolean listenerRegistered = false;

		public void resourcePoolUpdate(final byte resourcePoolSchemaID,final int[] resourceIDList) {
			resourcePoolUpdateListener.notifyResourcePoolUpdate(resourcePool,resourcePoolSchemaID,resourceIDList);
		}

		/**
		 * Default constructor.
		 */
		public ResourcePoolUpdateHandler(final ResourcePool resPool,final ResourcePoolUpdateListener listener, final int schemaMask) {
			this.resourcePoolUpdateListener = listener;
			this.resourcePool = resPool;
			this.resourceSchemaMask = schemaMask;
		}

		/*
		 * Method to register SkinLoader Status Listener.
		 */
		private void registerResourcePoolUpdateListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered)
				return;
			listenerRegistered = true;
//[FEATURE_RESOURCE_POOL_START]//
			natRegisterResourcePoolUpdateListener(this.resourcePool.resourcePoolID,this);
//[FEATURE_RESOURCE_POOL_END]//
		}

		/*
		 * Method to de-register SkinLoader Status Listener.
		 */
		private void deRegisterLoaderStatusListener() {
//[FEATURE_RESOURCE_POOL_START]//
			natDeregisterResourcePoolUpdateListener(this.resourcePool.resourcePoolID,this);
//[FEATURE_RESOURCE_POOL_END]//

			listenerRegistered = false;
		}
	}

	/**
	 * Register to listen skin loader status notification.
	 *
	 * @param listener
	 * @see com.nds.core.epg.resourcepool.ResourcePoolUpdateListener
	 *
	 *	@throws IllegalArgumentException
	 *				throws if listener is Null or when try to register more than one listener
	 */
	public void registerResourcePoolUpdateListener(final ResourcePoolUpdateListener listener, final int schemaMask)
																throws IllegalArgumentException {

		if ((listener == null) || (resourcePoolUpdateHandler != null)) {
			throw new IllegalArgumentException("Null listener Object");
		}

		resourcePoolUpdateHandler = new ResourcePoolUpdateHandler(this,listener,schemaMask);
		resourcePoolUpdateHandler.registerResourcePoolUpdateListener();
	}

	/**
	 * De-Register the listener for skin loader status.
	 *
	 * @param listener
	 * @see com.nds.core.epg.resourcepool.ResourcePoolUpdateListener
	 *
	 *	@throws IllegalArgumentException
	 *				throws if listener is Null
	 */
	public void deRegisterResourcePoolUpdateListener(final ResourcePoolUpdateListener listener)
																throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		if (resourcePoolUpdateHandler != null) {

			if (resourcePoolUpdateHandler.resourcePoolUpdateListener == listener) {

				resourcePoolUpdateHandler.deRegisterLoaderStatusListener();
				resourcePoolUpdateHandler = null;
			}
		}
	}


	public int getResourcePoolID() {
		return this.resourcePoolID;
	}

	/**
	 * Method returns an <CODE>Resource</CODE> interface.
	 * 
	 * @param resourceSchemaID
	 *            is the predefined ResourceSchema ID
	 * @param resourceID
	 *            is the Resource ID
	 * 
	 * @return <CODE>Resource</CODE> interface.
	 * 
	 * @throws ResourcePoolException
	 *             if resource is not found.
	 * 
	 * @see com.nds.core.epg.resourcepool.Resource
	 * @see com.nds.core.epg.resourcepool.ResourceSchemas
	 * 
	 */
	public Resource getResource(final byte resourceSchemaID, final int resourceID)
			throws ResPoolException {
		//[FEATURE_RESOURCE_POOL_START]//
		if (featureEnabled) {
			Resource resourceSchema = null;
			boolean isResourceFound = true;

			switch (resourceSchemaID) {
			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_URL:
				final URLResource URLResourceObj = new URLResource();
				isResourceFound = natGetGirgitURLSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						URLResourceObj);
				resourceSchema = URLResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_FONT:
				final FontResource FontResourceObj = new FontResource();
				isResourceFound = natGetGirgitFontSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						FontResourceObj);
				resourceSchema = FontResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_COLOR:
				final ColorResource ColorResourceObj = new ColorResource();
				isResourceFound = natGetGirgitColorSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						ColorResourceObj);
				resourceSchema = ColorResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_STRING:
				final StringResource StringResourceObj = new StringResource();
				isResourceFound = natGetGirgitStringSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						StringResourceObj);
				resourceSchema = StringResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_IMAGE:
				final ImageResource ImageResourceObj = new ImageResource();
				isResourceFound = natGetGirgitImageSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						ImageResourceObj);
				resourceSchema = ImageResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_SCREEN:
				final ScreenResource ScreenResourceObj = new ScreenResource();
				isResourceFound = natGetGirgitScreenSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						ScreenResourceObj);
				resourceSchema = ScreenResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP:
				final AnimationMapResource AnimationMapResourceObj = new AnimationMapResource();
				isResourceFound = natGetGirgitAnimationMapSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						AnimationMapResourceObj);
				resourceSchema = AnimationMapResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME:
				final AnimationSchemeResource AnimationSchemeResourceObj = new AnimationSchemeResource();
				isResourceFound = natGetGirgitAnimationSchemeSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						AnimationSchemeResourceObj);
				resourceSchema = AnimationSchemeResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_STYLE:
				final StyleResource StyleResourceObj = new StyleResource();
				isResourceFound = natGetGirgitStyleSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						StyleResourceObj);
				resourceSchema = StyleResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_GROUP:
				final GroupResource GroupResourceObj = new GroupResource();
				isResourceFound = natGetGirgitGroupSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						GroupResourceObj);
				resourceSchema = GroupResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_CONTEXT:
				final ContextResource ContextResourceObj = new ContextResource();
				isResourceFound = natGetGirgitContextSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						ContextResourceObj);
				resourceSchema = ContextResourceObj;
				break;

			case ResourceSchemas.RESOURCE_SCHEMA_CUSTOM:
				final CustomResource CustomResourceObj = new CustomResource();
				isResourceFound = natGetCustomSchemaResourceData(
						this.resourcePoolID, resourceSchemaID, resourceID,
						CustomResourceObj);
				resourceSchema = CustomResourceObj;
				break;

			default:
				throw new ResPoolException(ResPoolException.INVALID_SCHEMA_ID);
			}

			if (!isResourceFound) {
				throw new ResPoolException(ResPoolException.RESOURCE_NOT_FOUND);
			}

			return resourceSchema;
		} else
		//[FEATURE_RESOURCE_POOL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RESOURCE_POOL);
		}

	}

	public ColorPalette getColorPalette() throws ResPoolException {
		//[FEATURE_RESOURCE_POOL_START]//
		if (featureEnabled) {
			final ColorPalette PaletteObj = new ColorPalette();
			if (natGetPalette(this.resourcePoolID, PaletteObj) != JNI.OK) {
				throw new ResPoolException(ResPoolException.RESOURCE_NOT_FOUND);
			}
			return PaletteObj;
		} else
		//[FEATURE_RESOURCE_POOL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RESOURCE_POOL);
		}
	}

/*****************************************************************************/
/*                      Native declarations                                  */
/*****************************************************************************/

//[FEATURE_RESOURCE_POOL_START]//

	private static native void natRegisterResourcePoolUpdateListener(int resourcePoolID,Object resourcePoolUpdateHandlerObj);
	private static native void natDeregisterResourcePoolUpdateListener(int resourcePoolID,Object resourcePoolUpdateHandlerObj);
	private static native boolean natGetGirgitURLSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object URLResourceObj);
	private static native boolean natGetGirgitFontSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object FontResourceObj);
	private static native boolean natGetGirgitColorSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object ColorResourceObj);
	private static native boolean natGetGirgitStringSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object StringResourceObj);
	private static native boolean natGetGirgitImageSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object ImageResourceObj);
	private static native boolean natGetGirgitScreenSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object ScreenResourceObj);
	private static native boolean natGetGirgitAnimationMapSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object AnimationMapResourceObj);
	private static native boolean natGetGirgitAnimationSchemeSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object AnimationSchemeResourceObj);
	private static native boolean natGetGirgitStyleSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object StyleResourceObj);
	private static native boolean natGetGirgitGroupSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object GroupResourceObj);
	private static native boolean natGetCustomSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object CustomResourceObj);
	private static native int natGetPalette(int resourcePoolID, Object PaletteObj);
	private static native boolean natGetGirgitContextSchemaResourceData(int resourcePoolID, byte resourceSchemaID, int resourceID, Object ContextResourceObj);	
//[FEATURE_RESOURCE_POOL_END]//
}

