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
*  Project Name        :  series based on demand servise
*  Task/Module Name    :  com.nds.core.serives.ProgramGroupSearch class
*  File Name           :  ProgramGroupSearch.java
*  Author              :  Vinod Kumar Mishra
*  Originated          :  Vinod Kumar Mishra
*
******************************************************************************/

package com.nds.core.service;

/**
  * This class searches one or more program groups based on search criteria.
  * In order to perform search operation, the application needs to set the
  * search criteria. These criteria may be set at the time of constructing
  * the object. Otherwise application can set these values using set methods.
  * Application may continue searching by using next methods. Whenever a set
  * method is invoked then any search after that point shall be considered
  * as a new search request. Old search state is reset. Default search
  * criteria shall be used if the application doesn’t set any specific criteria.
  */
public  class  ProgramGroupSearch
{
   /************************************************************************
    *               Private Data Member                                    *
    ************************************************************************/

    private ProgramGroup []programGroupList;          // List of Program groups (Series or xPush anything)
    private ProgramGroup []returnProgramGroupList;    // Local caching
    private ProgramGroup refProgramGroup;             // Reference string required to initiate a new query

    private String searchString;                      // iApp interested search string
    private int bouquetId;                            // Bouquet Id sent by Broadcaster or VOD/IP
    private int sortType;                             // Sort types can be A to Z

    private int maxNoOfProgramGroupEntries;           // set the value for maximum number of program group returned at a time.
    private int programGroupId;                       // An integer variable to uniquely identify each program group.

    private int numberOfAvailableProgramGroups;       // It returns  total number of program groups in the cache, value can be <= maxNoOfProgramGroupEntries.
    private int genre;                                // Genre
    private int subGenre;                             // Sub genre.

    private int programGroupType;                     // Can be serier or xPush (in future)
    private int contentFilter;                        // Content can be 0, 1 or 2

    private int direction;                            // Forward or Backward
    private int newSearch;                            // may not be required??

    private int includeCurrent;                       // Search criteria include current.
    private int gotNull;                              // Internal use


    /*
     * this is a operation  Id for get program group list. this operation Id
     * is need to pass in native method.
     */
    private static final int OPID_NAT_GET_PROGRAM_GROUP_LIST  = 0x01;



   /************************************************************************
    *               Public static final constants                                                                      *
    ************************************************************************/


   /**
     * This attribute specifies that search results will include all genre.
     */
     public static final int GENRE_ALL = 0;

   /**
     * This attribute specifies that search results will include all sub genre.
     */
    public static final int SUB_GENRE_ALL = -1;

   /**
     * This attribute specifies that maximum number of program groups that
     * could be returned in response.
     */
    public static final int DEFAULT_MAX_NUMBER_OF_PROG_GROUP_ENTRIES = 8;

   /**
     *  This attribute specifies that search results will include all bouquet ids.
     */
    public static final byte BOUQUET_ID_ALL = 0;

   /**
     * This attribute specifies that search results will include only series type
     * program groups.
     */
    public static final byte PROGRAM_GROUP_TYPE_SERIES  = 0;

   /**
     * This attribute specifies that only braodcast and on demand content shall be searched.
     */
    public static final byte CONTENT_FILTER_BROADCAST_AND_ON_DEMAND = 0;


    /**
     * This attribute specifies that only braodcast content shall be searched.
     */
    public static final byte CONTENT_FILTER_BROADCAST_ONLY = 1;


    /**
     * This attribute specifies that only on demand content shall be searched.
     */
    public static final byte CONTENT_FILTER_ON_DEMAND_ONLY = 2;


   /************************************************************************
    *               private static final constants                         *
    ************************************************************************/

    /*
     * Maximum valid value for Genre is 15.
     */
    private static final int MAX_GENRE = 15;

    /*
     * Maximum valid value for Genre is 15.
     */
    private static final int MAX_SUB_GENRE  = 15;

    /*
     * Attribute indicating that alphabetical sorting need to be done for searching.
     */
    private static final byte SORT_A_Z = 0;

