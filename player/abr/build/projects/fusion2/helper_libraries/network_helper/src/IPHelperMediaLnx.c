/**
 * @file       IPHelperInitLnx.c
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
 * @brief       IPHELPER LIB Init functions for Linux
 */
#include <nds/xnet.h>
#include <sys/types.h>
#include <asm/types.h>
#include <linux/sockios.h>
#include <linux/ethtool.h>
#ifndef __USE_MISC
#include <linux/if.h>
#endif /* __USE_MISC */
#include <IPHelperInt.h>
#include <string.h>
#include <errno.h>

/****************************************/
/**************** STATIC ****************/
/****************************************/
/* Is the library initialized ? */
static int32_t s_IPHelperMediaInitialized = 0;

static int32_t xnet_translate_LNX2NDS_ifmedia(
        struct ethtool_cmd *LNX_ifmedia,
        XNetPhysicalMediaSettings * NDS_ifmedia)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, "xnet_translate_LNX2NDS_ifmedia");

    /* About the speed */
    switch (LNX_ifmedia->speed)
    {
        case SPEED_10:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
            break;
        }
        case SPEED_100:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
            break;
        }
        case SPEED_1000:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
            break;
        }
        default:
        {
            NDS_ifmedia->speed = XNET_MEDIA_SPEED_UNDEFINED;
            IPLIB_MESSAGE(("Unknown speed: %#x.\n", LNX_ifmedia->speed));
            break;
        }
    }
    /* About the duplex */
    switch (LNX_ifmedia->duplex)
    {
        case DUPLEX_FULL:
        {
            NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_FULL;
            break;
        }
        case DUPLEX_HALF:
        {
            NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_HALF;
            break;
        }
        default:
        {
            NDS_ifmedia->duplex = XNET_MEDIA_DUPLEX_UNDEFINED;
            IPLIB_MESSAGE(("Unknown duplex: %#x.\n", LNX_ifmedia->duplex));
            break;
        }
    }
    /* About the autoneg */
    switch (LNX_ifmedia->autoneg)
    {
        case AUTONEG_ENABLE:
        {
            NDS_ifmedia->speed |= XNET_MEDIA_SPEED_ETHERNET_AUTO;
            NDS_ifmedia->duplex |= XNET_MEDIA_DUPLEX_AUTO;
            break;
        }
        case AUTONEG_DISABLE:
        {
            NDS_ifmedia->speed &= ~(uint32_t)XNET_MEDIA_SPEED_ETHERNET_AUTO;
            NDS_ifmedia->duplex &= ~(uint32_t)XNET_MEDIA_DUPLEX_AUTO;
            break;
        }
        default:
        {
            IPLIB_MESSAGE(("Unknown autoneg value: %#x.\n",
                        LNX_ifmedia->autoneg));
            break;
        }
    }
    LNX_ifmedia = LNX_ifmedia;    /* MISRA happy */
    IPLIB_RETURN(MESSAGE, l_ret);
}

