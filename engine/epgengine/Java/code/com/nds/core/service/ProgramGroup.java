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
*  Project Name        :  series based ondemand service
*  Task/Module Name    :  com.nds.core.service.ProgramGroup class
*  File Name           :  ProgramGroup.java
*  Author              :  Vinod Kumar Mishra
*  Originated          :  Vinod Kumar Mishra
*
******************************************************************************/

package com.nds.core.service;
import com.nds.core.*;
import com.nds.core.vod.*;

/**
  * This class represents a program group containing a group of programs.
  * A program group object could be used to retrieve the programs that are part
  * of this group. Program information may be retrieved page by page where
  * page length is set by setting the max number of program entries for the
  * program group. After initializing the program group object application can
  * call getNextProgramList() to retreive programs.
  */

public class ProgramGroup
{
    private Asset[]  assetList;
    private Object[] returnAssetList;
    private Asset    refLocation = new Asset();

    private String  progGroupName;
    private String  titleSortString;

    private int     programGroupId;
    private int     programGroupType;

    private int     receivedNumberOfPrograms = 0;
    private int     maxNoOfProgramEntries    ;


    private int     genre;                       // currently OIG is not returning genre & sub genre.
    private int     subGenre;

    private int     sortType;
    private int     sortStringStartIndex;
    private int     sortStringEndIndex;
    private int     contentFilter;

    private int     ndsTime;
    private int     ndsDate;
    private int     episodeNumber;
    private int     newProgramGroup;
    private int     direction;
    private int     includeCurrent;
    private int     gotNull;

    /**
     * Maximum number of program entries that should be returned per search request.
     */
    public static final int DEFAULT_MAX_NUMBER_OF_PROGRAM_ENTRIES = 8;

    /**
     * All episode shall be searched.
     */
    public static final int EPISODE_NUMBER_ALL = 1;


   /**
     * This attribute specifies that only broadcast and on demand content shall be searched.
     */
     public static final int CONTENT_FILTER_BROADCAST_AND_ON_DEMAND = 0;

   /**
     * This attribute specifies that only broadcast content shall be searched.
     */
    public static final int CONTENT_FILTER_BROADCAST_ONLY = 1;

    /**
     * This attribute specifies that only on demand content shall be searched.
     */
    public static final int CONTENT_FILTER_ON_DEMAND_ONLY = 2;

    /**
     * Attribute indicating that default content filter is used for searching.Value is CONTENT_FILTER_ON_DEMAND_ONLY.
     */
    public static final int CONTENT_FILTER_DEFAULT = CONTENT_FILTER_ON_DEMAND_ONLY;

    /*
     * Maximum number of content filter.
     */
    private static final byte MAX_CONTENT_FILTER = 3;

    /*
     * Maximum value '64' can be  set as maximum number of program  entries.
     */
    private static final byte MAX_NUMBER_OF_PROG_EVENT_ENTRIES = 16;

    /*
     * Attribute indicates success of search.
     */
    private static final int OK = 0;

    /*
     * This is an operation id for get program group list.
     * This operation Id is need to pass in native method.
     */
    private static final int OP_ID_NAT_GET_PROGRAM_LIST  =0x01;

    /*
     * This is a operation id for get program group list.
     * This operation Id is need to pass in native method.
     */
    private native int nativeMethod(int operationId, Object[] argList);


    /**
     * <pre>
     * Default Constructor .
     *
     * Shall use default search criteria values.
     *
     *  
     * maxNoOfProgramEntries     = DEFAULT_MAX_NUMBER_OF_PROGRAM_ENTRIES
     *  
     * contentFilter             = CONTENT_FILTER_ALL
     * includeCurrent            = true
     * episodeNumber             = EPISODE_NUMBER_ALL
     *
     * </pre>
     */
    protected ProgramGroup()
    {
        this.receivedNumberOfPrograms = 0;
        this.maxNoOfProgramEntries    = DEFAULT_MAX_NUMBER_OF_PROGRAM_ENTRIES;
        this.direction                = 0;
        this.episodeNumber            = EPISODE_NUMBER_ALL;
        this.newProgramGroup          = 1;
        this.contentFilter            = CONTENT_FILTER_DEFAULT;
        this.includeCurrent           = 1;
        this.gotNull                  = 0;
        this.programGroupType         = 0;
        this.returnAssetList          = null;
    }

