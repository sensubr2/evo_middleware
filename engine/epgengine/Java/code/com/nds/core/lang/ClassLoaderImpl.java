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
 *  Task/Module Name    :  com.nds.core.lang.ClassLoaderImpl 
 *  File Name           :  ClassLoaderImpl.java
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
//[FEATURE_DYNAMIC_CLASS_LOADING_START]//
package com.nds.core.lang;

import com.nds.core.CoreFile;

/**
 * The <code>ClassLoaderImpl</code> is an implementation class ClassLoader
 *  
 */
public class ClassLoaderImpl extends ClassLoader {

	/**
	 * If the Fdr loading exceeds the max limit
	 */
	private static final int ERROR_EXCEEDS_FDR_LIMIT = -50;

	/**
	 * When there is no enough memory
	 */
	private static final int NO_MEMORY = -51;

	/**
	 * FDR format is unknown
	 */
	private static final int ERROR_UNKNOWN_FORMAT = -52;

	/**
	 * Any VM error
	 */
	private static final int VM_ERROR = -53;

	/**
	 * Invalid fdr handle
	 */
	private static final int INVALID_FDR_HANDLE = -54;

	/**
	 * If the fdr exceeds the max class count
	 */
	private static final int ERROR_EXCEEDS_CLASS_LIMIT = -55;

	/*
	 * ClassLoaderImpl Constructor
	 */
	protected ClassLoaderImpl() {
		/* Default constructor */
	}

	/**
	 * Loads the set of classes at run time from the given fdr file.
	 * 
	 * @see more com.nds.core.lang.ClassLoader
	 */
	public Object loadClasses(CoreFile coreFile) throws ClassLoaderException {

		if (coreFile == null) {
			throw new ClassLoaderException(
					ClassLoaderException.INVALID_PARAMETER);
		}

		final int ret = natLoadClasses(coreFile);

		if (ret < 0) {
			/* Handle the error cases */
			switch (ret) {
			case ClassLoaderImpl.VM_ERROR:
				throw new ClassLoaderException(ClassLoaderException.VM_ERROR);

			case ClassLoaderImpl.ERROR_EXCEEDS_FDR_LIMIT:
				throw new ClassLoaderException(
						ClassLoaderException.EXCEEDS_MAX_ALLOWED_FDR_LOADING);

			case ClassLoaderImpl.NO_MEMORY:
				throw new ClassLoaderException(
						ClassLoaderException.MEMORY_NOT_AVAILABLE);

			case ClassLoaderImpl.ERROR_UNKNOWN_FORMAT:
				throw new ClassLoaderException(
						ClassLoaderException.UNKNOWN_FORMAT);

			case ClassLoaderImpl.ERROR_EXCEEDS_CLASS_LIMIT:
				throw new ClassLoaderException(
						ClassLoaderException.ERROR_EXCEEDS_CLASS_LIMIT);
			default:
				break;
			}
		}

		return new Integer(ret);

	}

	/**
	 * Unloads the set of classes at runtime.
	 * 
	 * @see more com.nds.core.lang.ClassLoader
	 */
	public void unLoadClasses(Object fdrHandle) throws ClassLoaderException {

		if (fdrHandle == null) {
			throw new ClassLoaderException(
					ClassLoaderException.INVALID_PARAMETER);
		}

		final int ret = natUnloadClasses(((Integer) fdrHandle).intValue());

		if (ret < 0) {
			/* Handle the error cases */
			switch (ret) {
			case ClassLoaderImpl.VM_ERROR:
				throw new ClassLoaderException(ClassLoaderException.VM_ERROR);

			case ClassLoaderImpl.NO_MEMORY:
				throw new ClassLoaderException(
						ClassLoaderException.MEMORY_NOT_AVAILABLE);

			case ClassLoaderImpl.INVALID_FDR_HANDLE:
				throw new ClassLoaderException(
						ClassLoaderException.INVALID_FDR_HANDLE);
			default:
				break;
			}
		}
	}

	/* ****** Native methods ******* */
	private native static int natLoadClasses(CoreFile coreFile);

	private native static int natUnloadClasses(int fdrHandle);
}
//[FEATURE_DYNAMIC_CLASS_LOADING_END]//
