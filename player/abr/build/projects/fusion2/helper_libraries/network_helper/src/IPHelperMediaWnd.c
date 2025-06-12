/**
 * @file       IPHelperInitWin.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB Init functions for Windows
 */
#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <net/if.h>
#include <string.h>
#include <errno.h>

/****************************************/
/*********** INTERNAL DEFINE ************/
/****************************************/
struct xnet_if_media {
    struct xnet_if_media *next;
    XNetIfName ifName;
    XNetPhysicalMediaSettings settings;
};

/****************************************/
/**************** STATIC ****************/
/****************************************/
/* Is the library initialized ? */
static int32_t s_IPHelperMediaInitialized = 0;

/* Mutex for access to interfaces list and number of interfaces */
static pthread_mutex_t mediaListMutex;

/* Head of the list of interface and its media settings */
static struct xnet_if_media *xnet_if_media_list_head = NULL;

static int32_t xnet_add_if_media_in_head(const XNetIfName ifName)
{
    int32_t l_ret = 0;
    struct xnet_if_media *l_if_media = NULL;

    IPLIB_ENTER(MESSAGE, "xnet_add_if_media_in_head");

    l_if_media = (struct xnet_if_media *)IPLIB_MALLOC(sizeof(*l_if_media));
    if (l_if_media == NULL)
    {
        errno = ENOMEM;
        l_ret = -1;
        IPLIB_ERROR(("Can't allocate memory for adding a new structure xnet_if_media.\n"));
    }
    else
    {
        memset(l_if_media, 0, sizeof(*l_if_media));
        l_if_media->next = xnet_if_media_list_head;
        (void) strncpy(l_if_media->ifName, ifName, sizeof(l_if_media->ifName));
        l_if_media->settings.speed = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
        l_if_media->settings.duplex = XNET_MEDIA_DUPLEX_HALF;
        xnet_if_media_list_head = l_if_media;
    }
    IPLIB_RETURN(MESSAGE, l_ret);
}

