/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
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
 *  File Name           :  ContentUtil.java
 *  Author              :  Shivesh Gupta
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.appbase;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.ContentUtilImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//

/**
 * The <code>ContentUtil</code> interface provides utility function that the application can
 * use to get the <code>Locator</code> objects.<br>
 * <p>
 * Application needs to pass <code>LocatorCreationParam</code> object to get a <code>Locator</code> object.<br>
 * This <code>Locator</code> object can be used for following cases:
 * <ul> 
 * <li>DVB Event Locator from CMDC source</li>
 * <li>VOD asset</li>
 * </ul>
 * </p>
 * <p>
 * <strong>Example: </strong>
 * <pre>
 * ContentUtil cu = ContentUtil.getContentUtil();
 * //Create <code>LocatorCreationParam</code> object locCreationParam with appropriate parameters
 * LocatorCreationParam locCreationParam = LocatorCreationParam.getLocatorCreationParam();
 * //contentId and contentInstanceId strings are received from server
 * locCreationParam.setContentId("programid://182068");
 * locCreationParam.setContentInstanceId("programid://182068");
 * locCreationParam.setLocType(Locator.LOCATOR_TYPE_DVB_EVENT);
 * locCreationParam.setOriginType(ContentOriginType.REMOTE_NETWORK);
 * Locator loc = cu.getLocator(locCreationParam);
 * //this loc object can be used to book a DVB Event.
 * </pre>
 * Similarly other Locator objects can be created.
 * </p>
 */
public abstract class ContentUtil {

	/**
	 * Default constructor
	 */
	protected ContentUtil(){
		/*For invocation by subclass constructors*/
	}

	/**
	 * Method to get the <code>ContentUtil</code> object.
	 *
	 * @return <code>ContentUtil</code> object.
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             If rich metadata feature is not supported
	 */
	public static ContentUtil getContentUtil() {
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new ContentUtilImpl();
		} else
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}		
	}

	/**
	 * This method gets <code>Locator</code> object from <code>LocatorCreationParam</code> object.
	 * @param locCreationParam {@link LocatorCreationParam}
	 * @throws IllegalArgumentException
	 *             If locCreationParam is null.
	 * @throws ContentUtilException
	 *             If <code>Locator</code> object couldn't be returned due to some error.
	 */
	public abstract Locator getLocator(LocatorCreationParam locCreationParam) throws ContentUtilException;
}
