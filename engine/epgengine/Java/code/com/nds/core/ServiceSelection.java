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
*  Task/Module Name    :  com.nds.core.ServiceSelection object implementation
*  File Name           :  ServiceSelection.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   gibsonw  $$Date:   Sep 29 2003 10:25:08  $
*
******************************************************************************/

package com.nds.core;

import java.net.*;

/**
 * <p>Basic methods for providing channel tuning support.</p>
 *
 * <p>This class provides functionality we currently use. There is no standard
 * for such a simple level of access - hence the custom NDS class implementation.
 * </p>
 *
 * <h3>Test Application : Example Source</h3>
 *
 * <p><code><pre>
 * import com.nds.core.*;
 * import java.net.*;
 * import java.awt.*;
 *
 * public class ServiceTest extends CoreApp implements ServiceSelectionListener
 * {
 *     private Rectangle r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
 *     private Graphics g = getOnScreenGraphicsArea(r.x, r.y, r.width, r.height);
 *
 *     private String service1 = new String("dvb://A1.1.3EB");
 *     private String service2 = new String("dvb://A1.1.3EC");
 *     private String service3 = new String("dvb://A1.1.3E8");
 *
 *     public void start()
 *     {
 *         VideoPlane.enable();
 *         g.setColor(new Color(200, 100, 50, 100));
 *         g.fillRect(r.x, r.y, r.width, r.height);
 *
 *         System.out.println("Service selection application");
 *         System.out.println("Press 1 to tune to " + service1);
 *         System.out.println("Press 2 to tune to " + service2);
 *         System.out.println("Press 3 to tune to " + service3);
 *         System.out.println("Current service is " + ServiceSelection.getCurrentServiceAsDVB());
 *     }
 *     This method is not supported in Fusion.
 *     public boolean serviceSelected( URL base )
 *     {
 *         System.out.println("Service selected. Service has data (" + base.toExternalForm() + ")");
 *         return true;
 *     }
 *     This method is not supported in FUSION.
 *     public boolean serviceSelectedURLTimeout()
 *     {
 *         System.out.println("Service selected but no start trigger received within specified timeout");
 *         return true;
 *     }
 *
 *     public boolean serviceSelected()
 *     {
 *         System.out.println("Service selected. Service has no data.");
 *         return true;
 *     }
 *
 *     public boolean serviceNotSelected()
 *     {
 *         System.out.println("Service selection failed");
 *         return true;
 *     }
 *
 *     private void doServiceTest( String url, int timeout )
 *     {
 *         System.out.println("Current service = " + com.nds.core.ServiceSelection.getCurrentServiceAsDVB() + "\r\n" );
 *         System.out.println("Tune request for " + url + " (" + timeout + " sec data timeout)");
 *
 *         boolean tuning = false;
 *         try
 *         {
 *             tuning = ServiceSelection.tuneToDVBService(url, timeout, this);
 *         }
 *         catch(BadServiceException e)
 *         {
 *             System.out.println("Bad DVB URL string");
 *         }
 *         if (tuning)
 *         {
 *             System.out.println("Tuning...");
 *         }
 *         else
 *         {
 *             System.out.println("Tuning failed. Either we are already on the requested service or we are in the process of tuning.");
 *         }
 *     }
 *
 *     public boolean keyDown(java.awt.Event evt, int key)
 *     {
 *         boolean bHandled = true;
 *
 *         switch(key)
 *         {
 *             case STBEvent.ONE:
 *                 doServiceTest(service1, 10);
 *                 break;
 *             case STBEvent.TWO:
 *                 doServiceTest(service2 ,1);
 *                 break;
 *             case STBEvent.THREE:
 *                 doServiceTest(service3, 5);
 *                 break;
 *             default:
 *                 bHandled = false;
 *                 break;
 *         }
 *         return bHandled;
 *     }
 *
 *     public void stop()
 *     {
 *     }
 * }
 * </pre></code></p>
 *
 */

public
class ServiceSelection
{
    /* dvb://network_id.[ts_id].service_id */

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//

    /**
    * For no mounting of data carousel
    */

