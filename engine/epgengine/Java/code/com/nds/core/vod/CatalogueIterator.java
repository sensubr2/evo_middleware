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
*  Task/Module Name    :  com.nds.core.vod.CatalogueIterator class
*  File Name           :  CatalogueIterator.java
*  Author              :  Sushovan Sarkar
*  Originated          :  Sushovan Sarkar
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   sushovans  $$Date:   Dec 14 2005 14:34:38  $
*
******************************************************************************/


package com.nds.core.vod;

import java.util.NoSuchElementException;


/**
 * This interface is used to traverse a catalogue.
 * For more information see {@link com.nds.core.vod.Asset}.
 * </br> </br> </br>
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
public class CatalogueIterator
{

    private Asset[] assetList;
    private int index;
    private int size;


    /*
     * Constructor
     */
    protected CatalogueIterator(Asset[] assetList, int size)
    {
        index = -1;
        if (assetList != null)
        {
            this.size = size ;
            this.assetList = assetList;
        }
    }


    /**
     * Determines whether there is a next entry in the catalogue.
     *
     * @return  A Boolean value that is set to true if there is a next entry or false otherwise.
     */
    public boolean hasNext()
    {
        boolean has_next = false;

        if (index < (size - 1))
        {
            has_next = true;
        }

        return has_next;
    }


    /**
     * Gets the next entry in the catalogue.
     *
     * @return  An Asset object that is the next entry.
     *
     * @throws  NoSuchElementException  if there are no more elements.
     */
    public Asset next() throws NoSuchElementException
    {
        /* 'next' should increament index first and then will return element of new index.
           This behavior is same as any standard java iterator. */
        if (!hasNext())
        {
            throw new NoSuchElementException();
        }
        return assetList[++index];
    }


    /**
     * Determines whether there is a previous entry in the catalogue.
     *
     * @return  A Boolean value that is set to true if there is a previous entry or false otherwise.
     */
    public boolean hasPrevious()
    {
        boolean has_prev = false;

        if (index >= 0)
        {
            has_prev = true;
        }

        return has_prev;
    }


    /**
     * Gets the previous entry in the catalogue.
     *
     * @return  An Asset object that is the previous entry.
     *
     * @throws  NoSuchElementException  if there are no more elements.
     */
    public Asset previous() throws NoSuchElementException
    {
        /* 'previous' should return element of current index and then decrement index.
            This behavior is same as any standard java iterator. */
        if (!hasPrevious())
        {
            throw new NoSuchElementException();
        }
        return assetList[index--];
    }



} /* End of interface CatalogueIterator */