    /*
     * This attribute indicating that maximum value for content filter  is 3.
     */
    private static final byte MAX_CONTENT_FILTER = 3;


    /*
     * Maximum value '16' can be  set as maximum number of program group entries.
     */
    private static final byte MAX_NUMBER_OF_PROG_GROUP_ENTRIES = 16;

    /*
     * This variable is true if search string is set, otherwise false
     */
    private static boolean newSearchString = false;


   /************************************************************************
    *                Member Function/Cunstructor                           *
    ************************************************************************/

    /*
     * Standard generic method of ProgramGroupSearch class.Depends on the
     * operation id it process the request.
     */
    private native int nativeMethod(int opertionId, Object[] argList);



   /**
     * Default Constructor. If iApp doesn't set any search criteria then this
     * constructor creates the object with default values for all search criteria
     * of the program group.
     * <BR><B>Default search criteria:</B>
     * <pre>
     *  bouquetId                  = BOUQUET_ID_ALL;
     *  maxNoOfProgramGroupEntries = MAX_NUMBER_OF_PROG_GROUP_ENTRIES;
     *  searchString               = null;
     *  includeCurrent             = true;
     *  genre                      = GENRE_ALL;
     *  subGenre                   = SUB_GENRE_ALL;
     *  programGroupType           = PROGRAM_GROUP_TYPE_SERIES
     *  contentFilter              = CONTENT_FILTER_ON_DEMAND_ONLY
     * </pre>
     */
     public  ProgramGroupSearch()
     {
        this.bouquetId = BOUQUET_ID_ALL;
        this.direction = 0;             // 0  - down, 1 - up direction.
        this.maxNoOfProgramGroupEntries = DEFAULT_MAX_NUMBER_OF_PROG_GROUP_ENTRIES;
        this.numberOfAvailableProgramGroups =0;
        this.searchString = null;
        this.includeCurrent = 1;
        this.genre = GENRE_ALL;
        this.subGenre = SUB_GENRE_ALL;
        this.programGroupType  = PROGRAM_GROUP_TYPE_SERIES;
        this.newSearch = 1;
        this.contentFilter = CONTENT_FILTER_ON_DEMAND_ONLY;
        this.gotNull = 0;
        this.returnProgramGroupList = null;
        this.programGroupId = 0;
     }

