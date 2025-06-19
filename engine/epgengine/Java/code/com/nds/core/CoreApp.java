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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :   com.nds.core.Application.CoreApp object implementation
*  File Name           :  CoreApp.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.22  $$Author:   HallC  $$Date:   Dec 20 2004 15:08:24  $
*
******************************************************************************/

package com.nds.core;

import java.awt.Graphics;
import java.applet.AudioClip;
import java.net.URL;
import java.awt.Image;
import java.io.IOException;
import com.nds.core.event.CoreKeyEvent;

/**
 * A simple class frame - provides access to AWT style graphics etc - without having
 * a component or any other GUI objects.
 */

public abstract
class CoreApp
{
    /**
	 * Corresponds to legacy Engine type.
	 */
    public static final int LEGACY_ENGINE = 1;

	/**
	 * Corresponds to advanced Engine type.
	 */
    public static final int ADVANCED_ENGINE = 2;
 
	/**
	 * Corresponds to NETFLIX Engine type.
	 */
    public static final int NETFLIX_ENGINE = 4;


	private static native int natShowDocument( String url );
	private static native int natShowDocumentNew( String url, int engineType );
	private static native int natShowDocumentWithStartConfigObj( AppStartConfig startconfigobj,int engineType );

	private static native boolean natIsAppLaunchAllowed(String url, int engineType );

	/**
	 * Create an AWT Graphics() object which represents a portion of OSD screen #1
	 * (the visible OSD plane).
	 */
	public static
	Graphics getOnScreenGraphicsArea( int x, int y, int width, int height )
	{
		return new com.nds.core.awt.GraphicsImplementation( com.nds.core.awt.GraphicsImplementation.DEVICE_OSD1, x, y, width, height );
	}

	/**
	 * Create an AWT Image() object whose data is represented by a portion of OSD screen #2
	 * (the non-visible OSD plane).
	 */
	public static
	Image getOffScreenGraphicsArea( int x, int y, int width, int height )
	{
		return new com.nds.core.awt.ImageImplementation( x,y,width, height );
	}

	/**
	 * Create an AWT Image() object of the given dimensions.
	 */
	public static
	Image createImage( int width, int height )
	{
		return new com.nds.core.awt.ImageImplementation( width, height );
	}

	/**
	 * Create an AWT Image() object which represents the graphics-image as specified
	 * by the given binary data. Currently this supports PNG, BMP and DIB images.
	 */
	public static
	Image createImage( byte[] imageBinaryData, int offset, int length )
	{
		return new com.nds.core.awt.ImageImplementation( imageBinaryData, offset, length );
	}

	/**
	 * Create an AudioClip object from the given URL.
     *
     * @param   url     URL from which to load the audio clip
	 */
	public static
	AudioClip createAudioClip( URL url )
	{
		AudioClip rc = null;
		try
		{
			rc = new CoreAudio( url.toExternalForm() );
		} catch( IOException e )
		{
			rc = null;
		}
		return rc;
	}

	/**
	 * Create an AudioClip object from the given URL / name combination.
     *
     * @param   url     base URL path from which to load the audio clip
     * @param   name    path to file containing audio clip
	 */
	public static AudioClip createAudioClip(URL url, String name) {
		AudioClip rc = null;
		try {
			if (url == null) {
				rc = new CoreAudio(null, name);
			} else {
				rc = new CoreAudio(url.toExternalForm(), name);
			}
		} catch (IOException e) {
			rc = null;
		}
		return rc;
	}

	/**
	 * Create an AudioClip object from the given URL, in the given format.
     *
     * @param   url     URL from which to load the audio clip
     * @param   format  Format of audio file ({@link com.nds.core.CoreAudio#MPEG1_PES},
     *                  {@link com.nds.core.CoreAudio#MPEG2_PES}, or
     *                  {@link com.nds.core.CoreAudio#PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF}
     *                  -- but note that not all platforms support all these values)
	 */
	public static
	AudioClip createAudioClip( URL url, int format )
	{
		AudioClip rc = null;
		try
		{
			rc = new CoreAudio( url.toExternalForm(), format );
		} catch( IOException e )
		{
			rc = null;
		}
		return rc;
	}

