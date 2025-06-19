//[FEATURE_IFCC_START]//
/****************************************************************************
 *  Copyright (c) 2014  : Cisco Systems Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Systems Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.daVinci.imagedecoder
 *  File Name           :  ImageDecodeRequestInfo.java
 *  Author              :  Sunil Sasanapuri
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.daVinci.imagedecoder;

import java.net.URL;

/**
 * <p>
 * <code>ImageDecodeRequestInfo</code> is an class to represent the canvas
 * object attributes.
 * </p>
 *
 * <p>
 * <code>ImageDecodeRequestInfo</code> class provides the methods for setting
 * the canvas attributes for which the canvas has to be created.
 * </p>
 */
public class ImageDecodeRequestInfo {
	/* To store the data(URL/Corefile/byte[]) set by the Application */
	private Object data;
	/* To store the width set by the Application */
	private int width;
	/* To store the height set by the Application */
	private int height;
	/* To store the cachePriority set by the Application */
	private int cachePriority;
	/* To store the cachePartition set by the Application */
	private int cachePartition;
	/* To store the type of the data set by Application */
	private int dataType;

	/* URL object data type is set by application */
	private static final int URL_OBJECT_DATA = 0x0001;

	/* CoreFile object data type is set by application */
	private static final int CORE_FILE_DATA = 0x0002;

	/* Byte Array object data type is set by application */
	private static final int BYTE_ARRAY_DATA = 0x0003;

	/**
	 * This method will return proper object only if set previously using
	 * setData() function. Hence this is not a mandatory function call and this
	 * will be set only if Application has set the value previously.
	 *
	 * @return Object
	 */
	public Object getData() {
		return data;
	}

	/**
	 * Method to set URL/CoreFile/Byte[] object to query data for Image Canvas.
	 * This property will be used if Application wants to create canvas
	 *
	 * @param Object
	 *
	 * @throws IllegalArgumentException
	 *             1. if string object is null. <br>
	 *             2. if the object set is other than URL/CoreFile/Byte[].
	 */
	public void setData(final Object data) {
		if (data == null) {
			throw new IllegalArgumentException();
		}
		if (data instanceof URL) {
			this.dataType = URL_OBJECT_DATA;
			this.data = data.toString();
		} else if (data instanceof com.nds.core.CoreFile) {
			this.dataType = CORE_FILE_DATA;
			this.data = data;
		} else if (data instanceof byte[]) {
			this.dataType = BYTE_ARRAY_DATA;
			this.data = data;
		} else {
			throw new IllegalArgumentException();
		}
	}

	/**
	 * This method will return proper width only if set previously using
	 * setWidth() function. Hence this is not a mandatory function call and this
	 * will be set only if Application has set the value previously.
	 *
	 * @return width
	 */
	public int getWidth() {
		return width;
	}

	/**
	 * Method to set the width for scaling the Image Canvas. This property will
	 * be used if Application wants to create canvas
	 *
	 * @param width
	 *
	 * @throws IllegalArgumentException
	 *             if width is negative values.
	 */
	public void setWidth(final int width) {
		if (width < 0) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		this.width = width;
	}

	/**
	 * This method will return proper height only if set previously using
	 * setHeight() function. Hence this is not a mandatory function call and
	 * this will be set only if Application has set the value previously.
	 *
	 * @return height
	 */
	public int getHeight() {
		return height;
	}

	/**
	 * Method to set the height for scaling the Image Canvas. This property will
	 * be used if Application wants to create canvas
	 *
	 * @param height
	 *
	 * @throws IllegalArgumentException
	 *             if height is negative values.
	 */
	public void setHeight(final int height) {
		if (height < 0) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		this.height = height;
	}

	/**
	 * This method will return proper cache priority only if set previously
	 * using setCachePriority() function. Hence this is not a mandatory function
	 * call and this will be set only if Application has set the value
	 * previously.
	 *
	 * @return cachePriority
	 */
	public int getCachePriority() {
		return cachePriority;
	}

	/**
	 * Method to set the cache priority for Image Canvas. This property will be
	 * used if Application wants to create canvas
	 *
	 * @param cachePriority
	 *
	 * @throws IllegalArgumentException
	 *             if cache priority is negative values.
	 */
	public void setCachePriority(final int cachePriority) {
		if (cachePriority < 0) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		this.cachePriority = cachePriority;
	}

	/**
	 * This method will return proper cache partition only if set previously
	 * using getCachePartition() function. Hence this is not a mandatory
	 * function call and this will be set only if Application has set the value
	 * previously.
	 *
	 * @return cachePartition
	 */
	public int getCachePartition() {
		return cachePartition;
	}

	/**
	 * Method to set the cache memory partition for Image Canvas. This property
	 * will be used if Application wants to create canvas.
	 *
	 * @param cachePartition
	 *
	 * @throws IllegalArgumentException
	 *             if cachePartition is negative values.
	 */
	public void setCachePartition(final int cachePartition) {
		if (cachePartition < 0) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		this.cachePartition = cachePartition;
	}

}
//[FEATURE_IFCC_END]//