    /**
     * <pre>
     * Parametrized Constructor with search criteria.
     * Application can set all search criteria using this constructor.
     *
     * @param genre
     *                                    An integer that specifies the genre to be searched. This could typically be a DVB genre as defined in EN 300 468.
     *                                    GENRE_ALL - For searching all genres.
     *                                    Specific genre value should be a positive number between 0 and 15
     * @param subgenre
     *                                    An integer that specifies the genre to be searched. This could typically be a DVB sub genre as defined in EN 300 468.
     *                                    SUB_GENRE_ALL - For searching all sub genres.
     *                                    Specific sub genre value should be a positive number between 0 and 15
     * @param maxNoOfProgramGroupEntries
     *                                    An integer that specifies the maximum number of program groups that may be returned to the application. The number of entries in the program group search is determined by the number of entries that can be retrieved from the on-demand server in a single request.
     *                                    This value must be between 1 and 16
     * @param bouquetId
     *                                    An integer that identifies the bouquet id of the entries required in the content list.
     *                                    Any valid bouquet ID. ( Between 0 and 2^16 - 1)
     * @param searchString
     *                                    A string which is compared against the beginning of program group names.
     *                                    null - Search all group names.
     *                                    If a string is specified then group names matching the string shall be returned.
     * @param includeCurrent
     *                                    true - includes first program group that matches the search string.
     *                                    false - excludes first program group that matches the search string.
     * @param progGroupId                 Sets program group Id for search criteria.This must be set zero(0).This field range is 0 to 2^16 -1.
     * @param programGroupType
     *                                    Sets program group type for search criteria
     *                                    PROGRAM_GROUP_TYPE_SERIES - Only series groups could be searched. No other value is not supported.
     * @param contentFilter
     *                                    Sets content filter for search criteria. it should be having any one of following values:
     *                                    CONTENT_FILTER_ON_DEMAND_ONLY - This is the only value supported.
     *                                    CONTENT_FILTER_BROADCAST_AND_ON_DEMAND - For future use.
     *                                    CONTENT_FILTER_BROADCAST_ONLY - For future use
     *
     * @throws IllegalArgumentException   This exception will be thrown if any of the arguments is invalid or out of range.
     * </pre>
     */
     public  ProgramGroupSearch(int genre,
                                int subgenre,
                                int maxNoOfProgramGroupEntries,
                                int bouquetId,
                                String searchString,
                                boolean includeCurrent,
                                int progGroupId,
                                int programGroupType,
                                byte contentFilter) throws IllegalArgumentException
     {

          if(
              (genre < GENRE_ALL || genre > MAX_GENRE) || /* Check for valid genre */
              (subGenre < SUB_GENRE_ALL || subGenre > MAX_SUB_GENRE) ||
              (maxNoOfProgramGroupEntries <= 0) ||
              (maxNoOfProgramGroupEntries > MAX_NUMBER_OF_PROG_GROUP_ENTRIES) ||
              (contentFilter < CONTENT_FILTER_BROADCAST_AND_ON_DEMAND || contentFilter >= MAX_CONTENT_FILTER)||
              (bouquetId < 0 || bouquetId >65535) ||
              (progGroupId< 0 || progGroupId > 65535))
          {
              throw new IllegalArgumentException();
          }

          this.genre     = genre ;
          this.subGenre  = subgenre;
          this.bouquetId = bouquetId;
          this.direction = 0;
          this.maxNoOfProgramGroupEntries = maxNoOfProgramGroupEntries;
          this.programGroupId  = progGroupId;
          this.searchString    = searchString;
          this.includeCurrent   = includeCurrent ? 1 : 0;
          this.programGroupType = programGroupType;
          this.newSearch = 1;
          this.contentFilter   = contentFilter;
          this.newSearchString = true;
          this.numberOfAvailableProgramGroups = 0;
          this.gotNull = 0;
          this.returnProgramGroupList = null;

     }

    /**
     * <pre>
     * Function to set the content filter for search criteria.
     *
     * @param contentFilter   Sets content filter for search. It should be having any one of following values,
     *                        CONTENT_FILTER_ON_DEMAND_ONLY - Searches on-demand program groups only.
     *                        CONTENT_FILTER_BROADCAST_AND_ON_DEMAND - For future use.
     *                        CONTENT_FILTER_BROADCAST_ONLY - For future use
     *
     * @throws IllegalArgumentException  This function shall throw this exception if application tries to set any value that is not supported.
     * </pre>
     */

    public void setContentFilter(byte contentFilter) throws IllegalArgumentException
    {
        if(contentFilter <CONTENT_FILTER_BROADCAST_AND_ON_DEMAND || contentFilter >=MAX_CONTENT_FILTER)
        {
            throw new IllegalArgumentException();
        }
        if(this.newSearchString == false)
        {
            this.searchString = null;
        }
        this.contentFilter = contentFilter;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }

    /**
     *<pre>
     * Function to set the genre for search criteria.
     *
     * @param genre   An integer that specifies the genre to be searched. This could typically be a DVB genre as defined in EN 300 468.
     *                 GENRE_ALL - For searching all genres.
     *                 Specific genre value should be a positive number between 0 and 15
     *
     *@throws IllegalArgumentException This function shall throw this exception if application tries to set any value that is out of range.
.
     *
     *</pre>
     */
    public void setGenre(int genre) throws IllegalArgumentException
    {
        if(genre < GENRE_ALL || genre > MAX_GENRE)
        {
            throw new IllegalArgumentException();
        }
        if(!this.newSearchString)
        {
            this.searchString = null;
        }
        this.genre = genre;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }

