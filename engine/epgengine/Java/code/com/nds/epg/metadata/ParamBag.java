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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  ParamBag.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ParamBag</code> interface provides application with flexibility of
 * setting the property identifiers in which they are interested in.
 * 
 * <p>
 * Application need to pass the array of properties in which they are interested
 * in as an input to get the param bag object. Property that application can
 * pass are present in {@link MetadataPropertyType}. <br>
 * <strong>For Example:</strong>
 * 
 * <pre>
 * // If application is interested in getting only base properties, credit list and
 * // synopsis, then:
 * int[] paramArr = new int[3];
 * paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
 * paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
 * paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
 * ParamBag paramBag = MetadataManager.getInstance().createParamBag(paramArr);
 * </pre>
 * 
 * <strong>NOTE: </strong>Param bag created once cannot be updated again. If
 * application need to update the property set, application have to create a new
 * param bag object and set the property set in it.<br>
 * Param bag will be destroyed when finalizer is called by the garbage collector
 * if not called explicitly by application.
 * </p>
 * 
 */
public interface ParamBag {

	/**
	 * Method to get the integer parameters array stored in the
	 * <code>ParamBag</code>, by a previous call to {@link #ParamBag(int[])}
	 * or {@link #ParamBag(int[], String[])}
	 * 
	 * @return the intParamArray
	 */
	public int[] getIntParameters();

	/**
	 * Method to get the string parameters array stored in the
	 * <code>ParamBag</code>, by a previous call to
	 * {@link #ParamBag(int[], String[])} or {@link #ParamBag(String[])}
	 * 
	 * @return the strParamArray
	 */
	public String[] getStringParameters();
	
	/**
	 * Method to destroy the created <code>ParamBag</code>.
	 * 
	 * <b>NOTE:</b> This is a mandatory call that need to be called by
	 * application when ParamBag is no more required by application. As number
	 * of ParamBag are limited, if a ParamBag is not destroyed, the resources
	 * allocated will not be freed and hence further ParamBag creation may fail.
	 */
	public void destroy();
}
