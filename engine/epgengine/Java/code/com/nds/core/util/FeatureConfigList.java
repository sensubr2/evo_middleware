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
 *  Project Name        		:  NDS Core EPG Engine
 *  Task/Module Name    	:  com.nds.core.util
 *  File Name           		:  FeatureConfigList.java
 *  Author              			:  Riteshg
 *  Originated          		:
 *  Description			:
 *
 ******************************************************************************/
 
package com.nds.core.util;

import com.nds.epg.appbase.JNI;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.buildconfig.BuildConfig;

/**
 * This class <code>FeatureConfigList</code> is for Creating the XDEBUG feature 
 * list at runtime. This list will contain the FeatureConfig objects. In each of the object,
 * it contains their corresponding feature name and state. Application will access
 * this list to display the list of features and their states. Application can access
 * a particular object in the list and control it's feature name and state.
 *
 */
public class FeatureConfigList extends ListImpl {

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//

	private int listSize = 0;

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
	
	/**
	 * protected constructor, list can be obtained through this constructor.
	 *
	 * @throws ObjectNotCreatedException
	 *             In case Xdebug Feature Config List could not be obtained.
	 */
	protected FeatureConfigList()
		throws ObjectNotCreatedException {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {

			int ret = JNI.ERROR;
			ret = natCreateDebugFeatureConfigList(this);
			if (ret != JNI.OK) {
				throw new ObjectNotCreatedException(
						ObjectNotCreatedException.NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY);
			}
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public boolean add(final Object object) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"add operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public void add(final int index, final Object object) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"add operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public boolean contains(final Object object) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"contains operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public void destroy() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"destroy operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public Object set(int index, Object object) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			int ret = JNI.ERROR;

			final FeatureConfig featureConfig = new FeatureConfig();

			if (object == null) {
				throw new NullPointerException();
			}

			if (index < 0 || index >= this.listSize) {
				throw new IndexOutOfBoundsException("Invalid Index");
			}

			if ((object instanceof FeatureConfig) != true) {
				throw new ClassCastException();
			}

			ret = natSetDebugFeatureConfig(index, (FeatureConfig) object, featureConfig);

			return (FeatureConfig) featureConfig;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public Object remove(final int index) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"remove operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public boolean remove(final Object object) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"remove operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public boolean removeAll() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
					"removeAll operation is not supported on read only list");
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public Object get(int index) throws IndexOutOfBoundsException {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			if(index < 0 || index > this.listSize){
				throw new IndexOutOfBoundsException("Invalid Index");
			}
			
			FeatureConfig featureConfig = new FeatureConfig();
			
			natGetDebugFeatureConfig(index, featureConfig);
			return featureConfig;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	public int size() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			return this.listSize;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
	 //Native API
	 private static native int natCreateDebugFeatureConfigList(FeatureConfigList featureList);
	 private static native int natGetDebugFeatureConfig(int index, FeatureConfig featureConfig);
	 private static native int natSetDebugFeatureConfig(int index, FeatureConfig inputFeatureConfig, FeatureConfig outputFeatureConfig);
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
}