/****************************************/
/**** INTERNAL FUNCTION OF IP_HELPER ****/
/****************************************/
int32_t IPHelperMediaInit(void)
{
    int32_t l_ret = 0;
    struct if_nameindex *l_if_nameindex = NULL;
    IPLIB_ENTER(MESSAGE, ("IPHelperMediaInit"));

    if (s_IPHelperMediaInitialized > 0)
    {
        IPLIB_MESSAGE(("IP Helper Physical Media Library already initialized(%li).\n",
                    s_IPHelperMediaInitialized));
        goto end;
    }

    /* Initialize mutex */
    if (pthread_mutex_init( &mediaListMutex, NULL ) )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(msg_err, 0, sizeof(msg_err));
        strerror_r(errno, msg_err, sizeof(msg_err));
        IPLIB_ERROR(("Pb mutex creation: %s(%#x).\n",
                    msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        s_IPHelperMediaInitialized--; /* Avoid to increase the semaphore */
        l_ret = -1;
    }
    l_if_nameindex = if_nameindex();
    if (l_if_nameindex == NULL)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(msg_err, 0, sizeof(msg_err));
        strerror_r(errno, msg_err, sizeof(msg_err));
        IPLIB_MESSAGE(("Can't get the interface list because if_nameindex fails: %s(%#x).\n",
                    msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        pthread_mutex_destroy( &mediaListMutex );
        s_IPHelperMediaInitialized--; /* Avoid to increase the semaphore */
        l_ret = -1;
        goto end;
    }
    else
    {
        struct if_nameindex *l_if_ni = l_if_nameindex;
        pthread_mutex_lock( &mediaListMutex );
        while (l_if_ni->if_index != 0)
        {
            xnet_add_if_media_in_head(l_if_ni->if_name);
            l_if_ni++;
        }
        pthread_mutex_unlock( &mediaListMutex );
    }

    IPLIB_MESSAGE(("IP Helper Physical Media Library initialized(%li).\n",
                s_IPHelperMediaInitialized));

end:
    s_IPHelperMediaInitialized++;
    if (l_if_nameindex != NULL)
        if_freenameindex(l_if_nameindex);

    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t IPHelperMediaTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperMediaTerm"));

    if (s_IPHelperMediaInitialized > 0)
    {
        if (s_IPHelperMediaInitialized == 1)
        {
            struct xnet_if_media *l_if_media = NULL, *l_if_media_next = NULL;
            pthread_mutex_lock( &mediaListMutex );
            l_if_media = xnet_if_media_list_head;
            while(l_if_media != NULL)
            {
                l_if_media_next = l_if_media->next;
                IPLIB_FREE(l_if_media);
                l_if_media = l_if_media_next;
            }
            pthread_mutex_unlock( &mediaListMutex );
            /* Terminalize mutex */
            if (pthread_mutex_destroy( &mediaListMutex ) != 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

                memset(msg_err, 0, sizeof(msg_err));
                strerror_r(errno, msg_err, sizeof(msg_err));
                IPLIB_ERROR(("Pb mutex destroy: %s(%#x).\n",
                            msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
            }
            else
            {
                s_IPHelperMediaInitialized--;
                IPLIB_MESSAGE(("IP Helper Physical Media Library terminated(%li).\n",
                            s_IPHelperMediaInitialized));
            }
        }
        else
        {
            s_IPHelperMediaInitialized--;
            IPLIB_MESSAGE(("IP Helper Physical Media Library terminated(%li).\n",
                        s_IPHelperMediaInitialized));
         }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Physical Media Library not yet initialized(%li).\n",
                    s_IPHelperMediaInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, l_ret);
}

/****************************************/
/**** PUBLIC INTERFACE OF IP_HELPER *****/
/****************************************/
int32_t xnet_media_get_physical_status(
    const XNetIfName                      ifName, 
    XNetPhysicalMediaSettings     * const settings,
    uint32_t                      * const carrier)
{
    int32_t l_ret = 0;
    struct xnet_if_media *l_if_media = NULL;
    IPLIB_ENTER(INFO, "xnet_media_get_physical_status");
#ifdef _NETWORK_HELPER_DEBUG
    if (carrier == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: carrier is NULL.\n"));
        l_ret = -1;
        goto end;
    }
    if (settings == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    pthread_mutex_lock( &mediaListMutex );
    for (l_if_media = xnet_if_media_list_head;
         l_if_media != NULL;
         l_if_media = l_if_media->next)
    {
        if (strncmp(l_if_media->ifName, ifName, sizeof(l_if_media->ifName))==0)
            break;
    }
    if (l_if_media == NULL)
    {
        if (xnet_add_if_media_in_head(ifName) < 0)
        {
            l_ret = -1;
            errno = ENOMEM;
            pthread_mutex_unlock( &mediaListMutex );
            goto end;
        }
        l_if_media = xnet_if_media_list_head;
    }
    memcpy(settings, &l_if_media->settings, sizeof(*settings));
    pthread_mutex_unlock( &mediaListMutex );
    *carrier = XNET_MEDIA_CARRIER_DETECTED;
end:
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_get_supported_physical_settings(
    const XNetIfName                            ifName, 
    XNetPhysicalMediaSettings           * const settings,
    const uint32_t                              numSettings,
    uint32_t                            * const numSettingsReturned)
{
    int32_t l_ret = 0;
    struct xnet_if_media *l_if_media = NULL;
    IPLIB_ENTER(INFO, "xnet_media_get_supported_physical_settings");
#ifdef _NETWORK_HELPER_DEBUG
    if (numSettingsReturned == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: numSettingsReturned is NULL.\n"));
        l_ret = -1;
        goto end;
    }
    if ((settings == NULL) &&
        (numSettings != 0))
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    (*numSettingsReturned) = 7;
    if (settings != NULL)
        memset(settings, 0, numSettings * sizeof(*settings));
    pthread_mutex_lock( &mediaListMutex );
    for (l_if_media = xnet_if_media_list_head;
         l_if_media != NULL;
         l_if_media = l_if_media->next)
    {
        if (strncmp(l_if_media->ifName, ifName, sizeof(l_if_media->ifName))==0)
            break;
    }
    if (l_if_media == NULL)
    {
        if (xnet_add_if_media_in_head(ifName) < 0)
        {
            l_ret = -1;
            errno = ENOMEM;
            pthread_mutex_unlock( &mediaListMutex );
            goto end;
        }
    }
    pthread_mutex_unlock( &mediaListMutex );
    if (numSettings >= 1)
    {
        settings[0].speed = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
        settings[0].duplex = XNET_MEDIA_DUPLEX_HALF;
    }
    if (numSettings >= 2)
    {
        settings[1].speed = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
        settings[1].duplex = XNET_MEDIA_DUPLEX_FULL;
    }
    if (numSettings >= 3)
    {
        settings[2].speed = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
        settings[2].duplex = XNET_MEDIA_DUPLEX_HALF;
    }
    if (numSettings >= 4)
    {
        settings[3].speed = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
        settings[3].duplex = XNET_MEDIA_DUPLEX_FULL;
    }
    if (numSettings >= 5)
    {
        settings[4].speed = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
        settings[4].duplex = XNET_MEDIA_DUPLEX_HALF;
    }
    if (numSettings >= 6)
    {
        settings[5].speed = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
        settings[5].duplex = XNET_MEDIA_DUPLEX_FULL;
    }
    if (numSettings >= 7)
    {
        settings[6].speed = XNET_MEDIA_SPEED_ETHERNET_AUTO;
        settings[6].duplex = XNET_MEDIA_DUPLEX_AUTO;
    }
end:
    if (numSettings < (*numSettingsReturned))
    {
        errno = EOVERFLOW;
        l_ret = -1;
    }
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_set_physical_settings(
    const XNetIfName                            ifName, 
    const XNetPhysicalMediaSettings     * const settings)
{
    int32_t l_ret = 0;
    struct xnet_if_media *l_if_media = NULL;
    IPLIB_ENTER(INFO, "xnet_media_set_physical_settings");
#ifdef _NETWORK_HELPER_DEBUG
    if (settings == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    pthread_mutex_lock( &mediaListMutex );
    for (l_if_media = xnet_if_media_list_head;
         l_if_media != NULL;
         l_if_media = l_if_media->next)
    {
        if (strncmp(l_if_media->ifName, ifName, sizeof(l_if_media->ifName))==0)
            break;
    }
    if (l_if_media == NULL)
    {
        if (xnet_add_if_media_in_head(ifName) < 0)
        {
            l_ret = -1;
            errno = ENOMEM;
            pthread_mutex_unlock( &mediaListMutex );
            goto end;
        }
        l_if_media = xnet_if_media_list_head;
    }
    memcpy(&l_if_media->settings, settings, sizeof(*settings));
    pthread_mutex_unlock( &mediaListMutex );
end:
    IPLIB_RETURN(INFO, l_ret);
}

