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
*  Task/Module Name    :  iVideoGuard access
*  File Name           :  UserProfile.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   sreenathr  $$Date:   Jun 12 2007 00:02:22  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * <p>
 * The <code>UserProfile</code> Object provides access to information from the SmartCard
 * to personalise applications.
 * </p>
 *
 * <h2>Encoding of Region Data</h2>
 * <p>
 * Region Data is encoded in the following byte/bit order:
 * </p>
 *
 * <table border=1 cols="20%,20%,20%,20%">
 * <tr>
 * <td align=left>Byte:</td>
 * <td align=centre>0</td>
 * <td align=centre>1</td>
 * <td align=centre>2</td>
 * </tr><tr>
 * <td align=left>Bits:</td>
 * <td align=centre>7 6 5 4 3 2 1 0</td>
 * <td align=centre>15 14 13 12 11 10 9 8</td>
 * <td align=centre>23 22 21 20 19 18 17 16</td>
 * </tr>
 * </table>
 *
 * <p>
 * Each bit has a value ( <code>true</code> or <code>false</code> ), and an access
 * bit defined internally. Bits can be checked using <code>testRegionBit()</code>
 * and the result will either be <code>true</code>, <code>false</code>, or an
 * <code>IVGAccessDeniedException</code> exception being raised (subject to other error conditions).
 * </p>
 *
 * <h2>Test Application</h2>
 * <p>
 * This application will attempt to query UserProfile data, and write to the console.
 * </p>
 * <ul>The cardId is written.</ul>
 * <ul>The subscriberId is written.</ul>
 * <ul>The Zip Code is written.</ul>
 * <ul>The country code is written.</ul>
 * <ul>The rating level is written.</ul>
 *
 * <ul>The first 32 bits of region data is tested.
 * Each bit is written as 1, 0, A or X
 *	where X indicates access violation.
 *  and A indicates array violation (no data)</ul>
 *
 * <p>
 * Since this application is designed as a platform test, it handles all possible IVG exceptions.
 * End User applications only need to handle those exceptions likely to occur on the target platform.
 * </p>
 *
 *
 * <pre>
 *  import com.nds.core.*;
 *  import com.nds.core.iVideoGuard.*;
 *
 *  public
 *  class Ca extends CoreApp
 *  {
 *    public void stop() {}
 *
 *    public
 *    void start()
 *    {
 *
 *      try
 *      {
 *          UserProfile up = new UserProfile();
 *
 *          try
 *          {
 *              System.out.print("CardId = " + up.cardId() + " [" + Integer.toHexString( up.cardId() ) + "]\r\n");
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("CardId is not supported\r\n");
 *          }
 *
 *          try
 *          {
 *              System.out.print("SubscriberId= " + up.subscriberId() + " [" + Integer.toHexString( up.subscriberId() ) + "]\r\n");
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("SubscriberId is not supported\r\n");
 *          }
 *
 *          try
 *          {
 *              System.out.print("ZipCode = " + up.zipCode() + "\r\n");
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("ZipCode is not supported\r\n");
 *          }
 *
 *          try
 *          {
 *              System.out.print("Country = " + up.countryCode() + "\r\n");
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("Country is not supported\r\n");
 *          }
 *
 *          try
 *          {
 *              System.out.print("Rating = " + up.ratingLevel() + "\r\n");
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("Rating is not supported\r\n");
 *          }
 *
 *          // Region Bits
 *          try
 *          {
 *              System.out.print("There are " + up.numberOfRegionBits() + " bits of region data\r\n");
 *              testRegionBit( up, 7 );
 *              testRegionBit( up, 6 );
 *              testRegionBit( up, 5 );
 *              testRegionBit( up, 4 );
 *              testRegionBit( up, 3 );
 *              testRegionBit( up, 2 );
 *              testRegionBit( up, 1 );
 *              testRegionBit( up, 0 );
 *              testRegionBit( up, 15 );
 *              testRegionBit( up, 14 );
 *              testRegionBit( up, 13 );
 *              testRegionBit( up, 12 );
 *              testRegionBit( up, 11 );
 *              testRegionBit( up, 10 );
 *              testRegionBit( up, 9 );
 *              testRegionBit( up, 8 );
 *              testRegionBit( up, 23 );
 *              testRegionBit( up, 22 );
 *              testRegionBit( up, 21 );
 *              testRegionBit( up, 20 );
 *              testRegionBit( up, 19 );
 *              testRegionBit( up, 18 );
 *              testRegionBit( up, 17 );
 *              testRegionBit( up, 16 );
 *              testRegionBit( up, 31 );
 *              testRegionBit( up, 30 );
 *              testRegionBit( up, 29 );
 *              testRegionBit( up, 28 );
 *              testRegionBit( up, 27 );
 *              testRegionBit( up, 26 );
 *              testRegionBit( up, 25 );
 *              testRegionBit( up, 24 );
 *          } catch( IVGInvalidParametersException e )
 *          {
 *              System.out.print("Region Bit data is not supported\r\n");
 *          }
 *      }
 *      catch( IndividualisationNotSupportedException e )
 *      {
 *          System.out.print("There is no support for UserProfile on this platform.\r\n");
 *      }
 *
 *      // Handlers for unexpected exceptions
 *      catch( IVGAccessDeniedException e ) { System.out.print("Unexpected IVGAccessDeniedException\r\n"); }
 *      catch( IVGInvalidPinException e ) { System.out.print("Unexpected IVGInvalidPinException\r\n"); }
 *      catch( IVGInvalidParametersException e ) { System.out.print("Unexpected IVGInvalidParametersException\r\n"); }
 *      catch( IVGInfoNotAvailableException e ) { System.out.print("Unexpected IVGInfoNotAvailableException\r\n"); }
 *      catch( IVGBufferSizeException e ) { System.out.print("Unexpected IVGBufferSizeException\r\n"); }
 *      catch( IVGActionFailedException e ) { System.out.print("Unexpected IVGActionFailedException\r\n"); }
 *      catch( IVGException e ) { System.out.print("Unexpected IVGException\r\n"); }
 *   }
 *
 *   public
 *   void testRegionBit( UserProfile up, int index )
 *   {
 *      char state = 'x';
 *
 *      try
 *      {
 *          if ( up.testRegionBit( index ) )
 *          {
 *              state = '1';
 *          } else {
 *              state = '0';
 *          }
 *      } catch( IVGAccessDeniedException e )
 *      {
 *          state = 'x';
 *      } catch( ArrayIndexOutOfBoundsException e )
 *      {
 *          state = 'a';
 *      }
 *
 *      System.out.print("regionBit[" + index + "] = " + state + "\r\n");
 *   }
 *
 * }
 *
 * </pre>
 */
