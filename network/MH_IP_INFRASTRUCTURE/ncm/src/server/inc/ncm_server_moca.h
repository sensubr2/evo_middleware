#ifndef NCM_SERVER_MOCA_H_
#define NCM_SERVER_MOCA_H_

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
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
 ******************************************************************
 */


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_moca.h>

#include <ncm_server_interface.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_MOCA_VENDER_STRING_LENGTH 256
#define NCM_MOCA_HARDWARE_STRING_LENGTH 256

/*! @brief  The MoCA interface is able to cause the STB to exit a passive
 * standby state when beacon frames are received.
 */
#define NCM_MOCA_FEATURE_WAKE_ON_BEACON     (0x00001000U)



/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct ncm_server_moca_status
{
    NCM_MOCA_InterfaceState_t   interfaceState;
    uint8_t                     isNC;
    uint8_t                     failedAdmissions;
    uint32_t                    currentFrequency;
} ncm_server_moca_status_t;

#if 0
typedef struct ncm_server_moca_v0_capabilties
{
    uint32_t    supportedMoCAVersion;
    uint32_t    supportedBands;
    uint32_t    features;
    uint8_t     vendor[NCM_MOCA_VENDER_STRING_LENGTH];
    uint8_t     hwRevision[NCM_MOCA_HARDWARE_STRING_LENGTH];
} ncm_server_moca_v0_capabilties_t;
#endif


typedef struct ncm_server_moca_capabilties
{
#if 0
    ncm_server_moca_v0_capabilties_t    moca_v0_capabilties;
#else
    uint32_t features;  /*<! @brief  A bitfield of NCM_MOCA_FEATURES_* values. */
#endif
} ncm_server_moca_capabilties_t;


/***************************************************************************
 *          Defines
 ***************************************************************************/

/*typedef struct ncm_server_interface_status; */

typedef SYSTEM_STATUS (*ncm_moca_get_capabilities)(
                        ncm_server_interface_status   * interface,
                        ncm_server_moca_capabilties_t * capabilites);

typedef SYSTEM_STATUS (*ncm_moca_configure)(
                        ncm_server_interface_status   * interface,
                        const ncm_moca_config_t       * config);

typedef SYSTEM_STATUS (*ncm_moca_get_config)(
                        const ncm_server_interface_status * interface,
                        ncm_moca_config_t                 * config);

typedef SYSTEM_STATUS (*ncm_moca_get_status)(
                        const ncm_server_interface_status * interface,
                        ncm_server_moca_status_t          * moca_status);

typedef SYSTEM_STATUS (*ncm_moca_enable)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_moca_disable)(
                        ncm_server_interface_status * interface);



/***************************************************************************
 *          Structures
 ***************************************************************************/

struct ncm_moca_vt
{
    ncm_moca_get_capabilities   get_capabilities;
    ncm_moca_configure          configure;
    ncm_moca_get_config         get_config;
    ncm_moca_get_status         get_status;
    ncm_moca_enable             enable;
    ncm_moca_disable            disable;
};



/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern struct ncm_moca_vt g_moca_default_vt;


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Get the MoCA capabilities of the interface. */
SYSTEM_STATUS ncm_server_moca_get_capabilities(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        ncm_server_moca_capabilties_t     * capabilities);


/*! @brief  Configure MoCA interface */
SYSTEM_STATUS ncm_server_moca_configure(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        const ncm_moca_config_t           * mocaConfig);


/*! @brief  Get MoCA interface configuration. */
SYSTEM_STATUS ncm_server_moca_get_config(
        /*ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,*/
        const ncm_server_interface_status * interface,
        ncm_moca_config_t                 * mocaConfig);


/*! @brief  Get MoCA interface state. */
SYSTEM_STATUS ncm_server_moca_get_state(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        NCM_MOCA_InterfaceState_t         * mocaState);


/*! @brief  Enable MoCA interface */
SYSTEM_STATUS ncm_server_moca_enable(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName);


/*! @brief  Disable MoCA interface */
SYSTEM_STATUS ncm_server_moca_disable(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName);


/*! @brief  Get current MoCA operating frequency */
SYSTEM_STATUS ncm_server_moca_get_current_frequency(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        NCM_MOCA_ChannelFrequency_t       * frequency);



#ifdef __cplusplus
}
#endif

#endif /* NCM_SERVER_MOCA_H_ */

