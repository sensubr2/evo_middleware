/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <jos.h>
#include <uw_host_devmon.h>

result_t notify_handler(devmon_msg_t msg, mdev_t dev, uint32_t param)
{
    DBG_I(DUTIL_DEVMON, ("DM: %d [%s] device %x param %d\n", 
        msg, devmon_get_str(msg), dev, param)); 

#ifdef DEBUG
    if (msg == DM_NEW_DEVICE_READY)
        devmon_dump_dev_desc(dev);
#endif

    return UWE_OK;
}

result_t devmon_sample_init(void)
{
    devmon_register_handler(notify_handler);
    return UWE_OK;
}

void devmon_sample_uninit(void)
{
    devmon_unregister_handler();
}