    /**
     *<pre>
     * Function to set the genre & sub genre for search criteria..
     *
     * @param genre     An integer that specifies the genre to be searched. This could typically be a DVB genre as defined in EN 300 468.
     *                   GENRE_ALL - For searching all genres.
     *                   Specific genre value should be a positive number between 0 and 15
     *
     *  subgenre - An integer that specifies the genre to be searched. This could typically be a DVB sub genre as defined in EN 300 468.
     *                   SUB_GENRE_ALL - For searching all sub genres.
     *                   Specific sub genre value should be a positive number between 0 and 15
     *
     *@throws IllegalArgumentException This function shall throw this exception if application tries to set any value that is out of range.
     *
     *</pre>
     */

    public void setGenre(int genre, int subGenre)throws IllegalArgumentException
    {
        if((genre <GENRE_ALL || genre >MAX_GENRE) ||
            (subGenre <SUB_GENRE_ALL || subGenre >MAX_GENRE))
        {
            throw new IllegalArgumentException();
        }
        if(this.newSearchString == false)
        {
            this.searchString = null;
        }
        this.genre    = genre;
        this.subGenre = subGenre;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }

    /**
     *<pre>
     * Function to set the programGroupType for search criteria.
     *
     * @param programGroupType  Sets program group type to search
     *                           PROGRAM_GROUP_TYPE_SERIES - Only series groups can be searched. No other value is not supported.
     *
     *@throws IllegalArgumentException If program group type is invalid or not supported.
     *
     *</pre>
     */

    public void setProgramGroupType(int programGroupType) throws IllegalArgumentException
    {
        if(programGroupType != PROGRAM_GROUP_TYPE_SERIES)
        {
            throw new  IllegalArgumentException();
        }
        if(this.newSearchString == false)
        {
            this.searchString = null;
        }
        this.programGroupType = programGroupType;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }

    /**
     * <pre>
     * Function to set the  search string for search criteria.
     *
     * @param searchString                A string which is compared against the beginning of program group names.
     *                                     null - Search all group names.
     *                                     If a string is specified then group names matching the string shall be returned.
     *
     *</pre>
     */
    public void setSearchString(String searchString)
    {
        this.searchString = searchString;
        this.newSearch = 1;
        this.newSearchString = true;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
    }


   /**
     *
     *This function sets includecurrent for search criteria.If true,it means that it includes the search string in search result otherwise it does not include.
     *@param  includeCurrent:Boolean IncludeCurrent value is used to decide whether to include or not the search string.
     *<pre>
     *<BR><BR>
     *<B>Example code:</B>
     *if INCLUDE_CURRENT i.e. true
     *
     *Let, iApp is searching for series Friends & include current is true, then result series list will be
     *Friends
     *Friends_1
     *Friends_2
     *.
     *.
     *Friends_n
     *If include current is false then result will be
     *Friends_1
     *Friends_2
     *.
     *
     *</pre>
     */
    public void setIncludeCurrent(boolean includeCurrent)
    {
        if(!this.newSearchString)
        {
            this.searchString = null;
        }
        this.includeCurrent = includeCurrent ? 1 :0;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull = 0;
        this.returnProgramGroupList = null;
    }


    /**
     *
     * Function to set the programGroupId for search criteria.
     *
     * @param  ProgramGroupId : A positive integer that identifies a program group. Program groups matching this id are returned in search response.
     *
     * @throws IllegalArgumentException Throws this exception when program group id is negative.
     * this function is for future use.
     */

    public void setProgramGroupId(int progGroupId) throws IllegalArgumentException
    {
        if(progGroupId < 0)
        {
            throw new IllegalArgumentException();
        }
        this.programGroupId = progGroupId;
        this.newSearch = 1;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }


    /**
     * <pre>
     * Function to set the  bouquetId  for search criteria.
     *
     * @param bouquetId                    An integer that identifies the bouquet ID of the entries required in the content list.
     *                                     Any valid bouquet ID. ( Between 0 and 2^16 - 1)
     *
     * @throws IllegalArgumentException : This exception is thrown if bouquet ID is out of range.
     *
     *</pre>
     */
    public void setBouquetId(int bouquetId) throws IllegalArgumentException
    {   // 65535 is max posible bouquet id as it is 16 bit.
        if(bouquetId <0 || bouquetId >65535)
        {
            throw new IllegalArgumentException();
        }
        if(this.newSearchString == false)
        {
            this.searchString = null;
        }
        this.bouquetId = bouquetId;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull = 0;
        this.returnProgramGroupList = null;
    }


