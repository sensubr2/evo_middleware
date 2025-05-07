#ifndef _JOS_DEVICE_H_
#define _JOS_DEVICE_H_

/* Device manipulation methods */
typedef struct jdevice_s *jdevice_t;

typedef enum {
    UMATCH_NONE,
    UMATCH_GENERIC,                                
    UMATCH_IFACECLASS_GENERIC,                      
    UMATCH_IFACECLASS,                         
    UMATCH_IFACECLASS_IFACESUBCLASS,             
    UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO,   
    UMATCH_VENDOR_IFACESUBCLASS,                
    UMATCH_VENDOR_IFACESUBCLASS_IFACEPROTO,      
    UMATCH_VENDOR_PRODUCT_CONF_IFACE,              
    UMATCH_VENDOR_PRODUCT_REV_CONF_IFACE,      
    UMATCH_DEVCLASS_DEVSUBCLASS,                
    UMATCH_DEVCLASS_DEVSUBCLASS_DEVPROTO,         
    UMATCH_VENDOR_DEVCLASS_DEVPROTO,                
    UMATCH_VENDOR_PRODUCT,                       
    UMATCH_VENDOR_PRODUCT_REV
} umatch_t;

typedef enum {
    DRV_IOCTL_NONE,

    /* Host Power Management related IOCTLs */
    DRV_IOCTL_PWR_CHILD_SUSPEND,
    DRV_IOCTL_PWR_CHILD_RESUME,
    DRV_IOCTL_PWR_HUB_REMOTE_WAKEUP,

    /* OTG related IOCTLS */
    /* OTG Controller IOCTLs */
    DRV_IOCTL_DEV_SUSPEND,
    DRV_IOCTL_DEV_RESUME,
    DRV_IOCTL_DEV_RESET,
    DRV_IOCTL_DEV_HNP_ENBL,
    DRV_IOCTL_DEV_HNP_ALT_SUPPORTED,
    DRV_IOCTL_HOST_SUSPEND,
    DRV_IOCTL_HOST_RESUME,
    DRV_IOCTL_HOST_IS_PERIPH_SUPPORTED,
    DRV_IOCTL_HOST_REMOTE_CONNECTED,
    DRV_IOCTL_HOST_REMOTE_DISCONNECTED,
    DRV_IOCTL_HOST_PERIPH_PARTIAL_SUPPORTED,
    DRV_IOCTL_HOST_PERIPH_NOT_SUPPORTED,
    /* Device Controller IOCTLs */
    DRV_IOCTL_DEV_ENABLE,
    DRV_IOCTL_DEV_DISABLE,
    /* Host Controller IOCTLs */
#define HOST_PORT_ENABLE_NO_RESET 0
#define HOST_PORT_ENABLE_RESET    1
    DRV_IOCTL_HOST_PORT_ENABLE,
    DRV_IOCTL_HOST_PORT_DISABLE,
    DRV_IOCTL_HOST_PORT_SUSPEND,
    DRV_IOCTL_HOST_PORT_RESUME,
    DRV_IOCTL_HOST_PORT_SET_POWER,
    DRV_IOCTL_HOST_ENABLE_HNP,
    DRV_IOCTL_HOST_PORT_CHANGE,
    /* Transceiver controller IOCTLs */
    DRV_IOCTL_TCD_GET_OPS,
    DRV_IOCTL_TCD_SET_CTX,

    /* Electrical Host Controller Tests IOCTLs*/
    DRV_IOCTL_SET_ETEST_MODE,

    DRV_IOCTL_LAST
} drv_ioctl_t;

void     *j_device_get_softc(jdevice_t dev);
void     *j_get_usbd_device(jdevice_t dev);
char     *j_device_get_desc(jdevice_t dev);
void      j_device_set_desc(jdevice_t dev, const char* desc);
void     *j_device_get_ivars(jdevice_t dev);
void      j_device_set_ivars(jdevice_t dev, void * ivars);
jbus_h    j_device_get_bus(jdevice_t dev);

