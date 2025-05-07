/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

/* CDC_ACM Class Driver API */

#ifndef _UW_HOST_CDC_ACM_H_
#define _UW_HOST_CDC_ACM_H_

#include "uw_host_cdc.h"

#define UWH_ACM_RESUME_FROM_WAIT   0x0000
#define UWH_ACM_WAIT_FOREVER       0xffff

/* ACM Device Capabilities */
#define UWH_ACM_COMM_FEATURE_SUPPORT     0x01
#define UWH_ACM_LINE_CODING_SUPPORT      0x02
#define UWH_ACM_SEND_BREAK_SUPPORT       0x04
#define UWH_ACM_NETWORK_NOTIFY_SUPPORT   0x08

/* Line Coding Stop Bits */
enum uwh_acm_lc_stop_bits_t {
    UWH_ACM_LC_1_STOP_BITS          = 0,
    UWH_ACM_LC_1_5_STOP_BITS        = 1,
    UWH_ACM_LC_2_STOP_BITS          = 2
};

/* Line Coding Parity */
enum uwh_acm_lc_parity_t {
    UWH_ACM_LC_PARITY_NONE          = 0,
    UWH_ACM_LC_PARITY_ODD           = 1,
    UWH_ACM_LC_PARITY_EVEN          = 2,
    UWH_ACM_LC_PARITY_MARK          = 3,
    UWH_ACM_LC_PARITY_SPACE         = 4
};

/* Line Coding Data Bits */
enum uwh_acm_lc_data_bits_t {
    UWH_ACM_LC_DATA_5_BITS          = 5,
    UWH_ACM_LC_DATA_6_BITS          = 6,
    UWH_ACM_LC_DATA_7_BITS          = 7,
    UWH_ACM_LC_DATA_8_BITS          = 8,
    UWH_ACM_LC_DATA_16_BITS         = 16
};

/* Line Coding Structure*/
typedef __PACKED_PRE__ struct uwh_acm_line_coding {
    uint32_t dte_rate;          /* BAUD rate */
    uint8_t char_format;        /* Use uwh_acm_lc_stop_bits_t */
    uint8_t parity_type;        /* Use uwh_acm_lc_parity_t */
    uint8_t data_bits;          /* Use uwh_acm_lc_data_bits_t */
}__PACKED_POST__ uwh_acm_line_coding_t;

/* Control Signal Bitmap Codes */
enum uwh_acm_ctrl_sig_bitmap_t {
    UWH_ACM_DTE_PRESENT              = 0x0001,
    UWH_ACM_ACTIVATE_CARRIER         = 0x0002
};

/* ACM Application Device Attach/Detach Callback Types */
/**
 * Function type:  uwh_acm_attach_cb_t
 * Description:    Attaches a device to the ACM class driver.   
 * Parameters:
 *     @dev_ctx:      (IN) ACM class driver context.
 *     @capabilities: (IN) A bit mask of ACM device capabilities.
 *     @app_ctx:      (IN) Application context. 
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
typedef result_t (*uwh_acm_attach_cb_t)(uwh_cdc_dev_h dev_ctx, 
    uint8_t capabilities, uwh_cdc_app_h *app_ctx);
/**
 * Function type:  uwh_acm_detach_cb_t
 * Description:    Detaches a device from the ACM class driver.   
 * Parameters:
 *     @app_ctx: (IN) Application context. 
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
typedef void (*uwh_acm_detach_cb_t)(uwh_cdc_app_h app_ctx);

/* Communication Feature Selector Codes */
typedef enum {
    UWH_ACM_FS_ABSTRACT_STATE       = 0x01,
    UWH_ACM_FS_COUNTRY_STATE        = 0x02  
} uwh_acm_comm_fs_t;

/* Comm Feature Status */
typedef union uwh_acm_comm_feature_setting {
    uint16_t abstract_state;
    uint16_t country_code;      /* Country code as defined in ISO3166 */
} uwh_acm_comm_feature_setting_t;

