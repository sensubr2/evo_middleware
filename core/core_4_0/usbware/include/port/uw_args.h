/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#ifndef _UW_ARGS_H_
#define _UW_ARGS_H_

typedef enum
{
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_MSD,
    DEVICE_TYPE_HID,
    DEVICE_TYPE_SERIAL,
    DEVICE_TYPE_LOOPBACK,
    DEVICE_TYPE_TEST,
    DEVICE_TYPE_CDC_ACM,
    DEVICE_TYPE_CDC_ECM,
    DEVICE_TYPE_CDC_OBEX,
    DEVICE_TYPE_VIDEO,
    DEVICE_TYPE_DFU,
    DEVICE_TYPE_SICD,
    DEVICE_TYPE_VENDOR
} fd_type_t;

typedef enum
{   /* Initialize USBWare host stack */
    UW_INIT_HOST = 1,                  

    /* Initialize USBWare device stack */
    UW_INIT_DEVICE,

    /* Initialize USBWare both host and device stacks */
    UW_INIT_HOST_DEVICE,

    /* Initialize USBWare OTG stack (includes also host and device stacks */
    UW_INIT_OTG
} uw_init_opt_t;

typedef result_t (*fd_init_func_t)(void *ctx);
typedef struct 
{
    fd_type_t type;             /* Function driver type */
    uint8_t count;              /* Number of instances of 'type' */
    fd_init_func_t init_func;   /* Optional parameter for vendor specific
                                   function drivers - requires type to be 
                                   FD_TYPE_VENDOR */
} fd_instance_t;

typedef struct {
    uint_t self_powered : 1;
    uint_t remote_wakeup: 1;
#ifdef CONFIG_JOTG
    uint_t srp_support: 1;
    uint_t hnp_support: 1;
#endif
    
    uint8_t max_power; /* In 2mAmp units */

    uint16_t vendor;
    uint16_t product;
    uint16_t release;

    uint8_t dev_class;
    uint8_t dev_sub_class;
    uint8_t dev_protocol;

    char *product_name;
    char *product_manufacturer;
    char *product_serial;
} dev_info_t;

typedef struct
{
    uint8_t controller_idx;     /* Zero based */
    bool_t auto_enable;
#ifndef CONFIG_FULL_SPEED_ONLY
    bool_t full_speed_only;
#endif
    dev_info_t *dev_info;    
    uint8_t num_of_fd_instances;
    fd_instance_t *fd_instances;
} device_params_t;

typedef struct 
{
    /* For static memory management */
#ifdef CONFIG_MEMPOOL
    void *mem_buf;
    uint32_t mem_buf_size;
#endif

#ifdef CONFIG_POOL_DMA
    void *dma_vbuf;
    void *dma_pbuf;
    uint32_t dma_buf_size;
# ifdef CONFIG_POOL_DMA_CACHABLE
    void *dma_cachable_vbuf;
    void *dma_cachable_pbuf;
    uint32_t dma_cachable_size;
# endif
#endif
    
    uw_init_opt_t init_opt;

    /* Relevant only for device stack */
    uint8_t num_of_devices;
    device_params_t *devices;
} uw_args_t;

uw_args_t *get_uw_args(void);
#endif
