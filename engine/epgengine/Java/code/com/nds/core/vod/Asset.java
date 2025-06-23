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
*  Project Name        :  vod over IP
*  Task/Module Name    :  com.nds.core.vod.Asset class
*  File Name           :  Asset.java
*  Author              :  Sushovan Sarkar
*  Originated          :  Sushovan Sarkar
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   nishanthcv  $$Date:   May 02 2007 19:01:40  $
*
******************************************************************************/


package com.nds.core.vod;



/**
 * This class is used to represent a catalogue entry.
 * Asset objects can be accessed using either the CatalogueIterator class or by using the toArray()
 * method of the Catalogue class. </br> </br> </br>
 * </br>
 * Code example: </br>
 * // Handling all PPV entries that exist within a catalogue </br>
 * </br>
 *  // Create the catalogue </br>
 *  Catalogue myCat = ...; </br>
 * </br>
 *  // If there are entries in this catalogue </br>
 *  if (myCat.getNumberOfEntries() != 0) </br>
 *  { </br>
 *      // Create an iterator for the catalogue </br>
 *      CatalogueIterator myIterator = myCat.iterator(); </br>
 * </br>
 *      // While there are entries to process </br>
 *      while (myIterator.hasNext()) </br>
 *      { </br>
 *          // Get the next entry </br>
 *          Asset myAsset = myIterator.next(); </br>
 * </br>
 *          // If this is a PPV entry </br>
 *          if (myAsset.isPPV()) </br>
 *          { </br>
 *              // Handle the entry... </br>
 *              . </br>
 *              . </br>
 *              . </br>
 *          } </br>
 *      } </br>
 *  } </br>
 *
 */
public class Asset
{
    /* IMPORTANT: DO NOT CHANGE THE ORDER OF THESE LOCAL CLASS FIELDS
       AS THE NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN.
       LOCAL CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER LOCAL
       CLASS FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE
       REGARDLESS OF THE ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE
       REFLECTS THE ACTUAL LAYOUT IN THE NATIVE STRUCTURE.
    */
    protected String  assetID;
    private String  uri;
	private String  urlString;
    private String  title;
    private String  synopsis;
    private int     duration;
    private int     genre;
    private int     subGenre;
    private int     userNibbles;
    private int     parentalRating;
    private int     eventID;
    private int     serviceID;
    private int     transportStreamID;
    private int     originalNetworkID;
    private int     ndsTime;
    private int     ndsDate;
    private int     sortStringStartIndex;
    private int     sortStringEndIndex;
	private int     episodeNumber;
	private int     urlType = Asset.URL_TYPE_UNKNOWN;
    private boolean ppv;

    final private static int OPID_NAT_GET_ASSET_DATA  =   1;

    /**
     * Unknown URL type
     */
    final public  static int URL_TYPE_UNKNOWN         =   0;

    /**
     * Represents URL of type RTSP (URLs starting with the notation <b>rtsp://</b>)
     */
    final public  static int URL_TYPE_RTSP            =   1;

    private native int nativeMethod(int opertionId, Object[] argList);



    /** Public constructor. This constructor should not be used by iApp */

   public Asset()
    {
	  episodeNumber = -1;
      assetID       = null;
      uri           = null;
      synopsis      = null;
    }

   /**
     * Constructor
     * Gets the asset with URI of current entry. This can be used to start a new VOD session.
     *
     * @throws VODException     if an error occurs.
     *                          The following VODException error codes are supported:
     *                          VOD_ERROR_NO_ETHERNET_CONN
     *                          VOD_ERROR_NO_IP_NETWORK_CONN
     *                          VOD_ERROR_NO_OIG_CONN
     *                          VOD_ERROR_UNKNOWN
     */
     public Asset(String uri) throws VODException
     {
       Object[] argList = new Object[1] ;
       argList[0] = uri;

       final int status = nativeMethod(OPID_NAT_GET_ASSET_DATA , argList);
        if(status != 0)
        {
          throw new VODException(status,"Unable to get asset info");
        }
     }

    //setID added for VOD2 scenario
    /**
     * Sets the asset ID for current asset.
     *
     * Note: This method is added to support Cable VOD application that uses VOD-2 Metadata structures.
     *       This asset ID should not be accessed by the application directly.
     * @param assetID - An asset ID string.
     *
     */
    public void setID(String assetID)
    {
        if (assetID == null)
        {
            throw new IllegalArgumentException("Invalid String(null) Id is provided ");
        }

        this.assetID = assetID;
    }
    
   /**
     * Sets the Service information needed for VOD Session.
     *
     * @param serviceID 		  Service ID
	 * @param transportStreamID   Transport ID
	 * @param originalNetworkID   Network ID
     *
     * @throws IllegalArgumentException     if Negative parameters are passed.
     */
	 public void setServiceInfo(int serviceID, int transportStreamID, int originalNetworkID)
	 {
	 	if( (serviceID < 0) || (transportStreamID < 0) || (originalNetworkID < 0) )
		{
			throw new IllegalArgumentException("Invalid Input Parameter for Service Infomation");
		}

		this.serviceID			= serviceID;
		this.transportStreamID	= transportStreamID;
		this.originalNetworkID 	= originalNetworkID;
	}

