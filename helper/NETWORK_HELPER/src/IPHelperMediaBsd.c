/**
 * @file       IPHelperInitBsd.c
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
 * @brief       IPHELPER LIB Init functions for BSD
 */
#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <IPHelperMsgSocketBsd.h>
#include <BSD/sys/sockio.h>
#include <BSD/sys/time.h>
#include <BSD/net/if.h>
#include <BSD/net/if_media.h>
#include <string.h>
#include <errno.h>

/****************************************/
/**************** STATIC ****************/
/****************************************/
/* Is the library initialized ? */
static int32_t s_IPHelperMediaInitialized = 0;

static int32_t xnet_translate_BSD2NDS_ifmedia(int BSD_ifmedia, XNetPhysicalMediaSettings * NDS_ifmedia)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, "xnet_translate_BSD2NDS_ifmedia");

    /* About the speed */
    switch (IFM_SUBTYPE(BSD_ifmedia))
    {
        case IFM_10_T:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
            break;
        }
        case IFM_100_TX:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
            break;
        }
        case IFM_1000_TX:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
            break;
        }
        case IFM_AUTO:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_AUTO;
            NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_AUTO;
            break;
        }
        default:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_UNDEFINED;
            IPLIB_MESSAGE(("Unknown speed: %#x.\n", IFM_SUBTYPE(BSD_ifmedia)));
            break;
        }
    }
    if (IFM_SUBTYPE(BSD_ifmedia) != IFM_AUTO)
    {
        /* About the duplex */
        switch (BSD_ifmedia & IFM_GMASK)
        {
            case IFM_FDX:
            {
                NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_FULL;
                break;
            }
            case IFM_HDX:
            {
                NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_HALF;
                break;
            }
            default:
            {
                NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_UNDEFINED;
                IPLIB_MESSAGE(("Unknown duplex: %#x.\n", (BSD_ifmedia & IFM_GMASK)));
                break;
            }
        }
    }
    IPLIB_RETURN(MESSAGE, l_ret);
}

static int32_t xnet_translate_NDS2BSD_ifmedia(
        const XNetPhysicalMediaSettings     * const NDS_ifmedia,
        int *BSD_ifmedia)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, "xnet_translate_NDS2BSD_ifmedia");

    if (((NDS_ifmedia->speed & XNET_MEDIA_SPEED_ETHERNET_AUTO)
                == XNET_MEDIA_SPEED_ETHERNET_AUTO) ||
        ((NDS_ifmedia->duplex & XNET_MEDIA_DUPLEX_AUTO)
                == XNET_MEDIA_DUPLEX_AUTO))
    {
        (*BSD_ifmedia) |= IFM_AUTO;
    }
    else
    {
        /* About the speed */
        switch (NDS_ifmedia->speed &
                (XNET_MEDIA_SPEED_ETHERNET_10BASE_T|
                 XNET_MEDIA_SPEED_ETHERNET_100BASE_TX|
                 XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX))
        {
            case XNET_MEDIA_SPEED_ETHERNET_10BASE_T:
            {
                (*BSD_ifmedia) = IFM_10_T;
                break;
            }
            case XNET_MEDIA_SPEED_ETHERNET_100BASE_TX:
            {
                (*BSD_ifmedia) = IFM_100_TX;
                break;
            }
            case XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX:
            {
                (*BSD_ifmedia) = IFM_1000_TX;
                break;
            }
            case 0:
            default:
            {
                (*BSD_ifmedia) = 0;
                IPLIB_MESSAGE(("Unknown speed: %#x.\n",
                            (NDS_ifmedia->speed &
                             (XNET_MEDIA_SPEED_ETHERNET_10BASE_T|
                              XNET_MEDIA_SPEED_ETHERNET_100BASE_TX|
                              XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX))));
                break;
            }
        }
        /* About the duplex */
        switch (NDS_ifmedia->duplex &
                (XNET_MEDIA_DUPLEX_FULL|XNET_MEDIA_DUPLEX_HALF))
        {
            case XNET_MEDIA_DUPLEX_FULL:
            {
                (*BSD_ifmedia) |= IFM_FDX;
                break;
            }
            case XNET_MEDIA_DUPLEX_HALF:
            {
                (*BSD_ifmedia) |= IFM_HDX;
                break;
            }
            case 0:
            default:
            {
                IPLIB_MESSAGE(("Unknown duplex: %#x.\n", NDS_ifmedia->duplex));
                break;
            }
        }
    }
    IPLIB_RETURN(MESSAGE, l_ret);
}

