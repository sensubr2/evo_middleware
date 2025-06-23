/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.appbase
 *  File Name           :  LocatorCreationParam.java
 *  Author              :  Shivesh Gupta
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.appbase;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.LocatorCreationParamImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//

/**
 * The <code>LocatorCreationParam</code> contains information for creating Locators.<br>
 * <p>
 * <h5>Application needs to set the following as applicable:</h5>
 * <ol>
 * <li>contentID.</li>
 * <li>contentInstanceID.</li>
 * <li>otherIdentifier.</li>
 * <li>originType.</li>
 * <li>locatorType.</li>
 * </ol>
 * </p>
 */

public abstract class LocatorCreationParam {

	/**
	 * Default constructor
	 */
	protected LocatorCreationParam() {
		/*For invocation by subclass constructors*/
	}

	/**
	 * Method to get the <code>LocatorCreationParam</code> object
	 *
	 * @return <code>LocatorCreationParam</code> object.
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             If rich metadata feature is not supported
	 */
	public static LocatorCreationParam getLocatorCreationParam() {
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new LocatorCreationParamImpl();
		} else
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}		
	}

	/**
	 * Method to get the content id stored earlier using {@link #setContentId(String)} method.
	 * @return contentId which was set earlier using {@link #setContentId(String)} method.
	 * if nothing was set earlier, null is returned.
	 */
	public abstract String getContentId();

	/**
	 * Method to get the content instance id stored earlier using {@link #setContentInstanceId(String)} method.
	 * @return content instance id which was set earlier using {@link #setContentInstanceId(String)} method.
	 * if nothing was set earlier, null is returned.
	 */
	public abstract String getContentInstanceId();

	/**
	 * Method to get the locator type set earlier using {@link #setLocType(int)} method.
	 * @return  locator type which was set earlier using {@link #setLocType(int)} method.
	 * if nothing was set earlier, {@link Locator.LOCATOR_TYPE_UNKNOWN} is returned.
	 */
	public abstract int getLocType();

	/**
	 * Method to get the origin type set earlier using {@link #setOriginType(int)} method.
	 * @return origin type which was set earlier using {@link #setOriginType(int)} method.
	 * if nothing was set earlier, {@link com.nds.core.content.ContentOriginType.LOCAL} is returned.
	 */
	public abstract int getOriginType();

	/**
	 * Method to get the Other Identifer stored earlier using {@link #setOtherIdentifier(String)} method.
	 * @return Other Identifier string
	 * 		if nothing was set earlier, null is returned.
	 */
	public abstract String getOtherIdentifier();
	
	/**
	 * This method sets content Id.
	 * @param contentId
	 *             contentId string received from server
	 * @throws IllegalArgumentException if contentId is null
	 */
	public abstract void setContentId(String contentId);

	/**
	 * This method sets content instance Id.
	 * @param contentInstanceId
	 *             contentInstanceId string received from server
	 * @throws IllegalArgumentException if contentInstanceId is null
	 */
	public abstract void setContentInstanceId(String contentInstanceId);

	/**
	 * This method sets locator type.
	 * @param locType 
	 *            for valid values refer constants defined in {@link Locator}
	 * @throws IllegalArgumentException if locType is invalid
	 */
	public abstract void setLocType(int locType);

	/**
	 * This method sets origin type.
	 * @param originType 
	 *            for valid values refer {@link com.nds.core.content.ContentOriginType}
	 * @throws IllegalArgumentException if originType is invalid
	 */
	public abstract void setOriginType(int originType);

	/**
	 * This method sets Other Identifier.
	 * 
	 * Note: This string would not be interpreted by MW and would be sent to server as it is.
	 * 
	 * @param otherIdentifier
	 *             Other Identifier string. Application can form this string as per the requirement.
	 * @throws IllegalArgumentException if otherIdentifier is null
	 */
	public abstract void setOtherIdentifier(String otherIdentifier);
}
