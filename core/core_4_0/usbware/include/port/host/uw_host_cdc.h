/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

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

/* Device Connectivity */
/**
 * Function type:  uwh_cdc_enable_t
 * Description:    Enables an attached CDC device.
 * Parameters:
 *     @dev_ctx:   (IN) CDC class driver context
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_enable_t)(uwh_cdc_dev_h dev_ctx);
/**
 * Function type:  uwh_cdc_disable_t
 * Description:    Disables an attached CDC device.
 * Parameters:
 *     @dev_ctx:   (IN) CDC class driver context
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_disable_t)(uwh_cdc_dev_h dev_ctx);

/* Power Management */
/**
 * Function type:  uwh_cdc_resume_t
 * Description:    Resumes normal operation of a CDC device.
 * Parameters:
 *     @dev_ctx:   (IN) CDC class driver context
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_resume_t)(uwh_cdc_dev_h dev_ctx);
/**
 * Function type:  uwh_cdc_suspend_t
 * Description:    Suspends operation of a CDC device.
 * Parameters:
 *     @dev_ctx:   (IN) CDC class driver context
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_suspend_t)(uwh_cdc_dev_h dev_ctx);

/* Data Class Interface Transfers */
/**
 * Function type:  uwh_cdc_write_t
 * Description:    Performs an asynchronous data transfer from the host to the
 *                 device.
 * Parameters:
 *     @dev_ctx:  (IN) CDC class driver context
 *     @membuf:   (IN) Handle to a buffer containing the data to send
 *     @size:     (IN) The amount of bytes to transfer
 *     @cb:       (IN) Completion callback
 *     @app_ctx:  (IN) Application context
 *     @cb_priv:  (IN) Private callback context to be passed to @cb
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_write_t)(uwh_cdc_dev_h dev_ctx, mem_desc_h buffer,
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
    void *cb_priv);
/**
 * Function name:  uwh_cdc_read_t
 * Description:    Performs an asynchronous data transfer from the device to the
 *                 host.
 * Parameters:
 *     @dev_ctx:  (IN) CDC class driver context
 *     @membuf:   (IN) Handle to a buffer for storing the read data
 *     @size:     (IN) The amount of bytes to transfer
 *     @cb:       (IN) Completion callback
 *     @app_ctx:  (IN) Application context
 *     @cb_priv:  (IN) Private callback context to be passed to @cb
 *
 * Return value:   UWE_OK on success, otherwise an error code
 **/
typedef result_t (*uwh_cdc_read_t)(uwh_cdc_dev_h dev_ctx, mem_desc_h membuf,
    uint32_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
    void *cb_priv);

/* Communication Class Interface Requests */
result_t cdc_encapsulated_command_send(uwh_cdc_dev_h dev_ctx, mem_desc_h cmd, 
    uint16_t size, cdc_general_data_cb_t cb, uwh_cdc_app_h app_ctx,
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