	/**
	 * Create an AudioClip object from the given URL / name combination, in the
	 * given format.
	 * 
	 * @param url
	 *            base URL path from which to load the audio clip
	 * @param name
	 *            path to file containing audio clip
	 * @param format
	 *            Format of audio file ({@link com.nds.core.CoreAudio#MPEG1_PES}
	 *            , {@link com.nds.core.CoreAudio#MPEG2_PES}, or
	 *            {@link com.nds.core.CoreAudio#PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF}
	 *            -- but note that not all platforms support all these values)
	 */
	public static AudioClip createAudioClip(URL url, String name, int format) {
		AudioClip rc = null;
		try {
			if (url == null) {
				rc = new CoreAudio(null, name, format);
			} else {
				rc = new CoreAudio(url.toExternalForm(), name, format);
			}
		} catch (IOException e) {
			rc = null;
		}
		return rc;
	}

	/**
	 * Application hook, invoked when the application first starts.
     * Applications must provide an implementation of this method. The method will be
     * called by the system when starting the application. The application should perform
     * any initialisation necessary when this method is called.
     * <P>Note that the application should not define a <code>main</code> method as it will
     * not be executed. The <code>start</code> method is intended to replace <code>main</code>
	 */
	public
	abstract void start();

	/**
	 * Application hook, invoked when the application terminates.
     * Applications must provide an implementation of this method. The method will be
     * called by the system when stopping the application. The application should perform
     * any cleanup necessary when this method is called.
	 */
    public
	abstract void stop();

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
	/**
	 * Application hook, invoked when the application has to stop all drawings on the visible screen.
     * Applications should provide an implementation of this method. The method will be
     * called by the system when it wants the application to suspend any graphics operation on the visible screen.
     * Any graphical operations by the application after this notification will be lost.
     * The application can resume graphical operations on visible screen only after receiving show notification.
	 */
    public
	void hide()
	{
	}

	/** Application hook, invoked for the application to start displaying graphics.
	* Applications should provide an implementation of this method.
	* The method will be called by the system to inform the application to start graphics operations like
	* resolution setting, moving / resizing video, drawing text, images etc.
	* Any drawing operations performed by the application before this notification will be lost.
	*/
	 public
	void show()
	{
	}

	/** Application hook, invoked when the application has to pause.
	 * Applications can provide an implementation of this method.
	 * The method will be called by the system when it wants the application to transition to paused state.
	 * In paused state application should not do graphics, audio and video updates.
	 * Keys will not be posted to the application in the paused state.
	 */
    public
	void pause()
	{
	}

	/** Application hook, invoked when the application has to resume from pause state.
	  * Applications can provide an implementation of this method.
	  * The method will be called by the system when it wants the application to transition from paused to running state.
	  * Application can restart graphics, audio and video operations. Key notifications to the application will be resumed.
	*/
	 public
	void resume()
	{
	}


