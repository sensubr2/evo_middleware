/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>
#include <uw_host_devmon.h>

#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>

static devmon_notify_h devmon_handler;

result_t devmon_notify(devmon_msg_t msg, mdev_t dev, uint32_t param)
{
    if (devmon_handler)
        return devmon_handler(msg, dev, param);
    return UWE_OK;
}

void devmon_register_handler(devmon_notify_h handler)
{
    devmon_handler = handler;
}

void devmon_unregister_handler(void)
{
    devmon_handler = NULL;
}

result_t devmon_get_dev_desc(mdev_t mdev, devmon_dev_desc_t *desc)
{
    usbd_device_handle dev = (usbd_device_handle)mdev;
    
    if (!desc)
        return UWE_INVAL;

    DBG_I(DUTIL_DEVMON, ("DEVMON: Info for %p\n", dev));

    j_memset(desc, 0, sizeof(devmon_dev_desc_t));

    desc->dev_class     = dev->ddesc.bDeviceClass;
    desc->subclass      = dev->ddesc.bDeviceSubClass;
    desc->protocol      = dev->ddesc.bDeviceProtocol;

    if (dev->ddesc.idVendor)
    {
        desc->vendor        = UGETW(dev->ddesc.idVendor);
        desc->product       = UGETW(dev->ddesc.idProduct);
        desc->version       = UGETW(dev->ddesc.bcdDevice);
    }
    
    desc->parent        = (mdev_t)dev->myhub;
    desc->port          = dev->myport;
    desc->address       = dev->address;
    desc->config        = dev->config;
    desc->depth         = dev->depth;
    desc->speed         = dev->speed;
    desc->self_powered  = dev->self_powered;
    desc->power         = dev->power;
  
    if (dev->bdev)
    {
        desc->name      = j_device_get_nameunit(dev->bdev);
        desc->desc      = j_device_get_desc(dev->bdev);
    }

    return UWE_OK;
}

#ifdef DEBUG
static char *msg_str[DM_LAST + 1];

void devmon_init_str(void)
{
    msg_str[DM_NEW_DEVICE] = "New device connected";
    msg_str[DM_NEW_DEVICE_READY] = "Device ready for operation";
    msg_str[DM_NEW_DEVICE_NO_DRIVER] = "No driver found for device";
    msg_str[DM_NEW_DEVICE_ATTACHING] = "Attaching new device";
    msg_str[DM_NEW_DEVICE_ATTACH_DENIED] = "Device attach denied by devmon";
    msg_str[DM_DEVICE_DETACHING] = "Detaching device";
    msg_str[DM_DEVICE_DETACHED] = "Detached device";
    msg_str[DM_DEVICE_DISCONNECTED] = "Device disconnected";
    msg_str[DM_DEVICE_SUSPENDED] = "Device was suspended";
    msg_str[DM_DEVICE_RESUMED] = "Device was resumed";
    msg_str[DM_DEVICE_CONFIG_SETTING] = "Device setting new config";
    msg_str[DM_DEVICE_CONFIG_SET] = "Device new config set";

    msg_str[DM_UCOMP_ATTACH_SUBDEV] = "Attaching subdevice to ucompdev";
    msg_str[DM_UCOMP_DETACHING_SUBDEV] = "Starting subdevice detach";
    msg_str[DM_UCOMP_DETACHED_SUBDEV] = "Detached subdevice from ucompdev";

    msg_str[DM_ERROR_CANNOT_OPEN_EP0] = "Cannot open endpoint zero";
    msg_str[DM_ERROR_CANNOT_ALLOC_ADDR] = "Cannot find a free address";
    msg_str[DM_ERROR_CANNOT_SET_ADDR] = "Failed setting device address";
    msg_str[DM_ERROR_CANNOT_GET_FIRST_DESC] = "Failed getting first descriptor";
    msg_str[DM_ERROR_BAD_DEV_DESC] = "Invalid device descriptor";
    msg_str[DM_ERROR_CANNOT_GET_CONFIG] = "Failed setting configuration";
    msg_str[DM_ERROR_CANNOT_ATTACH] = "Failed attaching";
    msg_str[DM_ERROR_CANNOT_SET_CONFIG] = "Failed setting configuration";

    msg_str[DM_ERROR_HUB_TOO_DEEP] = "New hub is too deep";
    msg_str[DM_ERROR_HUB_GET_DESC] = "Failed getting hub descriptor";
    msg_str[DM_ERROR_HUB_BUSPWR_ATTACHED_TO_BUSPWR] = 
        "Bus powered hub attached to another bus powered hub";
    msg_str[DM_ERROR_HUB_NO_INTERFACE] = "No interface in hub descriptor";
    msg_str[DM_ERROR_HUB_NO_ENDPOINT] = "No endpoint in hub descriptor";
    msg_str[DM_ERROR_HUB_BAD_ENDPOINT] = "Invalid interrupt endpoint in hub";
    msg_str[DM_ERROR_HUB_CANNOT_OPEN_PIPE] = "Cannot open interrupt pipe";

    msg_str[DM_LAST] = "Invalid message !";
}

char *devmon_get_str(devmon_msg_t msg)
{
    if (!msg_str[0])
        devmon_init_str();
    
    return msg_str[msg];
}

void devmon_dump_dev_desc(mdev_t dev)
{
    devmon_dev_desc_t desc;
    result_t rc;

    rc = devmon_get_dev_desc(dev, &desc);
    if (rc)
        return;

    jprintf(" Device info %x (parent %x)\n", dev, desc.parent);
    
    if (desc.name)
        jprintf("   %s [%s]\n", desc.name, desc.desc);
    
    jprintf("   Class : %02x,   Sub-Class: %02x,   Protocol: %02x\n",
        desc.dev_class, desc.subclass, desc.protocol);

    jprintf("   Vendor: %04x, Product  : %04x, Version : %04x\n",
        desc.vendor, desc.product, desc.version);
    
    jprintf("   Addr: %02x, Config: %02x, Depth: %02d, Port: %02d, %s-speed, "
        "%s-powered (%dmA)\n",
        desc.address, desc.config, desc.depth, desc.port,
        (desc.speed == USB_SPEED_LOW ? "Low" : 
        (desc.speed == USB_SPEED_FULL ? "Full" : 
        (desc.speed == USB_SPEED_HIGH ? "High" : "Unknown"))),
        desc.self_powered ? "Self" : "Bus", desc.power);
}
#endif

