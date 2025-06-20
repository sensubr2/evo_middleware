/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Favourites Module                    *
*  File Name           :  natFavourites.c                                     *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   baskara  $$Date:   Jul 02 2007 14:43:36  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "favourites.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natfavourites.h"

/* Checks if the given service is stored as a favourite in the favourite service list */
NATEXPORT jboolean NATCALL NATFAVOURITES_natIsFavouriteChannel (NatEnv *env, jclass thisClass, jint jUserID, jint jChannelNum)
    {
        BOOLEAN         isFavourite = FALSE;

        if (jChannelNum > 0)
        {
            /* Check if the channel number is stored as a favourite */
            isFavourite = ENGAPIFavouritesIsFavourite((USHORT)jChannelNum, (USHORT) jUserID);
        }
        return (jboolean)isFavourite;
    }

/* Get the size of the favourite service list */
NATEXPORT jint NATCALL NATFAVOURITES_natGetUserIdOfFavCh (NatEnv *env, jclass thisClass, jint jChannelNum)
	{
		USHORT	userID = ILLEGAL_USER_ID;

		if (jChannelNum > 0)
		{
			userID = ENGAPIFavouritesGetUserIdOfFavCh((USHORT)jChannelNum);
		}
		return (jint)userID;
	}
/* Get the size of the favourite service list */
NATEXPORT jint NATCALL NATFAVOURITES_natGetFavouriteServiceListSize(NatEnv *env, jclass thisClass, jint jUserID, jint jFilter)
    {
        LONG    listSizeInUse   =   0;

        listSizeInUse = ENGAPIFavouritesGetListSize ((USHORT)jUserID, (USHORT)jFilter);

        return (jint) listSizeInUse;
    }

/* Gets the size of the user list size */
NATEXPORT jint NATCALL NATFAVOURITES_natGetUserListSize(NatEnv *env, jclass thisClass)
    {
        LONG  userListSize     =   0;

        userListSize =   ENGAPIFavouritesMaxNumOfUsers();

        return (jint) userListSize;
    }

/* Gets the maximum number of favourite services a user can have */
NATEXPORT jint NATCALL NATFAVOURITES_natGetMaxListSize(NatEnv *env, jclass thisClass)
    {
        LONG    listSizeInUse   =   0;

        listSizeInUse = ENGAPIFavouritesUserMaxNumOfFavServices();

        return (jint) listSizeInUse;
    }

/* Gets the maximum number of favourite services for the particular user can have */
NATEXPORT jint NATCALL NATFAVOURITES_natGetMaxListSizeAllUsers(NatEnv *env, jclass thisClass)
    {
        LONG    listSizeInUse   =   0;

        listSizeInUse = ENGAPIFavouritesMaxNumOfFavServices();

        return (jint) listSizeInUse;
    }