static int32_t xnet_translate_NDS2LNX_ifmedia(
        const XNetPhysicalMediaSettings     * const NDS_ifmedia,
        struct ethtool_cmd *LNX_ifmedia)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, "xnet_translate_NDS2LNX_ifmedia");

    /* About the speed */
    switch (NDS_ifmedia->speed & (XNET_MEDIA_SPEED_ETHERNET_10BASE_T|
                                  XNET_MEDIA_SPEED_ETHERNET_100BASE_TX|
                                  XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX))
    {
        case XNET_MEDIA_SPEED_ETHERNET_10BASE_T:
        {
            LNX_ifmedia->speed = (uint8_t)SPEED_10;
            break;
        }
        case XNET_MEDIA_SPEED_ETHERNET_100BASE_TX:
        {
            LNX_ifmedia->speed = (uint8_t)SPEED_100;
            break;
        }
        case XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX:
        {
            LNX_ifmedia->speed = (uint8_t)SPEED_1000;
            break;
        }
        case XNET_MEDIA_SPEED_UNDEFINED:
        default:
        {
            LNX_ifmedia->speed = 0U;
            IPLIB_MESSAGE(("Unknown speed: %#x.\n",
                NDS_ifmedia->speed & (XNET_MEDIA_SPEED_ETHERNET_10BASE_T|
                                      XNET_MEDIA_SPEED_ETHERNET_100BASE_TX|
                                      XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX)));
            break;
        }
    }
    /* About the duplex */
    switch (NDS_ifmedia->duplex & (XNET_MEDIA_DUPLEX_FULL|
                                   XNET_MEDIA_DUPLEX_HALF))
    {
        case XNET_MEDIA_DUPLEX_FULL:
        {
            LNX_ifmedia->duplex = (uint8_t)DUPLEX_FULL;
            break;
        }
        case XNET_MEDIA_DUPLEX_HALF:
        {
            LNX_ifmedia->duplex = (uint8_t)DUPLEX_HALF;
            break;
        }
        case XNET_MEDIA_DUPLEX_UNDEFINED:
        default:
        {
            LNX_ifmedia->duplex = 0U;
            IPLIB_MESSAGE(("Unknown duplex: %#x.\n",
                        NDS_ifmedia->duplex & (XNET_MEDIA_DUPLEX_FULL|
                                   XNET_MEDIA_DUPLEX_HALF)));
            break;
        }
    }
    /* About the autoneg */
    if (((NDS_ifmedia->speed & XNET_MEDIA_SPEED_ETHERNET_AUTO)
         == XNET_MEDIA_SPEED_ETHERNET_AUTO) ||
        ((NDS_ifmedia->duplex & XNET_MEDIA_DUPLEX_AUTO)
         == XNET_MEDIA_DUPLEX_AUTO))
    {
        LNX_ifmedia->autoneg = (uint8_t)AUTONEG_ENABLE;
    }
    else
    {
        LNX_ifmedia->autoneg = (uint8_t)AUTONEG_DISABLE;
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
    struct ifreq l_ifr;
    struct ethtool_cmd l_ecmd;
    struct ethtool_value l_edata;

    IPLIB_ENTER(INFO, "xnet_media_get_physical_status");
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if (carrier == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: carrier is NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (settings == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        errno = EINVAL;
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
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */
    (*carrier) = 0U;
    /* About the speed and the duplex */
    (void) memset(&l_ecmd, 0, sizeof(l_ecmd));
    (void) memset(&l_ifr, 0, sizeof(l_ifr));
    (void) strcpy(l_ifr.ifr_name, ifName);
    l_ifr.ifr_data = (void *)&l_ecmd;
    l_ecmd.cmd = (uint32_t)ETHTOOL_GSET;
    if (xnet_ioctl((sa_family_t)AF_INET, (unsigned long)SIOCETHTOOL, &l_ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Cannot get device settings: %s(%#x) .\n",
                     errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    (void) xnet_translate_LNX2NDS_ifmedia(&l_ecmd, settings);

    /* About the carrier */
    (void) memset(&l_edata, 0, sizeof(l_edata));
    l_edata.cmd = (uint32_t)ETHTOOL_GLINK;
    l_ifr.ifr_data = (void *)&l_edata;
    if(xnet_ioctl((sa_family_t)AF_INET, (unsigned long)SIOCETHTOOL, &l_ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Cannot get link status: %s(%#x) .\n",
                     errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
           errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    if (l_edata.data)
    {
        (*carrier) = XNET_MEDIA_CARRIER_DETECTED;
    }
    else
    {
        (*carrier) = XNET_MEDIA_CARRIER_OFF;
    }
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_get_supported_physical_settings(
    const XNetIfName                            ifName, 
    XNetPhysicalMediaSettings           * const settings,
    const uint32_t                              numSettings,
    uint32_t                            * const numSettingsReturned)
{
    int32_t l_ret = 0;
    struct ethtool_cmd l_ecmd;
    struct ifreq l_ifr;
    IPLIB_ENTER(INFO, "xnet_media_get_supported_physical_settings");
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if (numSettingsReturned == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: numSettingsReturned is NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((settings == NULL) &&
        (numSettings != 0))
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        errno = EINVAL;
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
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */
    (*numSettingsReturned) = 0U;
    if (settings != NULL)
    {
        memset(settings, 0, numSettings * sizeof(*settings));
    }
    (void) memset(&l_ecmd, 0, sizeof(l_ecmd));
    (void) memset(&l_ifr, 0, sizeof(l_ifr));
    (void) strcpy(l_ifr.ifr_name, ifName);
    l_ifr.ifr_data = (void *)&l_ecmd;
    l_ecmd.cmd = (uint32_t)ETHTOOL_GSET;
    if (xnet_ioctl((sa_family_t)AF_INET, (unsigned long)SIOCETHTOOL, &l_ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Cannot get device settings: %s(%#x) .\n",
                     errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    if ((l_ecmd.supported & SUPPORTED_10baseT_Half) &&
        (l_ecmd.supported & ADVERTISED_10baseT_Half))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_HALF;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_10baseT_Full) &&
        (l_ecmd.supported & ADVERTISED_10baseT_Full))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_10BASE_T;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_FULL;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_100baseT_Half) &&
        (l_ecmd.supported & ADVERTISED_100baseT_Half))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_HALF;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_100baseT_Full) &&
        (l_ecmd.supported & ADVERTISED_100baseT_Full))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_100BASE_TX;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_FULL;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_1000baseT_Half) &&
        (l_ecmd.supported & ADVERTISED_1000baseT_Half))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_HALF;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_1000baseT_Full) &&
        (l_ecmd.supported & ADVERTISED_1000baseT_Full))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_FULL;
        }
    }
    if ((l_ecmd.supported & SUPPORTED_Autoneg) &&
        (l_ecmd.supported & ADVERTISED_Autoneg))
    {
        (*numSettingsReturned)++;
        if ((*numSettingsReturned) <= numSettings)
        {
            settings[(*numSettingsReturned)-1U].speed
                = XNET_MEDIA_SPEED_ETHERNET_AUTO;
            settings[(*numSettingsReturned)-1U].duplex
                = XNET_MEDIA_DUPLEX_AUTO;
        }
    }

end:
    KEEP_FIRST_ERRNO();
    if ((*numSettingsReturned) > numSettings)
    {
        errno = EOVERFLOW;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_media_set_physical_settings(
    const XNetIfName                            ifName, 
    const XNetPhysicalMediaSettings     * const settings)
{
    int32_t l_ret = 0;
    struct ethtool_cmd l_ecmd;
    struct ifreq l_ifr;

    IPLIB_ENTER(INFO, "xnet_media_set_physical_settings");
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if (settings == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: settings is NULL.\n"));
        errno = EINVAL;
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
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */
    /* About the speed and the duplex */
    (void) memset(&l_ecmd, 0, sizeof(l_ecmd));
    (void) memset(&l_ifr, 0, sizeof(l_ifr));
    (void) strcpy(l_ifr.ifr_name, ifName);
    l_ifr.ifr_data = (void *)&l_ecmd;
    l_ecmd.cmd = (uint32_t)ETHTOOL_GSET;
    if (xnet_ioctl((sa_family_t)AF_INET, (unsigned long)SIOCETHTOOL, &l_ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Cannot get device settings: %s(%#x) .\n",
                     errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    (void) xnet_translate_NDS2LNX_ifmedia(settings, &l_ecmd);
    l_ecmd.cmd = (uint32_t)ETHTOOL_SSET;
    l_ifr.ifr_data = (void *)&l_ecmd;
    if (xnet_ioctl((sa_family_t)AF_INET, (unsigned long)SIOCETHTOOL, &l_ifr) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("Cannot get device settings: %s(%#x) .\n",
                     errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        /* goto end; */
    }
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(INFO, l_ret);
}

