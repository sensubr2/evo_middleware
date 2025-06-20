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
*  Task/Module Name    :   com.nds.core.Environment object implementation
*  File Name           :  Environment.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   ishab  $$Date:   May 28 2007 14:16:44  $
*
******************************************************************************/

package com.nds.core;
import java.net.*;

/**
 * <p>The environment object provides methods for querying current settings etc.</p>
 * <p>The methods defined in this class are deliberately chosen to provide the
 * required implementation for other standard java classes. For instance the method
 * <code>getDocumentBase()</code> is a direct implementation of what is required to
 * support <code>java.applet.Applet.getDocumentBase()</code> at some time in the
 * future.</p>
 */

public
class Environment
{
    private static native int stbIdentityIntValue( int item );


    /********************************************************************
    *
    * This native method can be used to obtain the following information:
    *
    * Item ID | Description
    * -------------------------------
    * -1      | Software Version
    * -2      | Serial Number
    * -3      | ISO639 language code
    *
    *********************************************************************/
    private static native String stbIdentityStringValue( int item );

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
     /**
	  * This constant is used for CORE_31 for querying the Core type
	  **/
	public static final int CORE_31 = 1;
	/**
	 * This constant is used for CORE_40 for querying the Core type
	 **/
    public static final int CORE_40 = 2;

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/* Physical Address Lenght [MAC Address] */
	private static final int MAC_ADDRESS_LENGTH = 6;


	/* Constants used locally to map the Error code from JNI return */

	private static final int JNI_ERROR = -1;

     /* Constant used locally to limit the maximum lenght of the prefix_name for java heap dump xml file */
	private static final int MAX_PREFIX_NAME_LENGTH=  150;


	private static final int MAX_USER_AGENT_BUFFER = 128;
    /********************************************************************
	    *
	    * This native method can be used to obtain the Core type Core_31/Core_40
	    *
	    *
    *********************************************************************/

    private static native int coreIdentityIntValue();


	/**
	 * Prints all the objects in the Java Heap for Debugging.
	 */
	private static native void natPrintObjectListInJavaHeap();
	private static native void natPrintObjectListInJavaHeapPrefixPerspective(String prefix_name,Object obj);

	/**
	 * Native method that gets the CASystemId
	 *
	 *
	 * @return CASystemId
	 */
	 private static native int natGetCASystemId();

	/**
	 * Get the complete path for the current application executable.
	 *
	 * @param	array		Byte array to store return path as ASCII string.
	 *						If <code>null</code> the path isn't returned.
	 *
	 * @return	On success, the length in characters of the path string. On
	 *			error this returns -1.
	 */
	private native static int getApplicationPath(byte[] array );


	private static native String getApplicationName();

	private static native int natGetSTBPhysicalAddress(byte[] physicalAddr);


	private static native byte[] natGetSTBIPAddress();
	private static native boolean natConfigureUserAgent(String comments);

	/**
	 * This routine gets the application as a string by using <code>int getApplicationPath( byte[] )</code>.
	 *
	 * @return	On sucess the application path as a string, otherwise a <code>null</code>.
	 */
	private static
	String getApplicationPath()
	{
		String rc = null;
		final int s = getApplicationPath( null );
		if ( s != -1 )
		{
			final byte[] a = new byte[ s + 1 ];
			getApplicationPath( a );
			rc = new String( a, 0, s );
		}
		return rc;
	}

	/**
	 * This routine generates a URL from a string.
	 *
	 * @param	url		The string to use.
	 * @return	a java.net.URL object.
	 */
	private static
	URL	toURL( String url )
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

	/**
	 * Return the absolute URL naming the application.
	 *
	 * @return	the URL of this app, <code>null</code> on error.
	 */
	public static
	URL	getDocumentBase()
	{
		final String str = getApplicationPath();
		return toURL( str );
	}


	/**
	 * Return the name of the application if appName was specified in <code>AppStartConfig</code>
	 * while launching this application otherwise null.
	 *
	 * @return	the name of the application, <code>null</code> on error.
	 */

	public static
	String getDocumentName()
	{
		String rc = null;
		rc = getApplicationName();
		return rc;
	}

	/**
	 * Return the absolute URL naming the directory in which the current
	 * application is embedded.
	 *
	 * @return	the URL of the directory for this app, <code>null</code> on error.
	 */
	public static
	URL	getCodeBase()
	{
		String str = getApplicationPath();
		if ( str != null )
		{
			int i	=	str.lastIndexOf( '\\' );
			final int i2	=	str.lastIndexOf( '/' );

			if ( i2 > i ) i = i2;
			if ( i == -1 )
			{
				/* There is no way this can be a sensible path! */
				str = null;
			} else {
				str = str.substring( 0, i+1 );
			}
		}
		return toURL( str );
	}