public final
class UserProfile
{
	/* Don't change this without watching the native code! It's really important */
	private byte []regionBits = null;
	private byte[]	returnByteArray;
	private String	permissionString;
	private String	returnString;

	private int		returnInt;
	private boolean returnBool;

	private native boolean supported();
	private native int getCardId();
	private native int getCardIdCheckDigit();
	private native int getSubscriberId();
	private native int getZipCode();
	private native int getCountryCode();
	private native int getRatingLevel();
	private native int getRegionBits();
    private native int isPinValid(String pin);
	private native int getCasID();
	private native int getCardStatus();
	private native int getBouquetID();
	private native int getVerifierVersion();
    private native int getAttribute(int index);
    private native static String DVBbyteArrayToString(byte []data);
	private static native short[] natReadServiceBitmapBlock(short Slot);
//[FEATURE_CHANNEL_SEGMENTATION_START]//	
	private static native short[] natGetCSProfiles();
//[FEATURE_CHANNEL_SEGMENTATION_END]//
	/*****************************************************************************/

	private static final int IVG_STATUS_OK							=	0;
	private static final int IVG_STATUS_ACTION_FAILED				=	1;
	private static final int IVG_STATUS_INVALID_PARAMETERS			=	2;
	private static final int IVG_STATUS_INSUFFICIENT_BUFFER_SIZE	=	3;
    private static final int IVG_STATUS_INFO_NOT_AVAILABLE			=	4;
	private static final int IVG_STATUS_ACCESS_DENIED				=	5;
    private static final int IVG_STATUS_INVALID_PIN					=	6;
	private static final int IVGUP_ATTRIBUTE_SPENDINGLIMIT			=	-1;
	private static final int IVGUP_ATTRIBUTE_STBID					=	-2;
	private static final int IVGUP_ATTRIBUTE_ISLOCKED				=	-3;
	private static final int IVGUP_ATTRIBUTE_ISXTV					=	-4;
	private static final String SUBSCRIBER_NAME_URI					=	"INS://iVGNP/33120";