    /**
     * Set episode number for search criteria.Only the specified episode shall be searched.For first time search it must be set 1(one);
     *
     * @param episodeNumber  Any valid positive integer value for episode number.
     *
     * @throws IllegalArgumentException   This exception shall be thrown if the application provides a negetive value as episode number.
     *
     */
    public void setEpisodeNumber(int episodeNumber) throws IllegalArgumentException
    {
        if(episodeNumber < 0)
        {
            throw new IllegalArgumentException();
        }
        this.episodeNumber      = episodeNumber;
        this.receivedNumberOfPrograms = 0;
        this.returnAssetList    = null;
        this.newProgramGroup    = 1;
        this.refLocation        = null;
        this.titleSortString    = "";
        /*this.newProgramGroup    = 1;
        this.gotNull            = 0;
        this.returnAssetList    = null;*/
    }

    /**
     * <pre>
     * Returns next program object in the program group.
     *
     * @return Object - Next program object. As of now only Asset objects are supported.
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     *
     * <BR>
     * <B>Example code:</B>
     *
     * object = progGroup.getNextProgram();
     * Asset asset  ;
     *
     * if(object != NULL)
     * {
     *   if(object instanceof Asset)
     *    {
     *        asset = (Asset)object;
     *    }
     * }
     *</pre>
     */
    public Object getNextProgram() throws ProgramGroupException
    {
        Object object = null;
        int status     = -1;
        this.direction  = 0; // move to fun getProgramForDownDirection()
        final int tempMaxProgramEntries = this.maxNoOfProgramEntries;
        this.maxNoOfProgramEntries = 1;
        status  =  getProgramForDownDirection(1);
        this.maxNoOfProgramEntries = tempMaxProgramEntries;
        if(status == OK)
        {
            if(this.receivedNumberOfPrograms > 0)
            {
                object = this.returnAssetList[0];
            }
            else
            {
                this.gotNull = 1;
            }
        }
        else
        {
            throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM");
        }
        return object;
    }

    /**
     * <pre>
     * Returns previous program object in the group.
     *
     * @return Object - Previous program object. As of now only Asset objects are supported..
     *
     * @throws ProgramGroupException : If any error occurs then this exception is thrown. getCode() on the exception object shall return the exception code as listed below.
     *                                 PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED
     *                                 PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE
     *                                 PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET
     *                                 PROGRAM_GROUP_ERROR_UNKNOWN
     *                                 PROGRAM_GROUP_MEMORY_REQUEST_ERROR
     *                                 PROGRAM_GROUP_TFTP_REQUEST_ERROR
     *
     * <B>Example code:</B>
     * object = progGroup.getPreviousProgram();
     * Asset asset  ;
     *
     * if(object != NULL)
     * {
     *   if(object instanceof Asset)
     *     {
     *         asset = (Asset)object;
     *     }
     * }
     * </pre>
     */
    public Object getPreviousProgram()throws ProgramGroupException
    {
        Object object = null;
        int status = -1;
        this.direction = 1;
        final int tempMaxProgramEntries = this.maxNoOfProgramEntries;
        this.maxNoOfProgramEntries = 1;
        status = getProgramForUpDirection(1);
        this.maxNoOfProgramEntries = tempMaxProgramEntries;

        if(status == OK)
        {
            if(this.receivedNumberOfPrograms > 0)
            {
                object = this.returnAssetList[0];
            }
            else
            {
                this.gotNull = 1;
            }
        }
        else
        {
            throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM");
        }
        return object;
    }

    /**
     * <pre>
     * Function to Set the content filter for search criteria.
     *
     * @param contentFilter   Sets content filter for search. It should be having any one of following values,
     *                        CONTENT_FILTER_ON_DEMAND_ONLY - Searches on demand programs only.
     *                        CONTENT_FILTER_BROADCAST_AND_ON_DEMAND - For future use.
     *                        CONTENT_FILTER_BROADCAST_ONLY - For future use
     *
     * @throws IllegalArgumentException  This function shall throw this exception if application tries to set any value that is not supported.
     * </pre>
     */
    public void setContentFilter(int contentFilter) throws IllegalArgumentException
    {
        if(contentFilter <0 || contentFilter >= MAX_CONTENT_FILTER)
        {
            throw new IllegalArgumentException();
        }
        this.contentFilter   = contentFilter;
        this.gotNull         = 0;
        this.newProgramGroup = 1;
        this.returnAssetList = null;
    }