    /**
     * Set-Top-Box Manufacturer ID code in the range 0-FF
     *
     * @return	the Set-Top-Box Manufacturer ID.
     */
    public static int manufacturerID()
    {
        return(stbIdentityIntValue(-1));
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Set-Top-Box Model ID code in the range 0-FF
     *
     * @return	the Set-Top-Box Model ID.
     */
    public static int modelID()
    {
        return(stbIdentityIntValue(-2));
    }

    /**
     * Set-Top-Box Hardware ID code in the range 0-FF
     *
     * @return	the Set-Top-Box Hardware ID.
     */
    public static int hardwareID()
    {
        return(stbIdentityIntValue(-3));
    }
    /**
     * Set-Top-Box Software Version in the range 000-FFF.
     *
     * @return	the Set-Top-Box Software Version.
     */
    public static String softwareVersion()
    {
        return(stbIdentityStringValue(-1));
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//


     /**
     * Set-Top-Box Serial Number in the range 00000000-FFFFFFFF
     *
     * @return	the Set-Top-Box Serial Number.
     */
    public static String serialNumber()
    {
        return(stbIdentityStringValue(-2));
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Get the language (ISO639 code) that the system is running in
     *
     * @return	the language (ISO639 code) that the system is running in.
     */
    public static String getISO639Language()
    {
        return(stbIdentityStringValue(-3));
    }


	/**
	*
	*Get the Core on which the application is running
	*@return	CORE_31 : For Coretype 31  		CORE_40 : For Coretype 40
	*<pre>
	*@see com.nds.core.Environment CORE_31
	*Core_40</pre>
	*
	*/
	public static int getCoreType()
	{
		return(coreIdentityIntValue());
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/**
	 * Get maximum width of screen pixels.
	 * @return the maximum width of screen pixels
	 */
	public static native
	int getScreenWidth();

	/**
	 * Get maximum height of screen pixels.
	 * @return the maximum height of screen pixels
	 */
	public static native
	int getScreenHeight();

	/**
	 * Get the current "OS" Time in milliseconds. This is updated in realtime by
	 * the system kernel, as a 32 bit value.
	 */
	public static native int getOSTimeMs();

	/**
	 * Prints all the objects in Java Heap in an XML format.
	 * The Class name and the instance size in bytes are printed for each instance.
	 * <p>Note: The method invokes the GC during the log creation.  Also note to compile the application with NameTree enabled (using fdcon.exe without <b>-N</b> option); otherwise the system will not be able to print the class and method names.
	 * <br><br>
	 * The XML structure is divided into 5 parts - <br>
	 * <b>&lt;frames&gt;</b> - which is a collection of currently active java stack.  Each &lt;frame&gt; will have its collection of referenced object hierarchy.
	 * <br>
	 * <b>&lt;StaticObjs&gt;</b> - this holds all the acitve objects in the system, and its hierarchical reference.  This is the collection which will actually help us in locating any UnWanted references of objects.
	 * <br>
	 * <b>&lt;CachedObjs&gt;</b> - this collection holds the objects that are cached by the VMEngine.  Like OutOfMemoryError exception object, which is used when there is no heap available for an object creation.
	 * <br>
	 * <b>&lt;PersistentObjs&gt;</b> - this collection holds all the objects that are explicitly marked for persistence. i.e., to avoid from being GCed.
	 * <br>
	 * <b>&lt;GrayObjs&gt;</b> - this collection holds the objects that are currently being marked, but where Grayed out during static objects marking due to mark-stack overflow.
	 * <br>
	 * The <b>&lt;obj&gt;</b> represents an instance and holds the class name and its size (in bytes) as attributes.
	 * <br><br>
	 * MHDK (simulator) generates the XML as separate files in the same path as the executable.
	 */
    public static void printObjectListInJavaHeap()
    {
        natPrintObjectListInJavaHeap();
    }

	/**
	 * Prints all the objects in Java Heap in an XML file format with the specified prefix_name as given in the arguement 'prefix_name'.
	 * The Class name and the instance size in bytes are printed for each instance.
	 * Note: The method invokes the GC during the log creation.  Also note to compile the application with NameTree enabled (using fdcon.exe without <b>-N</b> option); otherwise the system will be able to print the class and method names.
	 * <br><br>
	 * The XML structure is divided into 5 parts - <br>
	 * <b>&lt;frames&gt;</b> - which is a collection of currently active java stack.  Each &lt;frame&gt; will have its collection of referenced object hierarchy.
	 * <br>
	 * <b>&lt;StaticObjs&gt;</b> - this holds all the acitve objects in the system, and its hierarchical reference.  This is the collection which will actually help us in locating any UnWanted references of objects.
	 * <br>
	 * <b>&lt;CachedObjs&gt;</b> - this collection holds the objects that are cached by the VMEngine.  Like OutOfMemoryError exception object, which is used when there is no heap available for an object creation.
	 * <br>
	 * <b>&lt;PersistentObjs&gt;</b> - this collection holds all the objects that are explicitly marked for persistence. i.e., to avoid from being GCed.
	 * <br>
	 * <b>&lt;GrayObjs&gt;</b> - this collection holds the objects that are currently being marked, but where Grayed out during static objects marking due to mark-stack overflow.
	 * <br>
	 * The <b>&lt;obj&gt;</b> represents an instance and holds the class name and its size (in bytes) as attributes.
	 * <br><br>
	 * MHDK (simulator) generates the XML as separate files in the same path as the executable.
	 *
     * @param	prefix_name	prefix string for the xml file.
     *				Should not be more than 150 characters.
     *
     * @param   obj java Object from where the javadump begins.
     *               Should be any java object or null is to be passed.
	 *
 	 * @throws STBException with ID as ILLEGAL_ARGUMENT.
	 *             If prefix_name is null or exceeds 150 characters.
	 *
	 * @returns  void.
	 */

    public static void printObjectListInJavaHeap(String prefix_name, Object obj) throws STBException/*#CQ484608*/
	{

        if(prefix_name == null && obj != null)
         {
             natPrintObjectListInJavaHeapPrefixPerspective(null, obj);
         }
        else if(prefix_name != null && obj == null)
        {

             if( (prefix_name.length() > MAX_PREFIX_NAME_LENGTH ))
            {               
                throw new STBException(STBException.ILLEGAL_ARGUMENT);
            }
            else{
                natPrintObjectListInJavaHeapPrefixPerspective(prefix_name, null);
                }
        }
       else if(prefix_name != null && obj != null)
        {
           if( (prefix_name.length() > MAX_PREFIX_NAME_LENGTH ))
            {   
                throw new STBException(STBException.ILLEGAL_ARGUMENT);
            }
          else{
                natPrintObjectListInJavaHeapPrefixPerspective(prefix_name, obj);
              }

         }
       else{
        printObjectListInJavaHeap();
        }
      }

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

	/**
	 * Get the CA System ID to which the inserted Smart Card is assosiated
	 *
	 * @return int that represent the CA System of the current Smart Card
	 */
	public static int getCASystemId() {

		int caSystemId = 0;

		caSystemId = natGetCASystemId();

		return caSystemId;
	}

    /**
	 * Gives the physical address of STB, this is a MAC address
	 * [6 byte / 48bits].
	 *
	 *
	 * @return the physical address [MAC address] as a byte array of passed
	 *         parameter type.
	 * @returns Null if the requested data is not avilable
	 *
	 */
	public static byte[] getPhysicalAddress()
	{
         byte[] physicalAddress = new byte[MAC_ADDRESS_LENGTH];

	 if (JNI_ERROR == natGetSTBPhysicalAddress(physicalAddress))
	  {
	    physicalAddress = null;

          }

	 return (physicalAddress);

	}


	/**
	 * Gives the STB IP Address.
	 * 
	 * @return InetAddress - IP Address of STB[IPv4/IPv6]
	 * @returns Null if the requested data is not avilable
	 */

	public static InetAddress getIPAddress() {
		InetAddress stbIPAddress = null;
		byte[] ipAddress = null;

		if ((ipAddress = natGetSTBIPAddress()) != null) {
			try {
				stbIPAddress = InetAddress.getByAddress(ipAddress);
			} catch (UnknownHostException ex) {
				ex.printStackTrace();
			}
		}

		return (stbIPAddress);

	}

	/**
	 * Configures the user agent with new comments.
	 * Format for user agent - Company-Name Engine/Engine-Version-number (comments).
	 *
     *@param	comments 	comments for user agent.
     *				Should not be null or more than 128 characters.
	 *
	 * @throws STBException with ID as ILLEGAL_ARGUMENT.
	 *             If comment is null or exceeds 128 characters.
	 *
	 * @return  	<CODE>true</CODE> if configuration of user agent is successfull.
	 */
	public static
	boolean configureUserAgent(String userAgentComments) throws STBException
	{
		/* Engine will reserve 128 characters for user agent for internal configuration*/
		if( (userAgentComments == null) || (userAgentComments.length() > MAX_USER_AGENT_BUFFER) )
		{
			/* There is no need of reconfiguring user agent with null comments */
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
		return natConfigureUserAgent(userAgentComments);
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}


