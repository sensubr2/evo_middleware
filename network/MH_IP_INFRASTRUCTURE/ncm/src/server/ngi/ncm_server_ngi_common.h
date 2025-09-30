#ifndef _NCM_SERVER_NGI_COMMON_H_
#define _NCM_SERVER_NGI_COMMON_H_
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


/**************************/
/*        Include         */
/**************************/

#include <ncm_server_interface.h>   /* for ncm_server_interface_status */

#include <ncm_server_ngi_main.h>    /* for NGI defines */



/***************************************************************************
 *          Macros
 ***************************************************************************/

/*! @brief Check whether the feature bit is set in the bits field. */
#define NCM_NGI_COMMON_IS_FEATURE_SUPPORTED(capa, feature_bit)  ((feature_bit == (capa & feature_bit)) ? true : false)


#define NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR( func )                         \
    do {                                                                        \
        if(NULL == func) {                                                      \
            NCM_LOG_ERROR(("NCM NGI - Function not in virtual table: %s", #func)); \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                \
            goto Error;                                                         \
        }                                                                       \
    } while (0)


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Return a textual representation of a NGI status. */
const char *ncm_ngi_status_itos(NGI_STATUS ngi_status);

/*! @brief  Convert an NGI status into a NCM status. */
SYSTEM_STATUS ncm_ngi_common_convert_status(NGI_STATUS ngi_status);

/*! @brief  Convert an NGI addressing type into a NCM one. */
NCM_IF_AddressingType_t ncm_ngi_common_convert_addressing_type(NGIAddressingType ngi_addressing_type);

/*! @brief  Return a textual representation of a NGI service. */
const char *ncm_ngi_service_itos(NGIService service);

/*! @brief  Return a textual representation of a NGI device. */
const char *ncm_ngi_common_device_print_name(const NGIDevice * dev);

/*! @brief  Create an interface name based on the NGI device handle. */
void ncm_ngi_common_create_if_name(NCM_IF_Name_t ifName, const NGIDevice * dev);

/*! @brief  Return the NCM interface corresponding to the given NGI device handle. */
ncm_server_interface_status *ncm_ngi_get_interface_from_ngi_dev(const NGIDevice * dev);


#endif /* _NCM_SERVER_NGI_COMMON_H_ */