    /**
     *<pre>
     * Function to set the  maximum number of program group entries  for search criteria.
     *
     * @param maxNoOfProgramGroupEntries - An integer that specifies the maximum number of program groups that may be returned to the application. The number of entries in the program group search is determined by the number of entries that can be retrieved from the on-demand server in a single request.
     *                                     This value must be between 1 and 16
     *
     * @throws IllegalArgumentException : If maxNoOfProgramGroupEntries value is out of range then it throws this exception.
     *
     *</pre>
     */

    public void setMaxNumberOfProgramGroupEntries(int maxNoOfProgramGroupEntries) throws IllegalArgumentException
    {
        if(maxNoOfProgramGroupEntries <= 0
            || maxNoOfProgramGroupEntries > MAX_NUMBER_OF_PROG_GROUP_ENTRIES)
        {
            throw new IllegalArgumentException();
        }
        if(this.newSearchString == false)
        {
            this.searchString = null;
        }
        this.maxNoOfProgramGroupEntries = maxNoOfProgramGroupEntries;
        this.newSearch = 1;
        this.numberOfAvailableProgramGroups = 0;
        this.gotNull =0;
        this.returnProgramGroupList = null;
    }

   /**
     *<pre>
     * This function returns the next program group object from the current position on the basis of search criteria as being currently used.The direction will be downwards.If not present then returns NULL.
     *
     * @return An object of Program Group.
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     * <BR><BR>
     * <B>Example code:</B>
     *
     * ProgramGroup progGroup ;
     * progGroup = progGroupSearch.getNextProgramGroup();
     * Object ob;
     * ob = progGroup.getNextProgram();
     * Asset asset  ;
     * if(ob != NULL)
     * {
     *    if(ob instanceof Asset)
     *    {
     *       asset = (Asset)ob;
     *    }
     * }
     *
     *</pre>
     *
     */
    public ProgramGroup getNextProgramGroup() throws ProgramGroupException
    {
        ProgramGroup programGroupObject    = null;
        int tempMaxNoOfProgramGroupEntries = 0;
        int status                         = -1;

        if(this.maxNoOfProgramGroupEntries >0)
        {
            tempMaxNoOfProgramGroupEntries = this.maxNoOfProgramGroupEntries;
            this.maxNoOfProgramGroupEntries = 1;
            status = getProgramGroupListForDownDirection();
            this.maxNoOfProgramGroupEntries = tempMaxNoOfProgramGroupEntries;

            if(status  == 0 && this.numberOfAvailableProgramGroups >0)
            {
                programGroupObject = this.returnProgramGroupList[0];
            }
            else if(this.numberOfAvailableProgramGroups == 0)
            {
                programGroupObject = null;
                this.gotNull = 1;
            }
            else
            {
                throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM GROUP");
            }
        }
        this.newSearchString = false;
        return programGroupObject;
    }

   /**
     *<pre>
     * This function returns the previous program group object from the current position on the basis of search criteria as being currently used.The direction will be upwards.If not present then returns NULL.
     *
     * @return - An object of program group.
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     *<BR>
     *<BR>
     *<B>Example code:</B>
     *
     * ProgramGroup progGroup ;
     * progGroup = progGroupSearch.getPreviousProgramGroup();
     * Object ob;
     * ob = progGroup.getPreviousProgram();
     * Asset asset  ;
     * if(ob != NULL)
     * {
     *     if(ob instanceof Asset)
     *     {
     *        asset = (Asset)ob;
     *     }
     * }
     *</pre>
     */
    public ProgramGroup getPreviousProgramGroup() throws ProgramGroupException
    {
        ProgramGroup programGroupObject    = null;
        int tempMaxNoOfProgramGroupEntries = 0;
        int status                         = -1;

        if(this.maxNoOfProgramGroupEntries >0)
        {
            tempMaxNoOfProgramGroupEntries  = this.maxNoOfProgramGroupEntries;
            this.maxNoOfProgramGroupEntries = 1;

            status = getProgramGroupListForUpDirection();

            this.maxNoOfProgramGroupEntries = tempMaxNoOfProgramGroupEntries;
            if(status == 0 && this.numberOfAvailableProgramGroups >0)
            {
                programGroupObject          = this.returnProgramGroupList[0];
            }
            else if(this.numberOfAvailableProgramGroups == 0)
            {
                programGroupObject = null;
                this.gotNull =1;
            }
            else
            {
                throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM GROUP");
            }
        }
        this.newSearchString = false;
        return programGroupObject;
    }