/****************************************/
/**** INTERNAL FUNCTION OF IP_HELPER ****/
/****************************************/
int32_t IPHelperMediaInit(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperMediaInit"));

    if (s_IPHelperMediaInitialized > 0)
    {
        IPLIB_MESSAGE(("IP Helper Physical Media Library already initialized(%li).\n",
                    s_IPHelperMediaInitialized));
        goto end;
    }

    IPLIB_MESSAGE(("IP Helper Physical Media Library initialized(%li).\n",
                s_IPHelperMediaInitialized));

end:
    s_IPHelperMediaInitialized++;

    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t IPHelperMediaTerm(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperMediaTerm"));

    if (s_IPHelperMediaInitialized > 0)
    {
        s_IPHelperMediaInitialized--;
        IPLIB_MESSAGE(("IP Helper Physical Media Library terminated(%li).\n",
                    s_IPHelperMediaInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Physical Media Library not yet initialized(%li).\n",
                    s_IPHelperMediaInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, 0);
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
    struct ifmediareq ifmr;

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
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    (*carrier) = 0;

    (void) memset(&ifmr, 0, sizeof(ifmr));
    (void) strncpy(ifmr.ifm_name, ifName, sizeof(ifmr.ifm_name));

    if (xnet_ioctl(AF_INET, SIOCGIFMEDIA, &ifmr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("Can not get ifmedia: %s(%lu).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENXIO)
        {
            IPLIB_ERROR(("Invalid interface name.\n"));
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }

    if (IFM_TYPE(ifmr.ifm_active) != IFM_ETHER)
    {
        IPLIB_ERROR(("Interface type not supported: %#x.\n",
                    IFM_TYPE(ifmr.ifm_active)));
        l_ret = -1;
        goto end;
    }

    if (ifmr.ifm_count == 0)
    {
        l_ret = -1;
        errno = ENOSYS;
        IPLIB_ERROR(("Interface %s : no media types?\n", ifName));
        goto end;
    }

    /* About the carrier */
    if (ifmr.ifm_status & IFM_AVALID)
    {
        if (ifmr.ifm_status & IFM_ACTIVE)
            (*carrier) = XNET_MEDIA_CARRIER_DETECTED;
        else
        {
            (*carrier) = XNET_MEDIA_CARRIER_OFF;
            /* If no carrier, no current speed of duplex. */
            settings->speed = XNET_MEDIA_SPEED_UNDEFINED;
            settings->duplex = XNET_MEDIA_DUPLEX_UNDEFINED;
            goto end;
        }
    }

    (void) xnet_translate_BSD2NDS_ifmedia(ifmr.ifm_active, settings);
    if (ifmr.ifm_active != ifmr.ifm_current)
    {
        if (IFM_SUBTYPE(ifmr.ifm_current) == IFM_AUTO)
        {
            settings->speed |= XNET_MEDIA_SPEED_ETHERNET_AUTO;
            settings->duplex |= XNET_MEDIA_DUPLEX_AUTO;
        }
    }

end:
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_get_supported_physical_settings(
    const XNetIfName                            ifName, 
    XNetPhysicalMediaSettings     * const settings,
    const uint32_t                              numSettings,
    uint32_t                      * const numSettingsReturned)
{
    int32_t l_ret = 0;
    struct ifmediareq ifmr;
    int *media_list = 0;
    uint32_t l_i = 0, l_max_i = 0;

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
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    (*numSettingsReturned) = 0;
    if (settings != NULL)
        memset(settings, 0, numSettings * sizeof(*settings));

    (void) memset(&ifmr, 0, sizeof(ifmr));
    (void) strncpy(ifmr.ifm_name, ifName, sizeof(ifmr.ifm_name));

    if (xnet_ioctl(AF_INET, SIOCGIFMEDIA, &ifmr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("Can not get ifmedia: %s(%lu).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENXIO)
        {
            IPLIB_ERROR(("Invalid interface name.\n"));
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }

    if (IFM_TYPE(ifmr.ifm_active) != IFM_ETHER)
    {
        IPLIB_ERROR(("Interface type not supported: %#x.\n",
                    IFM_TYPE(ifmr.ifm_active)));
        l_ret = -1;
        goto end;
    }

    if (ifmr.ifm_count == 0)
    {
        l_ret = -1;
        errno = ENOSYS;
        IPLIB_ERROR(("Interface %s : no media types?\n", ifName));
        goto end;
    }

    (*numSettingsReturned) = ifmr.ifm_count;

    media_list = (int *)IPLIB_MALLOC(ifmr.ifm_count * sizeof(int));
    if (media_list == NULL)
    {
        l_ret = -1;
        errno = ENOMEM;
        IPLIB_ERROR(("Interface %s : no media types?\n", ifName));
        goto end;
    }
    ifmr.ifm_ulist = media_list;

    if (xnet_ioctl(AF_INET, SIOCGIFMEDIA, &ifmr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("Can not get ifmedia: %s(%lu).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        l_ret = -1;
        goto end;
    }

    /* (*numSettingsReturned) = ifmr.ifm_count */
    if (numSettings < (*numSettingsReturned))
        l_max_i = numSettings;
    else
        l_max_i = *numSettingsReturned;

    for (l_i = 0; l_i < l_max_i; l_i++)
        (void) xnet_translate_BSD2NDS_ifmedia(*(ifmr.ifm_ulist + l_i), (settings+l_i));

end:
    if (numSettings < (*numSettingsReturned))
    {
        l_ret = -1;
        errno = EOVERFLOW;
    }
    if (media_list != NULL)
        IPLIB_FREE(media_list);
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_set_physical_settings(
    const XNetIfName                            ifName, 
    const XNetPhysicalMediaSettings     * const settings)
{
    int32_t l_ret = 0;
    struct ifreq ifr;
    IPLIB_ENTER(INFO, "xnet_media_set_physical_settings");
#ifdef _NETWORK_HELPER_DEBUG
    if (settings == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        l_ret = -1;
        goto end;
    }
    if (if_nametoindex(ifName) == 0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    (void) memset(&ifr, 0, sizeof(ifr));
    (void) strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
    (void) xnet_translate_NDS2BSD_ifmedia(settings, &(ifr.ifr_media));
    ifr.ifr_media |= IFM_ETHER;

    if (xnet_ioctl(AF_INET, SIOCSIFMEDIA, &ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("Can not get ifmedia: %s(%lu).\n",
                        errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENXIO)
        {
            IPLIB_ERROR(("Invalid interface name.\n"));
            errno = ENOENT;
        }
        l_ret = -1;
        /* goto end; */
    }
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_RETURN(INFO, l_ret);
}