   public static final int MOUNT_TYPE_NONE = 0;

    /**
    * For mounting of data carousel.
    * Data component tag can be specified part of the URL, else default data component tag will be used.
    */

   public static final int MOUNT_TYPE_DATA_CAROUSEL = 1;

    /**
    * For remounting to originating iAPP data carousel.
    * Should tune to the originating service also.
    */
   public static final int MOUNT_TYPE_REMOUNT_DATA_CAROUSEL = 2;
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    private static
    boolean     tuningInProgress            =   false;

    private static
    ServiceSelectionListener    selListener =   null;

    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    private static
    NewStartTriggerListener     defaultTriggerListener  =   null;
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    private static
    String getStartURL()
    {
        String rc = null;
        final int s = getStartURL( null );
        if ( s != -1 )
        {
        	final byte[] a = new byte[ s + 1 ];
            getStartURL( a );
            rc = new String( a, 0, s );
        }
        return rc;
    }

    private static
    URL toURL( String url )
    {
        URL rc = null;
        if ( url != null )
        {
            try
            {
                rc = new URL( url );
            } catch( MalformedURLException e )
            {
                rc = null;
            }
        }
        return rc;
    }

    static
    class EventHandler
    {
        void    serviceSelectEvent( int status )
        {
            boolean handled = false;

            if ( selListener != null )
            {
                switch( status )
                {
                case 0:
                    handled = selListener.serviceNotSelected();
                    break;
                case 1:
                    handled = selListener.serviceSelected();
                    break;
				//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
                case 2:
                    String str = getStartURL();
                    if ( str != null )
                    {
                    	final int i = str.lastIndexOf('/');
                        if ( i != -1 )
                        {
                            str = str.substring( 0, i+1 );
                        }
                    }
                    handled = selListener.serviceSelected( toURL(str) );
                    break;
                case 3:
                    handled = selListener.serviceSelectedURLTimeout();
                    break;
				//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
				default:
					break;
                }
                selListener = null;     /* Remove this to get more than one event. Ie timeout, then start url */
            }
            //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            if ( (handled == false) && ( status == 2 ) && ( defaultTriggerListener != null ) )
            {
                handled = defaultTriggerListener.newStartURLReceived( toURL( getStartURL() ) );
            }
            //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
            setEventHandlerReturn( handled );
			//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            if (defaultTriggerListener == null)
            {
                setCallback(null);
                handler = null;
            }
			//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
        }

		protected EventHandler() {
			/* Default Constructor */
		}
    }

    private static EventHandler     handler =   null;

    private native static void      setCallback( EventHandler e );
    private native static void      setEventHandlerReturn( boolean res );

    private native static boolean   tuneToDVBURL( byte[] url_bytes, int urlTimeOut, boolean trackLastTunedService, int mountCarouselType );
    private native static void      getCurrentService( Integer network, Integer transport, Integer service );
    private native static int       getStartURL( byte[] array );

    // *****************************************************
    // SK 240303 Now redundant but left for compatibility
    //           ensures that nativegen keeps the native interface for pre 2.0.7
    //           builds.
    private native static boolean   tuneToService( int network, int transport, int service, int urlTimeOut, boolean trackLastTunedService );
    // *****************************************************

	private static String makeDVBHex(Integer i) {
		String rc = Integer.toString(i.intValue(), 16);
		while (rc.length() < 4) {
			rc = "0" + rc;
		}
		return rc;
	}