    /**
     *<pre>
     *
     * Sets maximum number of program entries for search criteria.
     *
     * @param maxNoOfProgramEntries   An integer that specifies the maximum number of program groups that may be returned to the application. The number of entries in the program group search is determined by the number of entries that shall be retrieved from the on-demand server in a single request.
     *                                This value must be between 1 and 16
     *
     *@throws IllegalArgumentException : If maxNoOfProgramGroupEntries value is out of range then it throws this exception.
     *
     * <B>Note:</B>
     * The response may contain less number of programs than requested. This may happen due to
     * the response size limitations. Application should assume that is has reached
     * the end of list only if invokation of getNext methods returns null.
     *
     *</pre>
     */
    public void setMaxProgramEntries(int maxNoOfProgramEntries ) throws IllegalArgumentException
    {
        if(maxNoOfProgramEntries <= 0 || maxNoOfProgramEntries > MAX_NUMBER_OF_PROG_EVENT_ENTRIES)
        {
            throw new IllegalArgumentException();
        }
        this.maxNoOfProgramEntries = maxNoOfProgramEntries;
        this.newProgramGroup       = 1;
        this.returnAssetList       = null;
    }

    /**
     *<pre>
     *  Returns next program list within a program group. If list contains no items then it returns NULL.
     *
     * @return An array of programs. null indicates that it has reached the end of the list. Application must check the size of the array before using it.
     *
     * <B>Note:</B>
     * The response may contain less number of programs than the number of programs requested. This may happen due to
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
     *
     * <B>Example code:</B>
     *
     * ob[] = progGroup.getNextProgramList();
     * Asset asset  ;
     *
     * if(ob[i] != NULL)
     * {
     *  if(ob[i] isInstanceOf Asset)
     *    {
     *         asset = (Asset)ob[i];
     *    }
     * }
     * </pre>
     */
    public Object[] getNextProgramList() throws ProgramGroupException
    {
        Object[] retObjectList = null;
        int    status          = -1;
        this.direction         = 0;

        status = getProgramForDownDirection(this.maxNoOfProgramEntries);
        if(status == OK)
        {
            //int length    = this.returnAssetList.length;
            if(this.receivedNumberOfPrograms > 0)
            {
                retObjectList = new Object[this.receivedNumberOfPrograms];
                for(int i = 0; i<this.receivedNumberOfPrograms; i++)
                {
                    retObjectList[i] = returnAssetList[i];
                }
            }
        }
        else
        {
            throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM LISTS");
        }
        if(this.receivedNumberOfPrograms <= 0)
        {
             this.gotNull = 1;
        }
        return retObjectList;
    }

    /**
     *<pre>
     *  Returns previous program list within a program group. If list contains no items then it returns NULL.
     *
     * @return An array of programs. null indicates that it has reached the end of the list. Application must check the size of the array before using it.
     *
     * <B>Note:</B>
     * The response may contain less number of programs than the number of programs requested. This may happen due to
     * the response size limitations. Application should assume that is has reached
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
     *
     * <B>Example code:</B>
     *
     * ob[] = progGroup.getPreviousProgramList();
     * Asset asset[]  ;
     *
     * if(ob[i] != NULL)
     * {
     *    if(ob[i] instanceof Asset )
     *    {
     *        asset = (Asset)ob[i];
     *    }
     * }
     *</pre>
     */
    public Object[] getPreviousProgramList()throws ProgramGroupException
    {
        Object[] retObjectList = null;
        int status             = -1;
        this.direction         = 1;

        status = getProgramForUpDirection(this.maxNoOfProgramEntries);
        if(status == OK)
        {
            //int length      = this.returnAssetList.length;
            if(this.receivedNumberOfPrograms > 0)
            {
                retObjectList   = new Object[this.receivedNumberOfPrograms];
                for(int i =0; i< this.receivedNumberOfPrograms; i++)
                {
                    retObjectList[i] = this.returnAssetList[i];
                }
            }
        }
        else
        {
            throw new ProgramGroupException(status,"UNABLE TO GET PROGRAM LIST");
        }
        if(this.receivedNumberOfPrograms <=0)
        {
            this.gotNull = 1;
        }
        return retObjectList;
    }