	private
	void throwIVGException( int code )
	{
		if ( code == IVG_STATUS_OK ) return;
		if ( code == IVG_STATUS_ACTION_FAILED ) throw new IVGActionFailedException();
		if ( code == IVG_STATUS_INVALID_PARAMETERS ) throw new IVGInvalidParametersException();
		if ( code == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE ) throw new IVGBufferSizeException();
		if ( code == IVG_STATUS_INFO_NOT_AVAILABLE ) throw new IVGInfoNotAvailableException();
		if ( code == IVG_STATUS_ACCESS_DENIED ) throw new IVGAccessDeniedException();
		if ( code == IVG_STATUS_INVALID_PIN ) throw new IVGInvalidPinException();
		throw new IVGException();
	}

	/*****************************************************************************/

	/**
	 * Create a <code>UserProfile</code> object without specifying a <i>permissionString</i>.
	 */
	public
	UserProfile()
	{
		this( (String)null );
	}

	/**
	 * Create a <code>UserProfile</code> object, described with a specific <i>permissionString</i>.
	 *
	 * @param	permissionString	Application Permission Data as ASCII.
	 *
	 * @throws	IndividualisationNotSupportedException - If Individualisation support is
	 *													 not enabled on this platform.
	 */
	public
	UserProfile( String permissionString )
	{
		if ( supported() == false ) throw new IndividualisationNotSupportedException();
		this.permissionString	=	permissionString;
	}

	/**
	 * Create a <code>UserProfile</code> object, described with a specific <i>permissionString</i>.
	 *
	 * @param	permissionString	Application Permission Data as BINARY.
	 *
	 * @throws	IndividualisationNotSupportedException - If Individualisation support is
	 *													 not enabled on this platform.
	 */
	public
	UserProfile( byte[] permissionString )
	{
		if ( supported() == false ) throw new IndividualisationNotSupportedException();
		/* Stored as String() object - native code will collapse as required */
		this.permissionString	=	new String( permissionString );
	}

	/**
	 * Read the current Smart card ID Value.
	 *
	 * @return	32bit Card Id.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int	cardId()
	{
		throwIVGException( getCardId() );
		return returnInt;
	}

    /**
     * Read the check digit value for the current {@link #cardId()} value
	 * @return	int Check Digit
   	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
     */
     public int checkDigit()
     {
		throwIVGException( getCardIdCheckDigit() );
		return returnInt;
     }