    /**
     * Gets the asset ID of current entry. This can be used to start a new VOD session.
     *
     * @return An string that is the asset ID.
     *
     * @throws VODException     if an error occurs.
     *                          The following VODException error codes are supported:
     *                          VOD_ERROR_NO_ETHERNET_CONN
     *                          VOD_ERROR_NO_IP_NETWORK_CONN
     *                          VOD_ERROR_NO_OIG_CONN
     *                          VOD_ERROR_UNKNOWN
     */
    public String getId() throws VODException
    {
        if (assetID == null)
        {
            throw new VODException(VODException.VOD_ERROR_UNKNOWN);
        }

        return assetID;
    }


    /**
     * Gets the asset URI string to identify the current entry.
     * This can be used to query the CA status of the asset using the
     * com.nds.core.iVideoGuard.queryCaStatus() method.
     *
     * @return A string that is a URI that identifies the asset.
     */
    public String getUri()
    {
        if (uri == null)
        {
            uri = "oig:/" + originalNetworkID + "/" + transportStreamID + "/" + serviceID + "/" + eventID;
        }
        return uri;
    }


    /**
     * Gets the title of the current entry.
     *
     * @return A string that is the title.
     */
    public String getTitle()
    {
        return title;
    }


    /**
     * Gets the duration of the current entry.
     *
     * @return An integer that is the duration in seconds.
     */
    public int getDuration()
    {
        return duration;
    }


    /**
     * Gets the genre of the current entry.
     *
     * @return An integer that is the genre. This is typically a DVB genre as defined in EN 300 468.
     */
    public int getGenre()
    {
        return genre;
    }


    /**
     * Gets the sub genre of the current entry.
     *
     * @return An integer that is the sub genre. This is typically a DVB genre as defined in EN 300 468.
     */
    public int getSubGenre()
    {
        return subGenre;
    }


    /**
     * Gets the user nibbles of the current entry.
     *
     * @return An integer that is the user nibbles 1 & 2.
     */
    public int getUserNibbles()
    {
        return userNibbles;
    }


    /**
     * Gets the parental rating of the current entry.
     *
     * @return An integer that is the parental rating.
     */
    public int getParentalRating()
    {
        return parentalRating;
    }


    /**
     * Gets the synopsis of the current entry.
     *
     * @return The synopsis string.
     *
     * @throws VODException     if an error occurs.
     *                          The following VODException error codes are supported:
     *                          VOD_ERROR_NO_ETHERNET_CONN
     *                          VOD_ERROR_NO_IP_NETWORK_CONN
     *                          VOD_ERROR_NO_OIG_CONN
     *                          VOD_ERROR_UNKNOWN
     */
    public String getSynopsis() throws VODException
    {
        if (synopsis == null)
        {
            throw new VODException(VODException.VOD_ERROR_UNKNOWN);
        }

        return synopsis;
    }


    /**
     * Queries whether the current entry is PPV.
     *
     * @return A Boolean value that is set to true if the event is PPV or false otherwise.
     */
    public boolean isPPV()
    {
        return ppv;
    }


   /**
    *This function returns episode number.If this is an event of Series then valid episode number returns otherwise -1.
	*/
	public int getEpisodeNumber()
	 {
	   return this.episodeNumber;
	 }


   /**
    * Sets the URL String and type of URL.
    *
	* @param urlString Valid URL as string
	* @param urlType   URL type should be URL_TYPE_RTSP
	*/
    public void setURLString(String urlString, int urlType)
    {
	   if(!isValidURLString(urlString))
       {
          throw new IllegalArgumentException("Illegal urlString specified. Only RTSP URLs are supported.");
       }
       else if(urlType != this.URL_TYPE_RTSP)
       {
          throw new IllegalArgumentException("Illegal urlType specified. Use URL_TYPE_RTSP.");
       }

       this.urlString = urlString.trim();
	   this.urlType   = urlType;
    }

   /**
    * Returns URL string.
	*/
     public String getURLString()
     {
	   return this.urlString;
	 }

   /**
    *  Returns URL type as integer.
	*/
    public int getURLType()
    {
	   return this.urlType;
	}


    /**
     * Validates the URL String.
     */
    private boolean isValidURLString(String urlString)
    {
       boolean isValid = true;

       if(urlString != null)
       {
    	   final String tempStr = urlString.trim().toLowerCase();
	       if(tempStr.compareTo("") == 0 ||
              tempStr.startsWith("rtsp://") == false)
           {
                isValid = false;
           }
       }
       else
       {
           isValid = false;
       }

       return isValid;
    }

} /* End of class Asset */



