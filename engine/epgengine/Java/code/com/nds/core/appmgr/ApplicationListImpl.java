/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  ApplicationListImpl.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Satisha  $$Date:   Jun 02 2009 15:32:58  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.FeatureNotSupportedException;

public class ApplicationListImpl extends ListImpl implements ApplicationList {
//[FEATURE_OVERLAY_APP_START]//
	private int size = 0;

	private Application[] appList = null;
//[FEATURE_OVERLAY_APP_END]//

	/**
	 * Default constructor.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public ApplicationListImpl(ApplicationFilter filter) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			// Create the Application list.
			size = natGetApplicationListSize(filter);
			if (size != 0) {

				appList = new Application[size];

				for (int i = 0; i < size; i++) {
					appList[i] = new Application();
				}
				if (this.appList != null) {
					// get the native data.
					natGetApplicationList(this.appList, 0, size, filter);
				}
			}
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public Object get(int index) throws IndexOutOfBoundsException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (index < 0 || index >= this.size) {
				throw new IndexOutOfBoundsException("Invalid Index");
			}

			if (this.appList != null) {
				return appList[index];
			} else {
				return null;
			}
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public int size() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.size;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	public boolean add(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void add(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean contains(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object remove(int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean remove(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object set(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * **************** Native functions ****************
	 */

//[FEATURE_OVERLAY_APP_START]//
	/*
	 * Gets the number of applications running
	 */
	private static native int natGetApplicationListSize(ApplicationFilter filter);

	/*
	 * Gets the list of applications running
	 */
	private static native boolean natGetApplicationList(Application appObj[],
			int start, int end, ApplicationFilter filter);
//[FEATURE_OVERLAY_APP_END]//
}