    /**
     * <pre>
     * Returns next program group list on the basis of search criteria as being currently used.The direction will be downwards.If not present then returns NULL.
     *
     * @return An array of program groups. null indicates that it has reached the end of the list. Application must check the size of the array before using it.
     *
     * <B>Note:</B>
     * The response may contain less number of program groups than requested. This may happen due to
     * the response size limitations. Application should assume that is has reached
     * the end of list only if invokation of getNext methods returns null.
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     * <BR><BR>
     * <B>Example code:</B>
     *
     * ProgramGroup progGroup[] ;
     * progGroup[] = progGroupSearch.getNextProgramGroupList();
     * Object ob[];
     * ob[] = progGroup[i].getNextProgram();
     * Asset asset  ;
     * if(ob != NULL)
     * {
     *    if(ob[i] instanceof Asset)
     *    {
     *        asset = (Asset)ob[i];
     *    }
     *}
     *</pre>
     */
    public ProgramGroup[] getNextProgramGroupList()throws ProgramGroupException
    {
        int             status           = -1;
        ProgramGroup[]  retProgramGroups = null;

        if(this.maxNoOfProgramGroupEntries > 0)
        {

            status =  getProgramGroupListForDownDirection();
            if(status == 0 && this.numberOfAvailableProgramGroups != 0)
            {

                if(this.numberOfAvailableProgramGroups >0)
                {
                    retProgramGroups = new ProgramGroup[this.numberOfAvailableProgramGroups];
                }
                for(int i = 0;i<this.numberOfAvailableProgramGroups;i++)
                {
                    retProgramGroups[i] = this.returnProgramGroupList[i];
                }
            }
            else if(this.numberOfAvailableProgramGroups == 0)
            {
                retProgramGroups = null;
                this.gotNull =1;
            }
            else
            {
                throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM GROUP LIST");
            }
        }
        this.newSearchString = false;
        return retProgramGroups;
    }

    /**
     * <pre>
     * Returns the previous program list on the basis of search criteria as being currently used.The direction will be upwards.If not present then returns NULL.
     *
     * @return An array of program groups. null indicates that it has reached the end of the list. Application must check the size of the array before using it.
     *
     * <B>Note:</B>
     * The response may contain less number of program groups than requested. This may happen due to
     * the response size limitations. Application should assume that it has reached
     * the end of list only if invokation of getPrevious methods returns null.
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     * <BR><BR>
     * <B>Example code:</B>
     *
     * ProgramGroup progGroup ;
     * progGroup = progGroupSearch.getPreviousProgramGroupList();
     * Object ob[];
     * ob = progGroup.getPreviousProgramList();
     * Asset asset  ;
     * if(ob != NULL)
     * {
     *   if(ob[i] instanceof Asset)
     *     {
     *         asset = (Asset)ob;
     *     }
     * }
     * </pre>
     */
    public ProgramGroup[] getPreviousProgramGroupList()throws ProgramGroupException
    {
        int                      status           = 0;
        ProgramGroup[]  retProgramGroups = null;

        if(this.maxNoOfProgramGroupEntries > 0)
        {
            status =  getProgramGroupListForUpDirection();
            if(status == 0)
            {
                if(this.numberOfAvailableProgramGroups >0)
                {
                    retProgramGroups = new ProgramGroup[this.numberOfAvailableProgramGroups];
                    for(int i =0 ; i< this.numberOfAvailableProgramGroups;i++)
                    {
                        retProgramGroups[i] = this.returnProgramGroupList[i];
                    }
                }
            }
            else if(this.numberOfAvailableProgramGroups == 0)
            {
                retProgramGroups = null;
                this.gotNull =1;
            }
            else
            {
                throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM GROUP LIST");
            }
        }
        this.newSearchString = false;
        return retProgramGroups;
    }

