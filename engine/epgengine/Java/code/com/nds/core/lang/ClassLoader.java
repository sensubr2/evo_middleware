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
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  com.nds.core.lang.ClassLoader 
 *  File Name           :  ClassLoader.java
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

package com.nds.core.lang;

import com.nds.core.CoreFile;
import com.nds.core.FeatureNotSupportedException;


/**
 * The <code>ClassLoader</code> is a class which can be used to loads/unload
 * the new classes at runtime from the given FDR(K2 VM specific format file
 * which is a pre-linked version of all the classes) file.
 *  
 */
public abstract class ClassLoader {
	/**
	 * Instance of ClassLoaderImpl class
	 */
	private static ClassLoader _instance;

	/**
	 * Boolean value indicating whether the feature is enabled or not.
	 * True if enabled, false if disabled.
	 */
	public static final boolean featureEnabled = true;


	/**
	 * This is used to retrieve the only ClassLoader implementation.
	 * 
	 * @return the instance of the ClassLoader.
	 *         <p>
	 *         Note: subsequent calls to this method will return the same
	 *         instance
	 *         </p>
	 */
	public static ClassLoader getInstance() {
		//[FEATURE_DYNAMIC_CLASS_LOADING_START]//
		if (featureEnabled) {
			if (_instance == null) {
				_instance = new ClassLoaderImpl();
			}
			return _instance;
		} else
		//[FEATURE_DYNAMIC_CLASS_LOADING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DYNAMIC_CLASS_LOADING);
		}
	}

	/**
	 * Loads the set of classes at run time from the given fdr file.
	 * <p>
	 * Loaded classes will be unloaded only if the method unLoadClasses() is called
	 * or VM shuts down.
	 * </p>
	 * 
	 * @param coreFile
	 *            Loaded <code>core file</code> object of the FDR file opened
	 *            (FDR file opened from Network/Flash memory) which contain new
	 *            classes.
	 *            <p>
	 *            This method should be called from a file listener when the
	 *            <code>FileListener.FILE_ACQUIRED</code> bit of the
	 *            <code>flags</code> parameter of the
	 *            <code>fileStateChanged</code> in the applications file
	 *            listener is set (i.e. the file has been successfully
	 *            acquired).
	 *            </p>
	 * @return fdr handle for the FDR file loaded.
	 *         <p>
	 *         The same fdr handle should be used for unloading the classes using
	 *         method unLoadClasses().
	 *         </p>
	 * 
	 * @see com.nds.core.CoreFile
     *
	 * @throws ClassLoaderException
	 *             if the class loading fails
	 *
	 * @see com.nds.core.lang.ClassLoaderException
	 */
	public abstract Object loadClasses(CoreFile coreFile)
			throws ClassLoaderException;

	/**
	 * Unloads the set of classes at runtime from fdr file
	 * 
	 * @param fdrHandle
	 *            Fdr handle for the FDR file loaded successfully at runtime.
	 * 
	 * @throws ClassLoaderException
	 *             if the Fdr handle is not valid or if class unloading fails
	 */
	public abstract void unLoadClasses(Object fdrHandle)
			throws ClassLoaderException;

}