	/** Application hook, invoked when the 2nd application launch has failed. Scenario : Launch one application from another.
	  * Applications can provide an implementation of this method.
	  * The method will be called by the system when showDocument() is called to launch one application from another
	  * and the 2nd application launch fails.
	  * Return type and parameter reason are reserved for future use.
	  * @param reason  Reserved for future use (always 0)
	  * @return        Reserved for future use (always returns true)
	*/
	public
	boolean newAppLaunchNotify(int reason)
	{
		return true;
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
     * All the event-handling methods have at least one argument (the Event)
     * and return a boolean value.
     * The return value indicates whether the method completely handled the event.
     * The method should return true if it has completely
     * handled the event, otherwise it should return false.
     * If this method returns false, the system will route the event to the other registered event listeners.
     * If this method returns true, the event will not be routed any further.
     * <P>Note that if multiple listeners are registered on a single event then the decision to route the event any further
     * is taken based on the return of the last listener invoked by the system.
     * If all the event listeners return false, then the event is routed to other software modules like EPG.
     * <P>For Fusion: if the last event listener returns false, the system will NOT route the event
     * to any other software module (like EPG).
     * @param evt   awt event object {@link java.awt.Event}
     * @param key   equivalent to <code>Event.key</code>. Codes defined within {@link java.awt.Event} and {@link com.nds.core.STBEvent}.
     */
    public
	boolean keyDown(java.awt.Event evt, int key)
    {
        /* Return false by default to allow event to be routed */
        return false;
    }

    /**
     * All the event-handling methods have at least one argument (the Event)
     * and return a boolean value.
     * The return value indicates whether the method completely handled the event.
     * The method should return true if it has completely
     * handled the event, otherwise it should return false.
     * If this method returns false, the system will route the event to
     * overloaded handler keyDown(java.awt.Event evt, int key). 
     * If this method returns true, the event is not routed any further.
    * <P>For Fusion: return value is always assumed to be true.
     * <P>Note that this method allows to handle keys that are not defined in the AWT Event object.
     * This will be the first key handler that will be invoked by the system.
     * @see com.nds.core.event.CoreEventManager
     *
     * @param evt           AWT event object {@link java.awt.Event}
     * @param key           Equivalent to <code>Event.key</code>. Codes defined within {@link java.awt.Event} and {@link com.nds.core.STBEvent}.
     * @param coreKeyCode   The CORE key event that has occurred.
     */
    public
	boolean keyDown(java.awt.Event evt, int key, CoreKeyEvent coreKeyCode)
    {
        /* Return false by default to allow event to be routed */
        return false;
    }

    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Install a handler to receive new start page trigger URL's which are not received as
	 * part of a service tune operation.
	 *
	 * <p>There can only be one active default handler.</p>
	 *
	 * @param	l	New event handler object.
	 * @return	<code>true</code> if this handler replaces a previous setting, <code>false</code> if this is the first registered default handler.
	 */
	public static
	boolean installDefaultStartTriggerHandler( NewStartTriggerListener l )
	{
		return ServiceSelection.installDefaultStartTriggerHandler( l );
	}

//[FEATURE_IVG_START]//
    /**
     * Register a listener for iVG CA Status events
     *
     * @param   l   Event listener to register
     *
     * @return  <CODE>true</CODE> if this listener replaces a previously
     *          installed listener
     */
	public static
    boolean installIvgCaStatusEventHandler(com.nds.core.iVideoGuard.IVGCaStatusListener l)
	{
		return com.nds.core.iVideoGuard.IVGCaStatus.installCaStatusEventHandler(l);
	}
//[FEATURE_IVG_END]//

	/**
	 * Set the visible screen palette.
	 *
	 * <p>255 colors are definable. The remaining color entry is used internally
	 * and equates to fully transparent (IE RGBA = 0)</p>
     * <p>
     * The palette entry is int encoded as argb consisting of the alpha component
     * in bits 24-31, the red component in bits 16-23, the green component in bits 8-15,
     * and the blue component in bits 0-7.
     * </p>
	 *
	 * @param	palette		Array of upto 255 color entries. Each entry is encoded
	 *						as a 32bit RGBA value.
	 */
	public static
	void customPalette( int[] palette )
	{
		com.nds.core.daVinci.Canvas.customPalette( palette );
	}

	/**
	 * Set the visible screen palette.
	 *
	 * <p>255 colors are definable. The remaining color entry is used internally
	 * and equates to fully transparent (IE RGBA = 0)</p>
     * <p>
     * The palette entry is int encoded as argb consisting of the alpha component
     * in bits 24-31, the red component in bits 16-23, the green component in bits 8-15,
     * and the blue component in bits 0-7.
     * </p>
	 *
	 * @param	palette		Array of upto 255 color entries. Each entry is encoded
	 *						as a java.awt.Color object.
	 */
	public static
	void customPalette( java.awt.Color[] palette )
	{
		com.nds.core.daVinci.Canvas.customPalette( palette );
	}

	/**
	 * Restore the graphics palette to the original default. This default palette
	 * provides reasonable color matching using a scaled web-safe style palette at
	 * both 0% and 50% transparency.
	 */
	public static
	void defaultPalette()
	{
		com.nds.core.daVinci.Canvas.defaultPalette();
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    /**
     * Request the load of the application specified by the <code>url</code> supplied.
     *
     * <P>For Evolution, if this succeeds it will cause the current VM Engine session to terminate immediately.
     * No further code will be executed.</P>
     *
     * <P>When moving between different iTV Engines or loading a new VM application, the previous
     * application is held on the stack. Providing the previous application is still on the
     * dsmcc carousel for this service, that application will be relaunched on exit of the current application.
     * This concept of an Application Stack enables a history of up to 10 applications.</P>
     *
     * <P>For Fusion, if this succeeds it will cause the current application to terminate immediately.
     * If the tuned service does not contain an application, the current application continues execution.
     * If the application launch fails,  <code>newAppLaunchNotify</code> will be invoked by the system.
     * </P>
     *
     * @throws ShowFailedException if the application URL was invalid or there was insufficient space on the application stack
     * @throws ShowFailedException with exception id {@link com.nds.core.ShowFailedException#ADVANCED_HTMLENGINE_DISABLED}
     *              on attempting to launch an html application when only advanced engine is configured for the project
     *              but the advanced engine is not enabled for the user.
     */
    public void showDocument( URL url ) throws ShowFailedException
    {

	if(natIsAppLaunchAllowed(url.toString(), 0) != true)
	{
		throw new ShowFailedException(ShowFailedException.ADVANCED_HTMLENGINE_DISABLED);
	}

        // If this succeeds then VM Engine is aborted in the process so
        // nothing else is valid from this point.

        if( natShowDocument(url.toString()) != 0)
        {
            throw new ShowFailedException();
        }
		//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
        System.exit(0);
        //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    }
    /**
     * Request the load of the application specified by the <code>url</code> supplied.
     *
     * <P>If this succeeds it will cause the current VM Engine session to terminate immediately.
     * No further code will be executed.</P>
     *
     * <P>When moving between different iTV Engines or loading a new VM application, the previous
     * application is held on the stack. Providing the previous application is still on the
     * dsmcc carousel for this service, that application will be relaunched on exit of the current application.
     * This concept of an Application Stack enables a history of up to 10 applications.</P>
     * @param url
     *            URL to be launched.
     * @param engineType
     *            determines iTV engine selection, if multiple Engine are
     *            available for same application. <br>
     *            Engine Types are {@link com.nds.core.CoreApp#LEGACY_ENGINE} or
     *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.<br>
     *            Application developer should first check project configuration
     *            before trying to use
     *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.
     * 
     * @throws ShowFailedException
     *             if the selected iTV Engine type is not supported
     *             for the project
     * @throws ShowFailedException with exception id {@link com.nds.core.ShowFailedException#ADVANCED_HTMLENGINE_DISABLED}
     *              if iTV engine selected for launching application is {@link com.nds.core.CoreApp#ADVANCED_ENGINE},
     *              but the advanced engine is not enabled for the user.
     * @throws IllegalArgumentException
     *             if the application URL was invalid or if wrong Engine Type is
     *             passed 
     * @see com.nds.core.CoreApp#showDocument(URL)
     */
    public void showDocument( URL url, int engineType ) throws ShowFailedException,IllegalArgumentException
    {

        if ( ( url == null ) || ( engineType < CoreApp.LEGACY_ENGINE ) || ( engineType > CoreApp.ADVANCED_ENGINE ) )
        {
            throw new IllegalArgumentException();
        }

	if(natIsAppLaunchAllowed(url.toString(), engineType)  != true)
	{
		throw new ShowFailedException(ShowFailedException.ADVANCED_HTMLENGINE_DISABLED);
	}

        if( natShowDocumentNew(url.toString(),engineType) != 0)
        {
            throw new ShowFailedException();
        }
        System.exit(0);
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

   /**
     * Request the load of the application specified by the <code>AppStartConfig object</code> supplied.
     *
     * <P>If this succeeds it will cause the current VM Engine session to terminate immediately.
     * No further code will be executed.This API must be used when the URL has a query string contained in it.</P>
     *
     * <P>All the applications that are to be launched, gets stored in the Application stack.
     *       This concept of an Application Stack enables a history of up to 10 applications.
     *       The applications that are to be launched will be launched in LIFO manner after the exit of the current application. </P>
     * @param AppStartConfig
     *            this object contains the parameters that are required to start the application.
     *		     Find the AppStartConfig object here {@link com.nds.core.AppStartConfig}.
     * @param engineType
     *            determines iTV engine selection, if multiple Engine are
     *            available for same application. <br>
     *            Engine Types are {@link com.nds.core.CoreApp#LEGACY_ENGINE} or
     *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.<br>
     *            Application developer should first check project configuration
     *            before trying to use
     *            {@link com.nds.core.CoreApp#ADVANCED_ENGINE}.
     * @param AppStartConfig
     *            this object contains the parameters that are required to start the application.
     *		     Find the AppStartConfig object here {@link com.nds.core.AppStartConfig}.
     *
     * @throws ShowFailedException
     *             if the selected iTV Engine type is not supported
     *             for the project
     * @throws ShowFailedException with exception id {@link com.nds.core.ShowFailedException#ADVANCED_HTMLENGINE_DISABLED}
     *              if iTV engine selected for launching application is {@link com.nds.core.CoreApp#ADVANCED_ENGINE},
     *              but the advanced engine is not enabled for the user.
     * @throws IllegalArgumentException
     *             if the application URL was invalid or if wrong Engine Type is
     *             passed
     * @see com.nds.core.CoreApp#showDocument(URL)
     */
    public void showDocument( AppStartConfig startconfigobj,int engineType ) throws ShowFailedException,IllegalArgumentException
    {
        if (( startconfigobj.getURL() == null ) || ( engineType < LEGACY_ENGINE ) || ( engineType > ADVANCED_ENGINE ))
        {
            throw new IllegalArgumentException();
        }

	if(natIsAppLaunchAllowed(startconfigobj.getURL().toString(), engineType) != true)
	{
		throw new ShowFailedException(ShowFailedException.ADVANCED_HTMLENGINE_DISABLED);
	}

        if( natShowDocumentWithStartConfigObj(startconfigobj, engineType) != 0)
        {
            throw new ShowFailedException();
        }
        System.exit(0);
    }


    /**
     * Application hook, invoked for resident EPG application during
     * interactive launch.
     */
    public boolean freeze()
    {
        /*
         * Resident Applications should provide an implementation of this method.
         * The application should perform de-registration of the callbacks
         * registered with ENGINE.
         * USAGE: Project which enables the feature FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
         * Return false in case the implementation is not avaialable in JEPG
         */
        return false;
    }

    /**
     * Application hook, invoked for resident EPG application when it is
     * launched after interactive exit.
     */
    public boolean unFreeze()
    {
        /*
         * Resident Applications should provide an implementation of this method.
         * The application should perform re-registration of the callbacks
         * registered with ENGINE and required initialization for the application.
         * USAGE: Project which enables the feature FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
         * Return false in case the implementation is not avaialable in JEPG
         */
        return false;
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//


}