	/**
	 * Read the current Subscriber ID Value.
	 *
	 * @return	32bit Subscriber Id.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int subscriberId()
	{
		throwIVGException( getSubscriberId() );
		return returnInt;
	}

	/**
	 * Read the users Zip Code.
	 *
	 * @return	String representing the Zip.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	String zipCode()
	{
		String rc = null;
		throwIVGException( getZipCode() );
		rc = returnString;
		returnString = null;
		return rc;
	}

	/**
	 * Read the users Country Code.
	 *
	 * @return	String representing the Country.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	String countryCode()
	{
		String rc = null;
		throwIVGException( getCountryCode() );
		rc = returnString;
		returnString = null;
		return rc;
	}

	/**
	 * Read the users Rating Level.
	 *
	 * @return	Level.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int	 ratingLevel()
	{
		throwIVGException( getRatingLevel() );
		return returnInt;
	}

	/**
	 * Get the CA System ID.
	 *
	 * @return	casID.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int	 casID()
	{
		throwIVGException( getCasID() );
		return returnInt;
	}
	/**
	 * Read the total number of bits within the region data. The user may or
	 * may not have access to individual bits within this data.
	 *
	 * @return	#.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int numberOfRegionBits()
	{
		if(regionBits == null)
		{
			throwIVGException( getRegionBits() );
			regionBits = returnByteArray;
		}
		final byte[] bits = regionBits;
		returnByteArray = null;
		int maxbit = 0;
		/* Convert number of RAW bytes of information to number of queryable bits.
		   IE, the number of "records" available
		*/
		if ( bits != null ) maxbit = ( ( bits.length - 1 ) / 2 ) * 8;
		return maxbit;
	}

	/**
	 * Test a specific bit within the region data.
	 *
	 * <p>See <i>Encoding of Region Data</i> in the overview </p>
	 *
	 * @param	index		Bit to test.
	 * @return	<code>true</code> if the bit is accessible by the app, and is set.
	 *			<code>false</code> If the bit is accessible by the app, and is <b>not</b> set.
	 *			Otherwise raises an exception.
	 *
	 * @throws	ArrayIndexOutOfBoundsException - if the requested bit is not in the database.
	 * @throws	IVGAccessDeniedException - specifically raised if the bit indexed exists, but
	 *									   cannot be read by this application.
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	boolean testRegionBit( int index )
	{
		if(regionBits == null)
		{
			throwIVGException( getRegionBits() );
			regionBits = returnByteArray;
		}
		final byte[] bits = regionBits;
		returnByteArray = null;

		int maxbit = 0;

		/* Convert number of RAW bytes of information to number of queryable bits.
		   IE, the number of "records" available
		*/
		if ( bits != null ) maxbit = ( ( bits.length - 1 ) / 2 ) * 8;

		boolean		rc	=	false;

		if ( index < maxbit )
		{
			final int		byteIndex	=	index / 8;
			final int		bitIndex	=	index % 8;

			final int		bitMask		=	1 << bitIndex;

			/* Get "permission" value for this bit */

			int		test	=	bits[ byteIndex + 1 ] & 0xFF;
			rc = ( ( test & bitMask ) == bitMask );

			if ( rc == false )
			{
				/* no read permission for this bit */
				throw new IVGAccessDeniedException();
			}

			/* Get "data" value for this bit */

			test = bits[ (byteIndex + 1 + (bits[0] & 0xFF)) ] & 0xFF;

			rc = ( ( test & bitMask ) == bitMask );

		} else {
			throw new ArrayIndexOutOfBoundsException();
		}

		return rc;
	}

    /**
     * Check whether a given user PIN is valid
     *
     * @param   pin  A string containing the PIN number to check
     *
     * @return  <CODE>true</CODE> if the supplied PIN is valid or
     *          <CODE>false</CODE> otherwise
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public boolean checkPin(String pin)
    {
    	final int status = isPinValid(pin);

        throwIVGException(status);

        return returnBool;
    }

	/**
	 * Read the Individual Spending Limit configurable by the broadcaster or the EPG.
	 *
	 * @return	String representing Spending Limit in the users currency
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInvalidParametersException
	 */
    public String spendingLimit()
    {
		throwIVGException( getAttribute(IVGUP_ATTRIBUTE_SPENDINGLIMIT) );
		return returnString;
    }

	/**
	 * Read the STB Serial Number
	 *
	 * @return	String representing the STB Serial Number in hex (eg. FFFFFFFF)
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInvalidParametersException
	 */
    public String stbID()
    {
		throwIVGException( getAttribute(IVGUP_ATTRIBUTE_STBID) );
		return returnString;
    }

	/**
	 * Read the Purchase Override Lock Status
	 *
	 * @return	boolean representing the Purchase Override Lock Status
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInvalidParametersException
	 */
    public boolean isLocked()
    {
		throwIVGException( getAttribute(IVGUP_ATTRIBUTE_ISLOCKED) );
		return returnBool;
    }

	/**
	 * Reads whether the box has HardDisk
	 *
	 * @return	boolean representing box is xtv type or non-xtv type
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInvalidParametersException
	 */
    public boolean isXTV()
    {
		throwIVGException( getAttribute(IVGUP_ATTRIBUTE_ISXTV) );
		return returnBool;
    }

	/**
	 * Read the current Smart card Status Value.
	 *
	 * @return	8bit Card Status.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int	cardStatus()
	{
		throwIVGException( getCardStatus() );
		return returnInt;
	}

	/**
	 * Get the Bouquet ID.
	 *
	 * @return	Bouquet Id.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	int	 bouquetID()
	{
		throwIVGException( getBouquetID() );
		return returnInt;
	}

	/**
	 * Read the Verifier Version.
	 *
	 * @return	String representing the Verifier Version.
	 *
	 * @throws	IVGAccessDeniedException
	 * @throws	IVGActionFailedException
	 * @throws	IVGBufferSizeException
	 * @throws	IVGException
	 * @throws	IVGInfoNotAvailableException
	 * @throws	IVGInvalidParametersException
	 * @throws	IVGInvalidPinException
	 */
	public
	String verifierVersion()
	{
		throwIVGException( getVerifierVersion() );
		return returnString;
	}
	
	
	/**
	 * Get the subscriber name.
	 *
	 * @return	Subscriber name as Unicode string
	 *
	 * @throws	IVGActionFailedException
	 * @throws	IVGAmbiguousUriException
	 * @throws	IVGDataNotFoundException
	 * @throws	IVGExceededMaxQueriesException
	 * @throws	IVGInvalidPinException
	 */
	public static String getSubscriberName()
	{
		final byte[] sub_name  = IVGCaStatus.getUriData(SUBSCRIBER_NAME_URI);
		return (DVBbyteArrayToString(sub_name));
	}

	/**
	* This method performs retrieval of Service Bitmap block for each slot. 
	* The smart card has service Bitmap data for 4096 Subscription services.
	* This data is stored as 16 blocks of each 32 bytes which translate to 512 Bytes or 4096 Bits.
	* Each bit represent CA service from 0 to 4095.
	* Base service id in each Block is: 0, 256, 512, 768, 1024, 1280, …3840.
	*
	* @param slot
	*            indicates requested slot. Range (0-15)
	*
	* @return Service bitmap block data as short array of 32 Bytes
	*
	* @throws    IVGException
	*             Exception will be thrown if this API is unable to retrieve
	*             the Service bitmap Data from Smart Card.
	*/
	public short[] getServiceBitmapBlock(final short slot) {
		short[] bitmapData = null;

		bitmapData = natReadServiceBitmapBlock(slot);

		if (null == bitmapData) {
			throwIVGException( IVG_STATUS_ACTION_FAILED);
		}

		return bitmapData;
	}

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	* This method performs retrieval of user applicable profiles.
	* The user data on smart card is matched to derive the Applicable profiles.
	* Each Profile ID represents the match to user data.
	*
	*
	* @return array of applicable profile id's.

	* Returns null if there are no matching profiles to the user.
	*
	* @throws    IVGException
	*             Exception will be thrown if this API is unable to retrieve
	*             the data.
	*/
	public short[] getUserApplicableProfiles() {
		final short[] applicableProfiles = natGetCSProfiles();

		return applicableProfiles;
	}
//[FEATURE_CHANNEL_SEGMENTATION_END]//
}
//[FEATURE_IVG_END]//