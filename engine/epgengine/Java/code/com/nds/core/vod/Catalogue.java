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
*  Task/Module Name    :  com.nds.core.vod.Catalogue class
*  File Name           :  Catalogue.java
*  Author              :  Sushovan Sarkar
*  Originated          :  Sushovan Sarkar
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   sushovans  $$Date:   May 19 2006 16:58:20  $
*
******************************************************************************/


package com.nds.core.vod;



/**
 * This class is used to access content listings for VOD assets that are available from the VOD server.
 * For more information see {@link com.nds.core.vod.CatalogueIterator}
 * & {@link com.nds.core.vod.Asset}.</br></br></br>
 *
 * Code Example:</br>
 *     Catalogue nextCat;</br>
 * </br>
 *      try</br>
 *      {</br>
 *          // Create a new catalogue object</br>
 *          cat = new Catalogue(10,                         // 10 entries</br>
 *                              12345,                      // Bouquet ID</br>
 *                              null,                       // No match</br>
 *                              Catalogue.CAT_DIR_UP,       // Search up</br>
 *                              FILTER_FLAG_NONE,           // Flags</br>
 *                              0x14)                       // Comedy</br>
 *
 *          // Display the new catalogue listing</br>
 *          displayListing(cat);</br>
 *      }</br>
 *      catch(VODException e)</br>
 *      {</br>
 *      }</br>
 *  ...</br>
 * </br>
 *  public boolean keyDown(java.awt.Event ev, int keycode)</br>
 *  {</br>
 *   switch(ev)</br>
 *   {</br>
 *      case STBEvent.CHANNEL_UP:</br>
 * </br>
 *          // Get the next ascending block of entries</br>
 *          nextCat = cat.getNext();</br>
 * </br>
 *          // Display the new listing</br>
 *          displayListing(nextCat);</br>
 *          break;</br>
 * </br>
 *      case STBEvent.CHANNEL_DOWN:</br>
 * </br>
 *          // Get the next descending block of entries </br>
 *          nextCat = cat.getPrevious(); </br>
 * </br>
 *          // Display the new listing </br>
 *          displayListing(nextCat); </br>
 *          break; </br>
 * </br>
 *      default: </br>
 *          break; </br>
 *   } </br>
 * return true; </br>
 *  } </br>
 * </br>
 *  private void displayListing(Catalogue dispCat) </br>
 *  { </br>
 *      ... </br>
 *  } </br>
 *
 *
 */
public class Catalogue
{
    /************************************************************************
    *               Public static final constants                           *
    ************************************************************************/
    /**
     * A direction identifier to indicate an ascending search direction.
     */
    public static final int CAT_DIR_UP = 0;

    /**
     * A direction identifier to indicate a descending search direction.
     */
    public static final int CAT_DIR_DOWN = 1;

    /**
     * Include all genre in the catalogue.
     */
    public static final int ALL_GENRE = 0;

    /**
     * Include all sub_genre in a same genre group.
     */
    public static final int ALL_SUB_GENRE = -1;

    /**
     * Do not filter by flags.
     */
    public static final int FILTER_FLAG_NONE = 0x00;

    /**
     * Only include events marked as PPV.
     */
    public static final int FILTER_FLAG_PPV = 0x01;


    /************************************************************************
    *               Private static final constants                          *
    ************************************************************************/
    /*
     * Sort type A to Z
     */
    private static final int SORT_A_Z = 0;

    /*
     * New catalogue
     */
    private static final int NEW_CATALOGUE = 2;

    /*
     * Next catalogue
     */
    private static final int NEXT_CATALOGUE = 1;

    /*
     * Previous catalogue
     */
    private static final int PREVIOUS_CATALOGUE = 0;

    /*
     * Native return OK
     */
    private static final int OK = 0;

    /*
     * Max valid genre
     */
    private static final int MAX_GENRE = 15;

    /*
     * Max valid sub_genre
     */
    private static final int MAX_SUB_GENRE  = 15;






    /************************************************************************
    *                   Native Functions                                    *
    ************************************************************************/
    private native int natGetCatalogue(int createReason);
    private static native int natSetCatalogueID(int catalogueID);


    /************************************************************************
    *                   Local Variables                                     *
    ************************************************************************/
    /* IMPORTANT: DO NOT CHANGE THE ORDER OF THESE LOCAL CLASS FIELDS
       AS THE NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN.
       LOCAL CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER LOCAL
       CLASS FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE
       REGARDLESS OF THE ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE
       REFLECTS THE ACTUAL LAYOUT IN THE NATIVE STRUCTURE.
    */

