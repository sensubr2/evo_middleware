/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ParamBagImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;

public class ParamBagImpl implements ParamBag {

	private static final int PROPERTY_MASK_NONE = 0x00;

	/*
	 * Holds the param array.
	 */
	private String[] strParamArray;
	private int[] intParamArray;
	private long datasetHandle;

	/*
	 * Do not let application instantiate this object without params.
	 */
	private ParamBagImpl() {
		intParamArray = null;
		strParamArray = null;
		datasetHandle = MetadataManagerImpl.INVALID_HANDLE;
	}

	/**
	 * Constructor to set the parameters array passed by application.
	 * 
	 * @param params
	 *            Integer array constituting the parameter list.
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	protected ParamBagImpl(final int[] params) throws IllegalArgumentException,
			MetadataException {
		if (params == null) {
			throw new IllegalArgumentException();
		}
		int propertyMask = ParamBagImpl.PROPERTY_MASK_NONE;
		// Validate all parameters passed.
		for (int count = 0; count < params.length; count++) {
			if (((params[count] >= MetadataPropertyType.PROPERTY_BASE_CONTENT) && (params[count] <= MetadataPropertyType.PROPERTY_STAR_RATINGS))
					|| ((params[count] >= MetadataPropertyType.PROPERTY_OBJECT_ID) && (params[count] <= MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED))) {
				propertyMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			} else if (params[count] == MetadataPropertyType.PROPERTY_IMAGE_DATA) {
				propertyMask |= MetadataManagerImpl.IMAGE_CONTENT_PROPERTY;
			} else {
				propertyMask = ParamBagImpl.PROPERTY_MASK_NONE;
				break;
			}
		}
		if ((propertyMask == ParamBagImpl.PROPERTY_MASK_NONE)
				|| (propertyMask == (MetadataManagerImpl.RICH_METADATA_PROPERTY | MetadataManagerImpl.IMAGE_CONTENT_PROPERTY))) {
			throw new IllegalArgumentException();
		}
		this.intParamArray = params;
		this.strParamArray = null;

		// Create the param bag with MDM and cache the data set handle
		// in the java object.
		if (propertyMask == MetadataManagerImpl.RICH_METADATA_PROPERTY) {
//[FEATURE_RICH_METADATA_START]//
			final int retVal = natCreateParamBag();
			MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
//[FEATURE_RICH_METADATA_END]//
		}
	}

	/**
	 * Constructor to set the parameters array passed by application defined in
	 * {@link MetadataPropertyType} along with newly added properties added in
	 * the schema not present in {@link MetadataPropertyType}.
	 * 
	 * @param intParams
	 *            Integer array constituting the parameter list.
	 * @param strParams
	 *            String array for the newly added properties in the schema.
	 *            These string should follow <b><i>BASE_OBJECT_NAME:PROPERTY_NAME</i></b>
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	protected ParamBagImpl(final int[] intParams, final String[] strParams)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((intParams == null) || (strParams == null)) {
				throw new IllegalArgumentException();
			}

			// Validate all integer parameters passed.
			for (int count = 0; count < intParams.length; count++) {
				if ((intParams[count] < MetadataPropertyType.PROPERTY_BASE_CONTENT)
						|| ((intParams[count] > MetadataPropertyType.PROPERTY_CLASSIFICATION_ID_MAP) && (intParams[count] < MetadataPropertyType.PROPERTY_OBJECT_ID))
						|| (intParams[count] > MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED)) {
					throw new IllegalArgumentException();
				}
			}

			// Validate all parameters passed.
			for (int count = 0; count < strParams.length; count++) {
				if (strParams[count] == null) {
					throw new IllegalArgumentException();
				}
			}

			this.intParamArray = intParams;
			this.strParamArray = strParams;

			// Create the param bag with MDM and cache the data set handle
			// in the java object.
			final int retVal = natCreateParamBag();
			MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		} else
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/**
	 * Constructor to set the string parameters array passed by application
	 * added in the schema not present in {@link MetadataPropertyType}.
	 * 
	 * @param strParams
	 *            String array for the newly added properties in the schema.
	 *            These string should follow <b><i>BASE_OBJECT_NAME:PROPERTY_NAME</i></b>
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	protected ParamBagImpl(final String[] strParams) throws IllegalArgumentException,
			MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (strParams == null) {
				throw new IllegalArgumentException();
			}

			// Validate all parameters passed.
			for (int count = 0; count < strParams.length; count++) {
				if (strParams[count] == null) {
					throw new IllegalArgumentException();
				}
			}

			this.intParamArray = null;
			this.strParamArray = strParams;

			// Create the param bag with MDM and cache the data set handle
			// in the java object.
			final int retVal = natCreateParamBag();
			MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		} else
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/**
	 * The class finalizer. Implicitlty invoked by std VM when an object is 
	 * no longer required. 
	 */
	public void finalize() throws Throwable {
//[FEATURE_RICH_METADATA_START]//
		natDispose();

		/* As param bag is destroyed update the dataset handle to invalid value. */
		datasetHandle = MetadataManagerImpl.INVALID_HANDLE;
//[FEATURE_RICH_METADATA_END]//
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ParamBag#destroy()
	 */
	public void destroy() {
//[FEATURE_RICH_METADATA_START]//
		natDispose();

		/* As param bag is destroyed update the dataset handle to invalid value. */
		datasetHandle = MetadataManagerImpl.INVALID_HANDLE;
//[FEATURE_RICH_METADATA_END]//
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ParamBag#getIntParameters()
	 */
	public int[] getIntParameters() {
		return this.intParamArray;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ParamBag#getStringParameters()
	 */
	public String[] getStringParameters() {
		return this.strParamArray;
	}
//[FEATURE_RICH_METADATA_START]//
	/* Native methods. */
	private native int natCreateParamBag();
	private native void natDispose();
//[FEATURE_RICH_METADATA_END]//
}