/* Abstract State Selector Codes */
enum uwh_acm_abstract_state_t {
    UWH_ACM_COMM_DATA_MULTIPLEXING  = 0x0001,
    UWH_ACM_COMM_IDLE_SETTING       = 0x0002
};

/* Serial State Codes */
enum uwh_acm_serial_state_t {
    UWH_ACM_SERIAL_DCD              = 0x0001,
    UWH_ACM_SERIAL_DSR              = 0x0002,
    UWH_ACM_SERIAL_BREAK            = 0x0004,
    UWH_ACM_SERIAL_RING_SIG         = 0x0008,
    UWH_ACM_SERIAL_FRAMING_ERROR    = 0x0010,
    UWH_ACM_SERIAL_PARITY_ERROR     = 0x0020,
    UWH_ACM_SERIAL_OVERRUN_ERROR    = 0x0040
};


/* ACM Application Event Notification Callback Types */
/**
 * Function type:  uwh_acm_net_connection_cb_t
 * Description:    NETWORK_CONNECTION notification handler.
 * Parameters:
 *     @app_ctx:           (IN) Application context.
 *     @connection_status: (IN) Connection status:
 *                              1  = Network connected.
 *                              0 = Network disconnected.
 *
 * Return value:   None
 * Scope:          Global
 **/
typedef void (*uwh_acm_net_connection_cb_t)(uwh_cdc_app_h app_ctx, 
    bool_t connection_status);
/**
 * Function type:  uwh_acm_response_available_cb_t
 * Description:    RESPONSE_AVAILABLE notification handler.
 *                 The application can retrieve the response by calling the ACM
 *                 class driver's cdc_encapsulated_response_get() function.
 * Parameters:
 *     @app_ctx:           (IN) Application context.
 *
 * Return value:   None
 * Scope:          Global
 **/
typedef void (*uwh_acm_response_available_cb_t)(uwh_cdc_app_h app_ctx);
/**
 * Function type:  uwh_acm_serial_state_cb_t
 * Description:    SERIAL_STATE notification handler.
 * Parameters:
 *     @app_ctx:      (IN) Application context.
 *     @serial_state: (IN) UART state bitmap - see uwh_acm_serial_state_t for
 *                         applicable flags.

 *
 * Return value:   None
 * Scope:          Global
 **/
typedef void (*uwh_acm_serial_state_cb_t)(uwh_cdc_app_h app_ctx,
    uint16_t serial_state);

/* ACM Application Callbacks Structure - supplied at registration */
typedef struct {
    uwh_acm_attach_cb_t                 attach;
    uwh_acm_detach_cb_t                 detach;
    uwh_acm_net_connection_cb_t         net_connection;
    uwh_acm_response_available_cb_t     response_available;
    uwh_acm_serial_state_cb_t           serial_state;
} uwh_acm_callbacks_t;

/* ACM Class Driver Functions */
result_t uwh_acm_register(uwh_acm_callbacks_t *acm_cb);
result_t uwh_acm_unregister(void);

result_t uwh_acm_suspend(uwh_cdc_dev_h dev_ctx);
result_t uwh_acm_resume(uwh_cdc_dev_h dev_ctx);

result_t uwh_acm_enable(uwh_cdc_dev_h dev_ctx);
result_t uwh_acm_disable(uwh_cdc_dev_h dev_ctx);

result_t uwh_acm_set_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, uwh_acm_comm_feature_setting_t state,
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx);

result_t uwh_acm_get_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, uwh_acm_comm_feature_setting_t *state,
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx);

result_t uwh_acm_clear_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx);

result_t uwh_acm_get_line_coding(uwh_cdc_dev_h dev_ctx, 
    uwh_acm_line_coding_t *line_coding, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx);

result_t uwh_acm_set_line_coding(uwh_cdc_dev_h dev_ctx,
    uwh_acm_line_coding_t *line_coding, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx);

result_t uwh_acm_set_control_line_state(uwh_cdc_dev_h dev_ctx,
    uint16_t ctrl_sig_bitmap, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx);

result_t uwh_acm_send_break(uwh_cdc_dev_h dev_ctx, uint16_t timeout, 
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx);

#endif