    /***********************************************************************************************/
    /* This function calls the native method to get the program group list for  down direction     */
    /***********************************************************************************************/


    private int getProgramGroupListForDownDirection()
    {
        int status                            = -1;
        ProgramGroupSearch programGroupSearch = null;
        Object[] argList                      = new Object[1];

        this.programGroupList = new ProgramGroup[maxNoOfProgramGroupEntries]; //allocate memory depends on max number of program group entries.
        for(int i =0; i<this.maxNoOfProgramGroupEntries;i++)
        {
            this.programGroupList[i] = new ProgramGroup();
        }
        if(this.numberOfAvailableProgramGroups == 0 && this.returnProgramGroupList == null)
        {
            this.refProgramGroup = null;
            this.newSearch       = 1;       //allow first time search
        }
        else
        {
            this.newSearch        = 0;
            this.refProgramGroup  = this.returnProgramGroupList[this.returnProgramGroupList.length - 1];
        }
        programGroupSearch   = this;
        argList[0]           = programGroupSearch;
        this.direction       = 0;

        status = nativeMethod(OPID_NAT_GET_PROGRAM_GROUP_LIST,argList);  // call native method

        if(status == 0)
        {
            if(this.numberOfAvailableProgramGroups >0)
            {
                this.returnProgramGroupList =  new ProgramGroup[this.numberOfAvailableProgramGroups];
                for(int i = 0 ; i < this.numberOfAvailableProgramGroups;i++)
                {
                    this.returnProgramGroupList[i] = this.programGroupList[i];
                }
            }
        }
        this.newSearchString = false;
        return status;
    }

    private int getProgramGroupListForUpDirection()
    {
        int status =  0;
        ProgramGroupSearch programGroupSearch = null;
        Object[]             argList          = new Object[1];

        this.programGroupList = new ProgramGroup[maxNoOfProgramGroupEntries];

        for(int i=0;i<maxNoOfProgramGroupEntries;i++)
        {
            this.programGroupList[i] = new ProgramGroup();
        }

        if(this.numberOfAvailableProgramGroups == 0  && this.returnProgramGroupList == null)
        {
            this.newSearch = 1;
            this.refProgramGroup   = null;
        }
        else
        {
        	final int index = (this.maxNoOfProgramGroupEntries == 1) ? (this.returnProgramGroupList.length -1) : 0;
            this.newSearch       =  0;
            this.refProgramGroup =  this.returnProgramGroupList[index];
           // System.out.println("\nref prog group : " + this.refProgramGroup.getProgramGroupName() );
        }
        programGroupSearch   =  this;
        argList[0]           = programGroupSearch;
        this.direction       = 1;

        status = nativeMethod(OPID_NAT_GET_PROGRAM_GROUP_LIST,argList);
        if(status == 0)
        {
            if(this.numberOfAvailableProgramGroups >0)
            {
                reverseProgramGroupList();
                this.returnProgramGroupList = new ProgramGroup[this.numberOfAvailableProgramGroups];
                for(int i = 0; i<this.numberOfAvailableProgramGroups;i++)
                {
                    this.returnProgramGroupList[i] = this.programGroupList[i];
                }
            }
        }
        return status;
    }


    private void reverseProgramGroupList()
    {

        ProgramGroup temp;
        final int length = this.numberOfAvailableProgramGroups;

        for (int i = 0; i < (length/2); i++)
        {
            temp = programGroupList[i];
            programGroupList[i] = programGroupList[length - 1 - i];
            programGroupList[length - 1 - i] = temp;
        }

    }
}