jdevice_t jdevice_add(jdevice_t parent);
void      jdevice_delete(jdevice_t device);

jdevice_t j_device_get_parent(jdevice_t dev);
uint32_t   j_device_get_unit(jdevice_t dev);
char     *j_device_get_nameunit(jdevice_t dev);
void      j_device_set_nameunit(jdevice_t dev, char *name, uint32_t unit);

result_t  j_device_probe_and_attach(jdevice_t dev, void *usbd_device);
bool_t    j_device_attached(jdevice_t dev);
result_t  j_device_detach(jdevice_t dev);
    
result_t  j_device_suspend(jdevice_t dev);
result_t  j_device_resume(jdevice_t dev);
result_t  j_device_ioctl(jdevice_t dev, drv_ioctl_t ioctl, void *arg);

/* Register a Controller with parameters sent as ivars */
result_t add_generic_controller_ex(os_bus_h bus, int_t id, void **handle,
    void *args);

#define DRIVER_CONTROLLER       0x1
#define DRIVER_USB              0x2

typedef result_t (*driver_init_t)(void); 
typedef void     (*driver_uninit_t)(void);
typedef result_t (*driver_func_t)(jdevice_t dev);
typedef umatch_t (*driver_match_t)(jdevice_t dev);
typedef result_t (*driver_ioctl_t)(jdevice_t dev, drv_ioctl_t ioctl, void *arg);

typedef struct {
    driver_match_t      match;
    driver_func_t       attach;
    driver_func_t       detach;
    driver_func_t       suspend;
    driver_func_t       resume;
    driver_ioctl_t      ioctl;
    driver_init_t       uninit;
} driver_methods_t;

result_t jdriver_register(int_t type, driver_methods_t *methods,
    char *name, int_t id, uint32_t size);

/* Common way to declare a driver */
#define DRIVER_COMMON_DECLARE(type, name, id, size, init_func, uninit_func) \
        \
        static driver_methods_t __CONCAT(name, _methods) = {    \
                __CONCAT(name, _probe),         \
                __CONCAT(name, _attach),        \
                __CONCAT(name, _detach),        \
                __CONCAT(name, _suspend),       \
                __CONCAT(name, _resume),        \
                __CONCAT(name, _ioctl),         \
                (uninit_func)                   \
        }; \
        \
        result_t __CONCAT(name, _init)(void)    \
        {               \
                result_t rc; \
                \
                if ((init_func) != NULL) \
                { \
                    rc = (init_func)(); \
                    if (rc) \
                        return rc; \
                } \
                \
                rc = jdriver_register(type, &__CONCAT(name, _methods), \
                        #name, id, size); \
                if (rc && (uninit_func) != NULL) \
                    (uninit_func)(); \
                \
                return rc; \
        }

/* Common way to declare a usb driver */
#define DRIVER_USB_DECLARE(name) \
        DRIVER_COMMON_DECLARE(DRIVER_USB, name, 0, \
            sizeof(struct __CONCAT(name, _softc)), \
            (driver_init_t)NULL, (driver_init_t)NULL)

/* Declare usb driver with custom init/uninit function */
#define DRIVER_USB_DECLARE_CUSTOM_INIT(name, init_func, uninit_func) \
        DRIVER_COMMON_DECLARE(DRIVER_USB, name, 0, \
            sizeof(struct __CONCAT(name, _softc)), \
            init_func, uninit_func)

/* Common way to declare a controller driver */
#define DRIVER_CONTROLLER_DECLARE(name, size) \
        DRIVER_COMMON_DECLARE(DRIVER_CONTROLLER, name, \
            __CONCAT(controller_type_, name), size, \
            (driver_init_t)NULL, (driver_init_t)NULL)

/* Declare controller driver with custom init/uninit function */
#define DRIVER_CONTROLLER_DECLARE_CUSTOM_INIT(name, size, init_func, \
        uninit_func) \
        DRIVER_COMMON_DECLARE(DRIVER_CONTROLLER, name, \
            __CONCAT(controller_type_, name), size, \
            init_func, uninit_func)

#endif 