    /* For storing catalogue */
    private Asset[] assetList;
    private Asset   refLocation;
    private String  titleStringMatch;
    private Catalogue   nextCatalogue;
    private Catalogue   prevCatalogue;

    /* Search/filter criteria */
    private int     searchCriteria_maxEntries;
    private int     searchCriteria_srmId;
    private int     searchCriteria_direction;
    private int     searchCriteria_sort_type;
    private int     searchCriteria_bouquet;
    private int     searchCriteria_filterFlags;
    private int     searchCriteria_genre;
    private int     searchCriteria_subGenre;
    private int     numEntriesAvailable;


    /* If it is in ascending (CAT_DIR_DOWN) or decending (CAT_DIR_UP) order */
    /* All child catalogues inherits this field */
    private int     catalogueDirection;


    /************************************************************************
    *                   Constructors                                        *
    ************************************************************************/
    /**
     * Constructor which creates a new Catalogue object capable of containing maxEntries.
     * In this case we are not taking genre & subGenre as argument,
     * so will use ALL_GENRE for both genre & subGenre.
     * When creating catalogue, it will first filter with all filter criteria and
     * then it will search reference asset by stringMatch from filtered list. </br> </br>
     * How is catalogue event list selected to create a catalogue object? :
     * 1. Sort and filter(by filter_flag and genre-subGenre) whole list of events. </br>
     * 2. Select direction for searching string match (same as direction argument). </br>
     * 3. Search string match (int the direction given). </br>
     * 4. Try to get <CODE>maxEntries</CODE> number of event in the given direction. </br>
     *
     * @param   maxEntries  An integer that specifies the maximum number of entries the Catalogue is to contain.
     *                      The number of entries in the catalogue is determined by the number of entries that
     *                      can be retrieved from the on-demand server in a single request.
     *
     * @param   srmId       An integer that identifies the Session Resource Manager to use
     *                      for generating the catalogue. This value maps to DVB-serviceId.
     *
     * @param   bouquet     An integer that identifies the bouquet id of the entries required
     *                      in the content list.
     *
     * @param   stringMatch A string which is compared against the beginning of asset titles.
     *                      If a match occurs the asset is used as the location point from which
     *                      to generate the catalogue listing.  A value of null can be specified
     *                      to indicate no string match.
     *
     * @param   direction   An integer that identifies whether the content list should be ascended or
     *                      descended from location point. The following values are supported:
     *                      CAT_DIR_UP
     *                      CAT_DIR_DOWN
     *                      If any other value is passed then exception will be thrown.
     *
     * @param   filterFlags Used to specify additional filtering.
     *                      The following values are supported:
     *                      FILTER_FLAG_NONE
     *                      FILTER_FLAG_PPV
     *                      If any other value is passed then exception will be thrown.
     *
     * @throws  VODException    if an error occurs.
     */
    public Catalogue(final int maxEntries,
    		final int srmId,
                     final int bouquet,
                     final String stringMatch,
                     final int direction,
                     final int filterFlags) throws VODException
    {
        /* Check for illegal arguments */
        if (   ((direction != CAT_DIR_DOWN) && (direction != CAT_DIR_UP))
            || ((filterFlags != FILTER_FLAG_NONE) && (filterFlags != FILTER_FLAG_PPV))
            || (maxEntries <= 0)
           )
        {
            throw new VODException(VODException.VOD_ERROR_UNKNOWN, "Illegal catalogue argument");
        }

        /* For first catalogue, reference Asset is null */
        initialize(maxEntries,
                   srmId,
                   bouquet,
                   stringMatch,
                   null,
                   direction,
                   filterFlags,
                   ALL_GENRE,
                   ALL_SUB_GENRE,
                   NEW_CATALOGUE);
    }