    /**********************************************************************************/
    /*          This function is used to get program list for down direction          */
    /**********************************************************************************/
    private int getProgramForDownDirection(int count)
    {
        int status                = -1;
        ProgramGroup programGroup = null;
        Object[] object           = new Object[1];

        this.assetList  = new Asset[count];
        for(int i = 0; i < count; i++)
        {
            this.assetList[i] = new Asset();
        }

        if(this.receivedNumberOfPrograms == 0 && this.returnAssetList == null)
        {
            this.refLocation     = null;
            this.titleSortString = "";
            
            this.newProgramGroup = 1;
        }
        else
        {
            this.refLocation     = (Asset) this.returnAssetList[this.returnAssetList.length -1];
            this.titleSortString = this.refLocation.getTitle();
            
            this.newProgramGroup = 0;
        }
        programGroup  = this;
        object[0]     = programGroup;
        status        = nativeMethod(OP_ID_NAT_GET_PROGRAM_LIST,object);
        if(status == OK)
        {
            if(this.receivedNumberOfPrograms > 0)
            {
                this.returnAssetList   =  new Asset[this.receivedNumberOfPrograms];
                for(int i =0; i< this.receivedNumberOfPrograms;i++)
                {
                    this.returnAssetList[i]  =  this.assetList[i];
                }
            }
        }
        
        return status;
    }


    /********************************************************************************/
    /*         This function is used to get program list for up direction           */
    /********************************************************************************/
    private int getProgramForUpDirection(int count)
    {
        int status  = -1;
        ProgramGroup programGroup = null;
        Object[] object = new Object[1];
        this.assetList  = new Asset[count];

        for(int i = 0; i < count;i++)
        {
            this.assetList[i] = new Asset();
        }
        if(this.receivedNumberOfPrograms == 0 && this.returnAssetList == null)
        {
            this.refLocation            = null;
            this.titleSortString        = "";
            this.newProgramGroup = 1;
        }
        else
        {
        	final int index = 0;
            this.refLocation              = (Asset)this.returnAssetList[index];
            this.titleSortString          = this.refLocation.getTitle();
            this.newProgramGroup = 0;
        }
        programGroup    = this;
        object[0]       = programGroup;
        status           = nativeMethod(OP_ID_NAT_GET_PROGRAM_LIST,object);

        if(status == OK)
        {
            if(this.receivedNumberOfPrograms >0)
            {
                this.returnAssetList = new Object[this.receivedNumberOfPrograms];  
                reverseAssetList();
                for(int i=0; i<this.receivedNumberOfPrograms;i++)
                {
                    this.returnAssetList[i]  = this.assetList[i];
                }
            }
        }
        return status;
    }

    /**
     * Returns program Group Name
     *
     * @return String   Program group name.
     */
    public String getProgramGroupName()
    {
        return this.progGroupName;
    }

    /**
     * Returns program Group Id.
     *
     * @return int  Program Group id.
     */
    public int getProgramGroupId()
    {
        return this.programGroupId;
    }

    /**
     * Returns program Group Type
     *
     * @return int  Program group type.
     */
    public int getProgramGroupType()
    {
        return this.programGroupType;
    }

   /**
     * Set Include Current.
     *
     * @param  includeCurrent 
     *                        true : Include the sort string into responce
     *                        false : Don't Include the sort string into responce
     */
    public void setIncludeCurrent(boolean includeCurrent)
    {
        this.includeCurrent = includeCurrent ? 1:0;
    }

    private void reverseAssetList()
    {    
        Asset temp;
        final int length = this.receivedNumberOfPrograms;

        for (int i = 0; i < (length/2); i++)
        {
            temp = assetList[i];
            assetList[i] = assetList[length - 1 - i];
            assetList[length - 1 - i] = temp;
        }
    }
}