    /**
     * <P>
     * Attempt to tune to the TV service given in a DVB format URL.
     * This URL must comply with the following BNF specification that describes a subset of
     * the full DAVIC DVB URL format:
     * </P>
     *
     * <CODE>
     * dvb_url = dvb_scheme ":" dvb_hier_part<BR>
     * dvb_scheme = "dvb"<BR>
     * dvb_hier_part = dvb_net_path<BR>
     * dvb_net_path = "//" dvb_entity<BR>
     * dvb_entity = dvb_service | dvb_service_component<BR>
     * dvb_service = dvb_service_without_event<BR>
     * dvb_service_component = dvb_service_without_event "." component_tag_set<BR>
     * dvb_service_without_event = original_network_id "." [transport_stream_id] "." service_id<BR>
     * component_tag_set = component_tag * ( "&" component_tag )<BR>
     * component_tag = hex_string
     * </CODE>
     *
     * <P>
     * The following example DVB URL refers to Service ID 1001 on Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9
     * </CODE>
     *
     * <P>
     * Note that:
     * </P>
     * <UL>
     * <LI>Multiple components (such as audio, video and interactive) can be specified in any
     * order in the DVB URL
     * <LI>Component tag IDs are specific to a broadcaster's head end equipment.
     * <LI>It is possible to tune to specific components only if they are part of the
     * service being tuned to
     * <LI>To refer to a component on the currently tuned service you can use:
     * dvb://0.0.0.component_tag i.e. setting the network ID, transport stream ID and service
     * ID to a value of 0 to refer to their values for the currently tuned service.  This is
     * equivalent to using dvb://...component_tag, however the preferred format is
     * dvb://0.0.0.component_tag.
     * <LI>A restriction in specifying DVB URLs is that currently only a maximum of two
     * component tags can be specified per DVB URL. For Fusion: this restriction does not apply.
     * </UL>
     *
     * <P>
     * The following example DVB URL refers to component tags 6 and 45 on Service ID 1001,
     * Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9.6&45
     * </CODE>
     *
     * @param   url         DVB format URL to attempt to tune to.
     * @param   urlTimeout  Maximum number of seconds to wait for the start URL after tuning
     *                      was successful. If after this time, the URL has not been received, the
     *                      {@link com.nds.core.ServiceSelectionListener#serviceSelectedURLTimeout}
     *                      method is invoked on the listener. If the start trigger arrives
     *                      within this time the
     *                      {@link com.nds.core.ServiceSelectionListener#serviceSelected(URL baseURL)}
     *                      method is invoked on the listener. This parameter is ignored for Fusion.
     * @param   listener    Event listener which receives tuning status on completion or error.
     *                      This parameter can be <code>null</code>
     *                      If the URL is for the current service then no tuning will occur and no listener will be called.
     * @return  <code>true</code> if a service tune has begun; <code>false</code> if the requested service is the same as the current one and if the tuning is done without any component tag.
     *
     * @see ServiceSelectionListener#serviceSelected
     * @see ServiceSelectionListener#serviceNotSelected
     */

    public static
    boolean tuneToDVBService( String url, int urlTimeout, ServiceSelectionListener listener ) throws BadServiceException
    {
        boolean rc = false;

        if ( tuningInProgress == false )
        {
            // Make initial sanity check on data

            if ( url == null)
			{
				throw new BadServiceException();
			}
            if ( url.length() < 6 )
			{
				throw new BadServiceException();
			}
            if ( url.substring( 0, 6 ).equals("dvb://") == false )
			{
				throw new BadServiceException();
			}

            selListener = listener;

            if (handler == null)
            {
                handler = new EventHandler();
                setCallback( handler );
            }

            rc = tuneToDVBURL( url.getBytes(), urlTimeout, false, 0);
        }
        return rc;
    }

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//