    /**
     * Constructor which creates a new Catalogue object capable of containing maxEntries.
     * In this case we are not taking   subGenre as argument, so will use  ALL_GENRE as subGenre
     * When creating catalogue, it will first filter with all filter criteria and
     * then it will search reference asset by stringMatch from filtered list. </br>
     * How is catalogue event list selected to create a catalogue object? :
     * 1. Sort and filter(by filter_flag and genre-subGenre) whole list of events. </br>
     * 2. Select direction for searching string match (same as direction argument). </br>
     * 3. Search string match (int the direction given). </br>
     * 4. Try to get <CODE>maxEntries</CODE> number of event in the given direction. </br>
     *
     * @param   maxEntries  An integer that specifies the maximum number of entries the Catalogue is to contain.
     *                      The number of entries in the catalogue is determined by the number of entries that
     *                      can be retrieved from the on-demand server in a single request.
     *
     * @param   srmId       An integer that identifies the Session Resource Manager to use
     *                      for generating the catalogue. This value maps to DVB-serviceId.
     *
     * @param   bouquet     An integer that identifies the bouquet id of the entries required
     *                      in the content list.
     *
     * @param   stringMatch A string which is compared against the beginning of asset titles.
     *                      If a match occurs the asset is used as the location point from which
     *                      to generate the catalogue listing.  A value of null can be specified
     *                      to indicate no string match.
     *
     * @param   direction   An integer that identifies whether the content list should be ascended or
     *                      descended from location point. The following values are supported:
     *                      CAT_DIR_UP
     *                      CAT_DIR_DOWN
     *                      If any other value is passed then exception will be thrown.
     *
     * @param   filterFlags Used to specify additional filtering.
     *                      The following values are supported:
     *                      FILTER_FLAG_NONE
     *                      FILTER_FLAG_PPV
     *                      If any other value is passed then exception will be thrown.
     *
     * @param   genre       An integer that identifies the genre of entries required in the content list.
     *                      This would typically be a DVB genre as defined in EN 300 468.
     *                      Can be set to ALL_GENRE. If it is not ALL_GENRE, then the value must be between (1-15),
     *                      otherwise exception will be thrown.
     *
     *
     * @throws  VODException    if an error occurs.
     */
    public Catalogue(final int maxEntries,
    		final int srmId,
    		final int bouquet,
    		final String stringMatch,
    		final int direction,
    		final int filterFlags,
    		final int genre) throws VODException
    {
        /* Check for illegal arguments */
        if (   ((direction != CAT_DIR_DOWN) && (direction != CAT_DIR_UP))
            || ((filterFlags != FILTER_FLAG_NONE) && (filterFlags != FILTER_FLAG_PPV))
            || ((genre < 0) || (genre > MAX_GENRE))
            || (maxEntries <= 0)
           )
        {
            throw new VODException(VODException.VOD_ERROR_UNKNOWN, "Illegal catalogue argument");
        }

        /* For first catalogue, reference Asset is null */
        initialize(maxEntries,
                   srmId,
                   bouquet,
                   stringMatch,
                   null,
                   direction,
                   filterFlags,
                   genre,
                   ALL_SUB_GENRE,
                   NEW_CATALOGUE);
    }


    /**
     * Constructor which creates a new Catalogue object capable of containing maxEntries.
     * When creating catalogue, it will first filter with all filter criteria and
     * then it will search reference asset by stringMatch from filtered list. </br>
     * How is catalogue event list selected to create a catalogue object? :
     * 1. Sort and filter(by filter_flag and genre-subGenre) whole list of events. </br>
     * 2. Select direction for searching string match (same as direction argument). </br>
     * 3. Search string match (int the direction given). </br>
     * 4. Try to get <CODE>maxEntries</CODE> number of event in the given direction. </br>
     *
     * @param   maxEntries  An integer that specifies the maximum number of entries the Catalogue is to contain.
     *                      The number of entries in the catalogue is determined by the number of entries that
     *                      can be retrieved from the on-demand server in a single request.
     *
     * @param   srmId       An integer that identifies the Session Resource Manager to use
     *                      for generating the catalogue. This value maps to DVB-serviceId.
     *
     * @param   bouquet     An integer that identifies the bouquet id of the entries required
     *                      in the content list.
     *
     * @param   stringMatch A string which is compared against the beginning of asset titles.
     *                      If a match occurs the asset is used as the location point from which
     *                      to generate the catalogue listing.  A value of null can be specified
     *                      to indicate no string match.
     *
     * @param   direction   An integer that identifies whether the content list should be ascended or
     *                      descended from location point. The following values are supported:
     *                      CAT_DIR_UP
     *                      CAT_DIR_DOWN
     *                      If any other value is passed then exception will be thrown.
     *
     * @param   filterFlags Used to specify additional filtering.
     *                      The following values are supported:
     *                      FILTER_FLAG_NONE
     *                      FILTER_FLAG_PPV
     *                      If any other value is passed then exception will be thrown.
     *
     * @param   genre       An integer that identifies the genre of entries required in the content list.
     *                      This would typically be a DVB genre as defined in EN 300 468.
     *                      Can be set to ALL_GENRE. If it is not ALL_GENRE, then the value must be between (1-15),
     *                      otherwise exception will be thrown.
     *
     * @param   subGenre    An integer that identifies the sub genre of entries required in the content list.
     *                      Can be set to ALL_SUB_GENRE. If it is not ALL_SUB_GENRE, then the value must be between (0-15),
     *                      otherwise exception will be thrown.
     *
     * @throws  VODException    if an error occurs.
     */
    public Catalogue(final int maxEntries,
    		final int srmId,
                     final int bouquet,
                     final String stringMatch,
                     final int direction,
                     final int filterFlags,
                     final int genre,
                     final int subGenre) throws VODException
    {
        /* Check for illegal arguments */
        if (   ((direction != CAT_DIR_DOWN) && (direction != CAT_DIR_UP))
            || ((filterFlags != FILTER_FLAG_NONE) && (filterFlags != FILTER_FLAG_PPV))
            || ((genre < 0) || (genre > MAX_GENRE))
            || (((subGenre < 0) || (subGenre > MAX_SUB_GENRE)) && (subGenre != ALL_SUB_GENRE))
            || (maxEntries <= 0)
           )
        {
            throw new VODException(VODException.VOD_ERROR_UNKNOWN, "Illegal catalogue argument");
        }

        /* For first catalogue, reference Asset is null */
        initialize(maxEntries,
                   srmId,
                   bouquet,
                   stringMatch,
                   null,
                   direction,
                   filterFlags,
                   genre,
                   subGenre,
                   NEW_CATALOGUE);
    }


