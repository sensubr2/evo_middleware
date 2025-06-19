/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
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
 *  File Name           :  ApplicationConfig.java
 *  Author              :  Mazahir Andaleeb
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

import java.awt.Rectangle;
import java.net.URL;

import com.nds.core.CoreApp;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.appstore.appinfo.ApplicationInfo;

/**
 * <p>
 * <code>ApplicationConfig</code> This class provides and interface for application
 * to be used while creating application. @link com.nds.core.appmgr.ApplicationManager.createApplication()
 * </p>
 */

public class ApplicationConfig
{
    /** Private fields */
//[FEATURE_OVERLAY_APP_START]//
    private Object appData;
    private ApplicationInfo appInfo;
    private URL url;
    private URL currentServiceUrl;
    private String urlData;
    private Rectangle inputWindow;
    private Rectangle outputWindow;
    private boolean forceCreate;
    private int engineType;

    private int MAX_RESOLUTION_HEIGHT;
    private int MAX_RESOLUTION_WIDTH;
//[FEATURE_OVERLAY_APP_END]//
	/**
	* Constructor to create ApplicationConfig instance for creating an application.
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
    public ApplicationConfig()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.url = null;
			this.setUrlData(null);
	        this.currentServiceUrl = null;
			this.forceCreate = false;
			this.appInfo = null;
			this.appData = null;
			this.engineType = CoreApp.LEGACY_ENGINE;
	                          this.inputWindow = null;
		            this.outputWindow = null;

		           this.MAX_RESOLUTION_HEIGHT = 576;
		           this.MAX_RESOLUTION_WIDTH = 720;
//[FEATURE_OVERLAY_APP_END]//
//[FEATURE_OVERLAY_APP_START]// && //[FEATURE_HDSUPPORT_START]//
		          this.MAX_RESOLUTION_HEIGHT = 720;
		          this.MAX_RESOLUTION_WIDTH = 1280;
//[FEATURE_OVERLAY_APP_END]// && //[FEATURE_HDSUPPORT_END]//
//[FEATURE_OVERLAY_APP_START]//
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

	/**
	* Method to set the url for ApplicationConfig.
	* If url is not set, url will be fetched from ApplicationInfo accosiated with ApplicationConfig.
	* If url and ApplicationInfo are not set, ApplicationManager.createApplication() will throw an exception.
	*
	* @param url
	*            <p>
	*            the url of the configuration file from which the applicaion
	*            has to launched Eg: "file:/overlayapp.xml" or
	*            "http:/10.201.72.242/overlayapp.xml"
	*            </p>
	*            (OR)
	*            <p>
	*            the url of the applicaion. In this case the default values are
	*            taken as overlay configuration parameters <br>
	*            Eg: "file:/index.htm"
	*            </p>
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
	public void setURL(URL url)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.url = url;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	* Method to set the url Data for ApplicationConfig.
	* If url Data is not set, then url Data will be fetched from ApplicationInfo associated with ApplicationConfig.
	* If url Data and ApplicationInfo are not set, ApplicationManager.createApplication() will throw an exception.
	*
	* @param urlData
	*            <p>
	*            The url Data contains, the type of source from which 
	*            Overlay Application is launched, along with or without pay-load
	*            data, which may also include launch URL String.
	*            </p>
	*            (OR)
	*            <p>
	*            the url of the application. In this case the default values are
	*            taken as overlay configuration parameters <br>
	*            Eg: "file:/index.htm"
	*            </p>
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
	public void setUrlData(String urlData)
	{
		//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.urlData = urlData;
		}
		else
		//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	* Method to set the current service url in ApplicationConfig.
	* If this URL is set by the EPG, the application control information(i.e., is application auto-start or 
	* user-triggered) in PAIT specific to this service is used while creating the application, 
	* else the default control information of the application is used from PAIT.
	*
	* @param url
	*            <p>
	*            the url of the current service on which the application is being launched.
	*            </p>
	*/
	public void setCurrentServiceURL(URL url)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
		    this.currentServiceUrl = url;
        }
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	* Method to set the forceCreate param for ApplicationConfig.
	*
	* @param forceCreate
	*            <p>
	*            whether to launch forcefully or not,If it is forceful, then
	*            independent of existing overlay application state, process the
	*            launch request.
	*            </p>
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
	public void setForceCreate(boolean forceCreate)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.forceCreate = forceCreate;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	* Method to set the ApplicationInfo param for ApplicationConfig.
	*
	* @param applicationInfo
	*           <p>
	*			the object contains the application related information that is present in PAIT.xml.
	*			@link com.nds.core.appstore.appinfo.ApplicationInfo
	*
	*           </p>
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
	public void setAppInfo(ApplicationInfo appInfo)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.appInfo = appInfo;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	* Method to set the appData param for ApplicationConfig.
	*
	* @param appData
	*           <p>
	*			A data object. This object can be queried by application using Application.getAppData()
	*			after launch or after status change for application.
	*
	*           </p>
	* @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	*/
	public void setAppData(Object appData)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.appData = appData;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Method to set the engine type, through which the iTV Engine will be
	 * selected.
	 *
	 *@param engineType
	 *            determines iTV engine selection, if multiple Engine are
	 *            available for same application. <br>
	 *            Engine Types are {@link com.nds.core.CoreApp#LEGACY_ENGINE} or
	 *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.<br>
	 *            Application developer should first check project configuration
	 *            before trying to use
	 *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void setEngineType(int engineType)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.engineType = engineType;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Method to set the input window dimension to be displayed on the screen from the
	 * actual application dimension.
	 * For ex., to display a part of the application.
	 * This dimension, if valid, overrides the default dimensions of the application.
	 * If the input window dimensions are out of bounds, IllegalArgumentException
	 * shall be thrown. Also, IllegalArgumentException shall be thrown if width/height
	 * passed is 0.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 *@param inputWindow
	 *            contains the actual dimensions of the application to be 
	 *            launched
	 */
	public void setGraphicsInputWindow(Rectangle inputWindow)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if((inputWindow.width > MAX_RESOLUTION_WIDTH) ||
			    (inputWindow.height > MAX_RESOLUTION_HEIGHT)||
			    (inputWindow.width <= 0) ||
			    (inputWindow.height <= 0))
			{
				throw new IllegalArgumentException("Illegal argument inputWindow to ApplicationConfig");
			}
			else
			{
				this.inputWindow = inputWindow;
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
	 * Method to set the output window dimension of the application depending on the current OSD resolution.
	 * This dimension, if valid, overrides any default output dimensions (if available)
	 * of the application. If the output window dimensions are out of bounds,
	 * IllegalArgumentException shall be thrown.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 *@param outputWindow
	 *            contains the modified dimensions, depending on the current 
	 *            OSD resolution, of the application to be launched.
	 */
	public void setGraphicsOutputWindow(Rectangle outputWindow)
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if((outputWindow.width > MAX_RESOLUTION_WIDTH) ||
			    (outputWindow.height > MAX_RESOLUTION_HEIGHT) ||
			    (outputWindow.width <= 0) ||
			    (outputWindow.height <= 0))
			{
				throw new IllegalArgumentException("Illegal argument inputWindow to ApplicationConfig");
			}
			else
			{
				this.outputWindow = outputWindow;
			}
              }
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}



	/** methods with default access - package level*/
    URL getURL()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
	        return this.url;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

	
	/**
	 * 
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 * @return the urlData. This may contain, the type of source from which 
	 *         Overlay Application is launched, along with or without pay-load
	 *         data, which may also include launch URL String.
	 */
	public String getUrlData()
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
	        return this.urlData;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}
	
    URL getCurrentServiceURL()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
    	    return this.currentServiceUrl;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

    boolean getForceCreate()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
	        return this.forceCreate;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

    ApplicationInfo getAppInfo()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
	        return this.appInfo;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

    Object getAppData()
    {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
	        return this.appData;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
    }

	int getEngineType()
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.engineType;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	Rectangle getGraphicsInputWindow()
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
		    return this.inputWindow;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	Rectangle getGraphicsOutputWindow()
	{
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
		    return this.outputWindow;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}
}