	/**
     * <P>
     * This API is applicable only for Fusion.
     * </P>
     * <P>
     * Attempt to tune to the TV service given in a DVB format URL.
     * This URL must comply with the following BNF specification that describes a subset of
     * the full DAVIC DVB URL format:
     * </P>
     *
     * <CODE>
     * dvb_url = dvb_scheme ":" dvb_hier_part<BR>
     * dvb_scheme = "dvb"<BR>
     * dvb_hier_part = dvb_net_path<BR>
     * dvb_net_path = "//" dvb_entity<BR>
     * dvb_entity = dvb_service | dvb_service_component<BR>
     * dvb_service = dvb_service_without_event<BR>
     * dvb_service_component = dvb_service_without_event "." component_tag_set<BR>
     * dvb_service_without_event = original_network_id "." [transport_stream_id] "." service_id<BR>
     * component_tag_set = component_tag * ( "&" component_tag )<BR>
     * component_tag = hex_string
     * </CODE>
     *
     * <P>
     * The following example DVB URL refers to Service ID 1001 on Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9
     * </CODE>
     *
     * <P>
     * Note that:
     * </P>
     * <UL>
     * <LI>Multiple components (such as audio, video and interactive) can be specified in any
     * order in the DVB URL
     * <LI>Component tag IDs are specific to a broadcaster's head end equipment.
     * <LI>It is possible to tune to specific components only if they are part of the
     * service being tuned to
     * <LI>To refer to a component on the currently tuned service you can use:
     * dvb://0.0.0.component_tag i.e. setting the network ID, transport stream ID and service
     * ID to a value of 0 to refer to their values for the currently tuned service.  This is
     * equivalent to using dvb://...component_tag, however the preferred format is
     * dvb://0.0.0.component_tag.
     * <LI>A restriction in specifying DVB URLs is that currently only a maximum of two
     * component tags can be specified per DVB URL. For Fusion: this restriction does not apply.
     * </UL>
     *
     * <P>
     * The following example DVB URL refers to component tags 6 and 45 on Service ID 1001,
     * Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9.6&45
     * </CODE>
     *
     * @param   url         DVB format URL to attempt to tune to.
     * @param   urlTimeout  Maximum number of seconds to wait for the start URL after tuning
     *                      was successful.
     * @param   listener    Event listener which receives tuning status on completion or error.
     *                      This parameter can be <code>null</code>
     *                      If the URL is for the current service then no tuning will occur and no listener will be called.
     * @param   trackLastTunedService    If true, system will remember the service being tuned to. By default the service is not remembered.
     * @return  <code>true</code> if a service tune has begun; <code>false</code> if the requested service is the same as the current one and if the tuning is done without any component tag.
     *
     * @see ServiceSelectionListener#serviceSelected
     * @see ServiceSelectionListener#serviceNotSelected
     */

	public static
    boolean tuneToDVBService( String url, int urlTimeout, ServiceSelectionListener listener, boolean trackLastTunedService ) throws BadServiceException
    {
        boolean rc = false;

        if ( tuningInProgress == false )
        {
            // Make initial sanity check on data

            if ( url == null)
			{
				throw new BadServiceException();
			}
            if ( url.length() < 6 )
			{
				throw new BadServiceException();
			}
            if ( url.substring( 0, 6 ).equals("dvb://") == false )
			{
				throw new BadServiceException();
			}

            selListener = listener;

            if (handler == null)
            {
                handler = new EventHandler();
                setCallback( handler );
            }

            rc = tuneToDVBURL( url.getBytes(), urlTimeout, trackLastTunedService, ServiceSelection.MOUNT_TYPE_NONE);
        }
        return rc;
    }