    /*
     * Constructor for creating objects for getNext() and getPrevious() functions, for internal use only
     */
    private Catalogue(final int maxEntries,
    		final int srmId,
                      final int bouquet,
                      final String stringMatch,
                      final Asset refAsset,
                      final int catalogueDirection,
                      final int filterFlags,
                      final int genre,
                      final int subGenre,
                      final int createReason,
                      final Catalogue createdFrom) throws VODException
    {
        /* For child catalogues, string match is null */
        initialize(maxEntries,
                   srmId,
                   bouquet,
                   stringMatch,
                   refAsset,
                   catalogueDirection,
                   filterFlags,
                   genre,
                   subGenre,
                   createReason);

        /* Set newly created catalogue's next/previous catalogue */
        switch(createReason)
        {
            case NEXT_CATALOGUE:
                prevCatalogue = createdFrom;
                break;
            case PREVIOUS_CATALOGUE:
                nextCatalogue = createdFrom;
                break;
            default:
				break;
        }
    }


    /************************************************************************
    *                    Functions                                          *
    ************************************************************************/
    /**
     * Requests the next block of catalogue entries from the VOD system.
     * If next block is not available then it will throw VODException.
     *
     * @return  A new Catalogue object containing the next block of catalogue entries.
     *          The new catalogue inherits the attributes of the previous catalogue on
     *          which the method was invoked.
     *
     * @throws  VODException    if an error occurs.
     */
    public Catalogue getNext() throws VODException
    {
        /* In this case use last element of the catalogue as reference */
    	final Asset refAsset = assetList[numEntriesAvailable - 1];
    	final String stringMatch = refAsset.getTitle();

        if (nextCatalogue == null)
        {
            /* Create catalogue object with all inherited search criterias and direction */
            nextCatalogue = new Catalogue(searchCriteria_maxEntries,
                                          searchCriteria_srmId,
                                          searchCriteria_bouquet,
                                          stringMatch,
                                          refAsset,
                                          catalogueDirection,
                                          searchCriteria_filterFlags,
                                          searchCriteria_genre,
                                          searchCriteria_subGenre,
                                          NEXT_CATALOGUE,
                                          this);
        }

        return nextCatalogue;
    }


    /**
     * Requests the previous block of catalogue entries from the VOD system.
     * If previous block is not available then it will throw VODException.
     *
     * @return  A new Catalogue object containing the previous block of catalogue entries.
     *          The new catalogue inherits the attributes of the previous catalogue on
     *          which the method was invoked.
     *
     * @throws  VODException    if an error occurs.
     */
    public Catalogue getPrevious() throws VODException
    {
        /* In this case use first element of the catalogue as reference */
    	final Asset refAsset = assetList[0];
    	final String stringMatch = refAsset.getTitle();

        if (prevCatalogue == null)
        {
            /* Create a empty catalogue first */
            prevCatalogue = new Catalogue(searchCriteria_maxEntries,
                                          searchCriteria_srmId,
                                          searchCriteria_bouquet,
                                          stringMatch,
                                          refAsset,
                                          catalogueDirection,
                                          searchCriteria_filterFlags,
                                          searchCriteria_genre,
                                          searchCriteria_subGenre,
                                          PREVIOUS_CATALOGUE,
                                          this);

            /* For every get previous we need to reverse the catalogue */
            prevCatalogue.reverse();
        }

        return prevCatalogue;
    }


