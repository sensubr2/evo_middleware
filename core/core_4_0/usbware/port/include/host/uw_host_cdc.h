/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */

/* CDC Class Driver General API */

#ifndef _UW_HOST_CDC_H_
#define _UW_HOST_CDC_H_

#include <uw_types.h>

/* General CDC Context Types */
typedef void *uwh_cdc_dev_h;
typedef void *uwh_cdc_app_h;

/* General CDC Application Callback Types */
/**
 * Function type:  cdc_general_command_cb_t
 * Description:    General CDC request completion application callback type.
 * Parameters:
 *     @app_ctx: (IN) Application context. 
 *     @app_priv: (IN) Private application data.
 *     @status:  (IN) Request status.
 *
 * Return value:   None
 * Scope:          Global
 **/
typedef void (*cdc_general_command_cb_t)(uwh_cdc_app_h app_ctx,
    void *app_priv, result_t status);

/**
 * Function type:  cdc_general_data_cb_t
 * Description:    General CDC data transfer completion application callback
 *                 type.
 * Parameters:
 *     @app_ctx: (IN) Application context. 
 *     @app_priv: (IN) Private application data.
 *     @buffer:  (IN) Handler to a buffer containing the transfer data.
 *     @act_len: (IN) The actual amount of bytes transferred.
 *     @status:  (IN) Transfer status.
 *
 * Return value:   None
 * Scope:          Global
 **/
typedef void (*cdc_general_data_cb_t)(uwh_cdc_app_h app_ctx, void *app_priv, 
    mem_desc_h buffer, uint32_t act_len, result_t status);

/* Communication Class Interface Requests */
result_t cdc_encapsulated_command_send(uwh_cdc_dev_h dev_ctx, mem_desc_h cmd, 
    uint16_t size, cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx,
    void *app_priv);

result_t cdc_encapsulated_response_get(uwh_cdc_dev_h dev_ctx, 
    mem_desc_h membuf, uint16_t size, cdc_general_data_cb_t cb, 
    uwh_cdc_app_h app_ctx, void *app_priv);

/* Data Class Interface Transfers */
result_t cdc_data_send(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer, 
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx, 
    void *app_priv);
result_t cdc_data_get(uwh_cdc_dev_h dev_ctx, mem_desc_h membuf, uint32_t size,
    cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx, void *app_priv);

#ifdef CONFIG_JHOST_CDC_UTILS
result_t cdc_data_send_safe(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer,
    uint32_t size, cdc_general_data_cb_t cb,
    uwh_cdc_app_h app_ctx, void *app_priv);
result_t cdc_data_get_safe(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer,
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx, 
    void *app_priv);
#endif

#endif

