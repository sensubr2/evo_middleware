/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _DEV_MONITOR_H_
#define _DEV_MONITOR_H_

#include <uw_types.h>

typedef void *mdev_t;

typedef struct {
    uint8_t     dev_class;
    uint8_t     subclass;
    uint8_t     protocol;
    uint16_t    vendor;
    uint16_t    product;
    uint16_t    version;
    
    char        *name;
    char        *desc;
    
    uint8_t     address;       /* USB address */
    uint8_t     config;        /* Current configuration # */
    uint8_t     depth;         /* Distance from root hub */
    uint8_t     port;          /* Port in Hub */

#define USB_SPEED_LOW           1
#define USB_SPEED_FULL          2
#define USB_SPEED_HIGH          3
    uint8_t     speed;         /* low/full/high speed */
    bool_t      self_powered;  /* self/bus powered */
    uint16_t    power;         /* mA the device uses */

    mdev_t      parent;        /* Our parent hub */
} devmon_dev_desc_t;

typedef enum {
    DM_NEW_DEVICE,
    DM_NEW_DEVICE_READY,
    DM_NEW_DEVICE_NO_DRIVER,
    DM_NEW_DEVICE_ATTACHING,
    DM_NEW_DEVICE_ATTACH_DENIED,

    DM_DEVICE_DETACHING,
    DM_DEVICE_DETACHED,
    DM_DEVICE_DISCONNECTED,
    DM_DEVICE_SUSPENDED,
    DM_DEVICE_RESUMED,
    DM_DEVICE_CONFIG_SETTING,
    DM_DEVICE_CONFIG_SET,

    DM_UCOMP_ATTACH_SUBDEV,
    DM_UCOMP_DETACHING_SUBDEV,
    DM_UCOMP_DETACHED_SUBDEV,

    DM_ERROR_CANNOT_OPEN_EP0,
    DM_ERROR_CANNOT_ALLOC_ADDR,
    DM_ERROR_CANNOT_SET_ADDR,
    DM_ERROR_CANNOT_GET_FIRST_DESC,
    DM_ERROR_BAD_DEV_DESC,
    DM_ERROR_CANNOT_GET_CONFIG,
    DM_ERROR_CANNOT_ATTACH,
    DM_ERROR_CANNOT_SET_CONFIG,

    DM_ERROR_HUB_TOO_DEEP,
    DM_ERROR_HUB_GET_DESC,
    DM_ERROR_HUB_BUSPWR_ATTACHED_TO_BUSPWR,
    DM_ERROR_HUB_NO_INTERFACE,
    DM_ERROR_HUB_NO_ENDPOINT,
    DM_ERROR_HUB_BAD_ENDPOINT,
    DM_ERROR_HUB_CANNOT_OPEN_PIPE,

    DM_LAST
} devmon_msg_t;

typedef result_t (*devmon_notify_h)(devmon_msg_t msg, mdev_t dev, 
    uint32_t param);

void devmon_register_handler(devmon_notify_h handler);
void devmon_unregister_handler(void);

result_t devmon_get_dev_desc(mdev_t dev, devmon_dev_desc_t *desc);

#ifdef DEBUG
char *devmon_get_str(devmon_msg_t msg);
void devmon_dump_dev_desc(mdev_t dev);
#endif

#endif