    /**
     * Creates an iterator for traversing the catalogue entries.
     *
     * @return  A reference to the created CatalogueIterator object.
     */
    public CatalogueIterator iterator()
    {
        return new CatalogueIterator(assetList, numEntriesAvailable);
    }


    /**
     * Creates an array containing all of the catalogue entries.
     * Array may be bigger than available vod events in this catalogue object.
     * Application developer MUST use getNumberOfEntries() method to
     * determine the number of entries that have been placed in the array.
     *
     * @return  An array of Asset objects that are the catalogue entries.
     */
    public Asset[] toArray()
    {
        return assetList;
    }


    /**
     * Gets the number of entries in the Catalogue object.
     *
     * @return  An integer that is the number of entries.
     */
    public int getNumberOfEntries()
    {
        return numEntriesAvailable;
    }



    /*
     * Initialization function for internal use only
     * This will do all the private data initialization of this object and
     * will call native function to get the catalogue data loaded in assetList(private Asset[] assetList)
     */
    private void initialize(final int maxEntries,
    		final int srmId,
                            final int bouquet,
                            final String stringMatch,
                            final Asset refAsset,
                            final int catalogueDirection,
                            final int filterFlags,
                            final int genre,
                            final int subGenre,
                            final int createReason) throws VODException
    {
        /* Store direction in catalogueDirection(= ascending/decending) */
        this.catalogueDirection = catalogueDirection;

        /* First store search criteria in a local storage,
           this data is to be used by getNext() and getPrevious() */
        this.searchCriteria_maxEntries  = maxEntries;
        this.searchCriteria_srmId       = srmId;
        this.searchCriteria_sort_type   = SORT_A_Z;
        this.searchCriteria_bouquet     = bouquet;
        this.searchCriteria_filterFlags = filterFlags;
        this.searchCriteria_genre       = genre;
        this.searchCriteria_subGenre    = subGenre;

        /* String match for this ctalogue, this string will be used as reference locator */
        this.titleStringMatch = stringMatch;

        /* Create output Asset array */
        assetList = new Asset[maxEntries];
        for (int i = 0; i < maxEntries; i++)
        {
            assetList[i] = new Asset();
        }

        /* Calculate direction for native function & reference location */
        switch(createReason)
        {
            case NEW_CATALOGUE:
                /* Then direction is same as catalogueDirection */
                this.searchCriteria_direction = catalogueDirection;
                break;

            case NEXT_CATALOGUE:
                /* Then direction is same as catalogueDirection */
                this.searchCriteria_direction = catalogueDirection;
                this.refLocation = refAsset;
                break;

            case PREVIOUS_CATALOGUE:
                /* Here direction is opposite of catalogueDirection */
                this.searchCriteria_direction = (catalogueDirection == CAT_DIR_DOWN) ? CAT_DIR_UP : CAT_DIR_DOWN;
                this.refLocation = refAsset;
                break;
            
            default:
				break;
        }

        /* Calling native function to get catalogue data */
        final int status = natGetCatalogue(createReason);


        if (status != OK)
        {
            throw new VODException(status);
        }

    }


    /*
     * Reverse the catalogue, for internal use only
     */
    private void reverse()
    {
        Asset temp;

        for (int i = 0; i < (numEntriesAvailable/2); i++)
        {
            temp = assetList[i];
            assetList[i] = assetList[numEntriesAvailable - 1 - i];
            assetList[numEntriesAvailable - 1 - i] = temp;
        }

    }
	/**
	 * Method to set the catalouge ID with middleware.
	 * 
	 * @param catalougeID
	 *            VOD catalouge ID.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed catalougID is in nagative range.
	 * @throws VODException
	 *             If failed to set STB cataloug ID with lower layer.
	 */
	public static void setCatalogueID(final int catalogueID) throws VODException,
			IllegalArgumentException {
		int ret;

		if (catalogueID < 0) {
			throw new IllegalArgumentException("Invalid Catalouge ID");
		}
		ret = natSetCatalogueID(catalogueID);
		if (ret == -1) {
			throw new VODException(VODException.VOD_SNMP_SET_FAILED);
		}
	}
} /* End of interface Catalogue */



