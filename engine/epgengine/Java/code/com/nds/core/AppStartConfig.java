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
 *  Task/Module Name    :  com.nds.core.AppStartConfig object implementation
 *  File Name           :  AppStartConfig.java
 *  Author              :  Vinay Majety
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   vinaym  $$Date:   Oct 12 2011 11:53:00  $
 *
 ******************************************************************************/

package com.nds.core;

import java.net.URL;

/**
 * The <code>AppStartConfig</code> is a class that represents the application start  configuration for
 * the <code>showDocument() of CoreApp.</code>.
 */
public class AppStartConfig {


/*Keep these values in sync with APPMGR_CONTENT_TYPE_* defined ina ppmgr.h*/

/**
 * Indicating application type UnKnown.
 */
	public static final int APPLICATION_TYPE_UNKNOWN = 0;
/**
 * Indicating application type HTML.
 */
	public static final int APPLICATION_TYPE_HTML = 1;
/**
 * Indicating application type JAVA.
 */
	public static final int APPLICATION_TYPE_JAVA = 8;



	/** Private fields */
	private URL url;
	/*for using url at native layer*/
	private String nat_string_url;
	private String appName;
	private int applicationType;


     /**
      * Constructor to create AppStartConfig instance.
      * applicationType will be by default initialized to {@link AppStartConfig#APPLICATION_TYPE_UNKNOWN}.
      */
    public AppStartConfig()
    {
        this.url 				= null;
        this.applicationType 	= APPLICATION_TYPE_UNKNOWN;
        this.appName 		= null;
    }

    /**
     * Sets the URL that was provided by the application.
     *
     * @param   url    The URL of the application to be launched.
     */
    public void setURL(URL url)
    {
	this.url = url;
	nat_string_url = url.toString();
    }



    /**
     * Sets the type of the application that is to be launched by URL provided.
     * If the application to be launched is of type JAVA and the URL contains query string, it is mandatory to set the application name using setAppName() API.
     * By default, the application type to be launched is set to APPLICATION_TYPE_HTML.
     * @param   applicationType The type of the application.
     *            Applicatin Type is either {@link AppStartConfig#APPLICATION_TYPE_HTML} or
     *            {@link AppStartConfig#APPLICATION_TYPE_JAVA}.<br>
     */
    public void setApplicationType(int applicationType)
    {
 	 this.applicationType = applicationType;
    }


    /**
     * Sets the name of the application to be launched using the URL.
     * This is required if the application is of type JAVA and the URL contains a query string for the server.
     * @param   appName    The name of the application.
     */
    public void setAppName(String appName)
    {
         this.appName = appName;
    }

    /**
     * Gets the URL that was set by the application.
     *
     * @return   URL of the application to be launched, or null if not set by the application.
     */
    public URL getURL()
    {
        return this.url;
    }



    /**
     * Gets the type of the application that is to be launched by the URL provided by the caller application.
     *
     * @return   The  Type of application that was set by the application.(APPLICATION_TYPE_HTML/APPLICATION_TYPE_JAVA).
     */
    public int getApplicationType()
    {
        return this.applicationType;
    }

    /**
     * Gets the name of application to launched using URL, as set by the caller application.
     *
     * @return  The name of the application,null if not set by the application.
     */
    public String getAppName()
    {
        return this.appName;
    }

}