	/**
     * <P>
     * This API is applicable only for Fusion.
     * </P>
     * <P>
     * Attempt to tune to the TV service given in a DVB format URL.
     * This URL must comply with the following BNF specification that describes a subset of
     * the full DAVIC DVB URL format:
     * </P>
     *
     * <CODE>
     * dvb_url = dvb_scheme ":" dvb_hier_part<BR>
     * dvb_scheme = "dvb"<BR>
     * dvb_hier_part = dvb_net_path<BR>
     * dvb_net_path = "//" dvb_entity<BR>
     * dvb_entity = dvb_service | dvb_service_component<BR>
     * dvb_service = dvb_service_without_event<BR>
     * dvb_service_component = dvb_service_without_event "." component_tag_set<BR>
     * dvb_service_without_event = original_network_id "." [transport_stream_id] "." service_id<BR>
     * component_tag_set = component_tag * ( "&" component_tag )<BR>
     * component_tag = hex_string
     * </CODE>
     *
     * <P>
     * The following example DVB URL refers to Service ID 1001 on Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9
     * </CODE>
     *
     * <P>
     * Note that:
     * </P>
     * <UL>
     * <LI>Multiple components (such as audio, video and interactive) can be specified in any
     * order in the DVB URL
     * <LI>Component tag IDs are specific to a broadcaster's head end equipment.
     * <LI>It is possible to tune to specific components only if they are part of the
     * service being tuned to
     * <LI>To refer to a component on the currently tuned service you can use:
     * dvb://0.0.0.component_tag i.e. setting the network ID, transport stream ID and service
     * ID to a value of 0 to refer to their values for the currently tuned service.  This is
     * equivalent to using dvb://...component_tag, however the preferred format is
     * dvb://0.0.0.component_tag.
     * <LI>A restriction in specifying DVB URLs is that currently only a maximum of two
     * component tags can be specified per DVB URL. For Fusion: this restriction does not apply.
     * </UL>
     *
     * <P>
     * The following example DVB URL refers to component tags 6 and 45 on Service ID 1001,
     * Network ID 161:
     * </P>
     *
     * <CODE>
     * dvb://A1.0.3E9.6&45
     * </CODE>
     *
     * @param   url         DVB format URL to attempt to tune to.
     * @param   urlTimeout  Maximum number of seconds to wait for the start URL after tuning
     *                      was successful.
     * @param   listener    Event listener which receives tuning status on completion or error.
     *                      This parameter can be <code>null</code>
     *                      If the URL is for the current service then no tuning will occur and no listener will be called.
     * @param   trackLastTunedService    If true, system will remember the service being tuned to. By default the service is not remembered.
     * @param   mountCarouselType
     *            	 {@link #MOUNT_TYPE_NONE}, {@link #MOUNT_TYPE_DATA_CAROUSEL}, {@link #MOUNT_TYPE_REMOUNT_DATA_CAROUSEL}
     *	  		     Status of data mount will be notified in ComponentStatusListener. Application can start accessing carousel contents after successful mount. Use CoreFile.Open() calls to access mounted carousel content.
     * @return  <code>true</code> if a service tune has begun; <code>false</code> if the requested service is the same as the current one and if the tuning is done without any component tag.
     *
     * @see ServiceSelectionListener#serviceSelected
     * @see ServiceSelectionListener#serviceNotSelected
     */

	public static
    boolean tuneToDVBService( String url, int urlTimeout, ServiceSelectionListener listener, boolean trackLastTunedService, int mountCarouselType) throws BadServiceException
    {
        boolean rc = false;

        if ( tuningInProgress == false )
        {
            // Make initial sanity check on data

            if ( url == null)
			{
				throw new BadServiceException();
			}
            if ( url.length() < 6 )
			{
				throw new BadServiceException();
			}
            if ( url.substring( 0, 6 ).equals("dvb://") == false )
			{
				throw new BadServiceException();
			}

            selListener = listener;

            if (handler == null)
            {
                handler = new EventHandler();
                setCallback( handler );
            }

            rc = tuneToDVBURL( url.getBytes(), urlTimeout, trackLastTunedService, mountCarouselType);
        }
        return rc;
    }

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
     * Return a string for the current service, represented as a DVB url. If there is
     * no current service, <code>null</code> will be returned.
     */
    public static
    String getCurrentServiceAsDVB()
    {
    	final Integer network = new Integer(0);
    	final Integer transport = new Integer(0);
        final Integer service = new Integer(0);

        getCurrentService( network, transport, service );

        return "dvb://" + makeDVBHex( network ) + "." + makeDVBHex( transport ) + "." + makeDVBHex( service );
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Install a handler to receive new start page trigger URL's which are not received as
     * part of a service tune operation.
     *
     * <p>There can only be one active default handler.</p>
     *
     * @param   l   New event handler object.
     * @return  <code>true</code> if this handler replaces a previous setting, <code>false</code> if this is the first registered default handler.
     */
    public static
    boolean installDefaultStartTriggerHandler( NewStartTriggerListener l )
    {
        boolean rc = false;
        if ( defaultTriggerListener != null )
        {
            rc = true;
        }

        if ((l == null) && (selListener == null))
        {
            /* Remove the listener */
            setCallback(null);
            handler = null;
        }
        else if ((handler == null) && (l != null))
        {
            /* Create listener */
            handler = new EventHandler();
            setCallback(handler);
        }

        defaultTriggerListener = l;
        return rc;
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}

