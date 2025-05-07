/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>
#include "jms_scsi.h"
#include <uw_host_mass.h>
#include "jms_device.h"
#include "jms_devmgr.h"

uwh_mass_callbacks_t *upper_layer = NULL;

/* Register upper layer handler functions */
result_t uwh_mass_register(uwh_mass_callbacks_t *functions)
{
    LOCK_CHECK;

    if (!functions)
        return UWE_INVAL;

    if (upper_layer)
    {
        DBG_E(DMASS_DISK, ("DISK: Disk handler registration after " 
            "one was already registered \n"));
        return UWE_INVAL;
    }

    DBG_I(DMASS_DISK, ("DISK: Registering upper layer handler %p\n", 
        functions));

    upper_layer = functions;
    return UWE_OK;
}

void uwh_mass_unregister(void)
{
    LOCK_CHECK;

    upper_layer = NULL;
}

result_t disk_attach(ms_device_t *device)
{
    result_t rc = UWE_OK;

    DBG_I(DMASS_DISK, ("DISK: Attach to upper %p\n", device));

    if (!upper_layer)
    {
        DBG_E(DMASS_DISK, ("DISK: No upper layer registered with disk "
            "driver\n"));
        return UWE_INVAL;
    }

    device->flags.media_inserted = 1;

    /* Attach to upper layer */
    rc = upper_layer->media_insert((void *)device, &device->upper_context);
    if (rc)
    {
        DBG_E(DMASS_DISK, ("DISK: Error attaching to upper layer %d.\n", rc));
        return rc;
    }
    device->flags.media_notify_done = 1;

#ifdef CONFIG_TEST_DICT
    jtest_dict_add(TEST_DEV_MEDIA, device);
#endif

    return UWE_OK;
}

void disk_detach(ms_device_t *device)
{
    DBG_I(DMASS_DISK, ("DISK: Detach from upper %p\n", device));

    if (!upper_layer)
    {
        DBG_E(DMASS_DISK, ("DISK: No upper layer registered with disk "
            "driver\n"));
        return;
    }

    if (!device->flags.media_notify_done)
    {
        DBG_E(DMASS_DISK, ("DISK: Trying to notify of media removal while "
            "no notification about media insertion was made !\n"));
        return;
    }

    device->flags.media_notify_done = 0;

#ifdef CONFIG_TEST_DICT
    jtest_dict_del(TEST_DEV_MEDIA, device);
#endif
    
    device->flags.media_inserted = 0;

    /* Detach from upper layer */
    upper_layer->media_remove((void *)device, device->upper_context);
}

result_t uwh_mass_get_media_info(uwh_mass_drv_h drv_ctx, uwh_mass_media_t *info)
{
    ms_device_t *device = drv_ctx;

    LOCK_CHECK;

    if (!device)
        return UWE_INVAL;

    if (!device->flags.media_inserted)
        return UWE_NODEV;

    DBG_I(DMASS_DISK, ("DISK: Disk get media info:\n"
        "   Device name     : %s\n"
        "   Device type     : %d\n"
        "   Sector size     : %ld Bytes\n"
        "   Sector count    : %ld\n"
        "   Disk size       : %ldMB\n"
        "   Medium type     : %d\n"
        "   Write protected : %d\n",
        device->product,
        device->devtype,
        device->sector_size,
        device->sector_count,
        ((device->sector_count / 1024) * device->sector_size) / 1024,
        device->medium_type,
        device->flags.write_protected));

    info->sector_count  = device->sector_count;
    info->sector_size   = device->sector_size;
    info->medium_type   = device->medium_type;
    info->write_protect = (uint8_t)device->flags.write_protected;
    info->heads         = device->heads;
    info->sectors       = device->sectors;
    info->cylinders     = device->cylinders;

    return UWE_OK;
}

result_t uwh_mass_sync_transfer(uwh_mass_drv_h drv_ctx, mem_desc_h buffer, 
    uint8_t flags, uint32_t start_sector, uint32_t num_sectors, 
    uwh_mass_transfer_dir_t dir)
{
    ms_device_t *device = (ms_device_t *)drv_ctx;
    uint32_t    transfer_size;
    uint32_t    transferred;
    result_t    rc;

    LOCK_CHECK;

    DBG_V(DMASS_DISK, ("DISK: Transfer request !\n"));

    if (!device)
        return UWE_INVAL;

    if (!device->flags.media_inserted)
        return UWE_NODEV;

    if (device->flags.pending_removal || device->flags.suspended)
        return UWE_STATE;

    device_stop_polling(device);

    /* Prevent device removal */
    device->remove_lock++;

    transferred = transfer_size = num_sectors * device->sector_size;

     rc = scsi_read_write(device, start_sector, num_sectors, buffer, flags, 
        &transferred, dir == UWH_MASS_TO_DEVICE ? DATA_OUT : DATA_IN);

    if (transfer_size != transferred)
    {
        DBG_W(DMASS_DISK, ("DISK: Short transfer, error reported to upper "
            "layer\n"));
        rc = UWE_IO;
    }

    /* Restart media polling, if there was an error, poll immediately */
    device_start_polling(device, rc ? 1 : 0);

    /* Allow device removal */
    device->remove_lock--;

    return rc;
}

result_t uwh_mass_suspend(uwh_mass_drv_h drv_ctx) 
{
    ms_device_t *device = (ms_device_t *)drv_ctx;
    result_t rc;

    LOCK_CHECK;

    if (!drv_ctx)
        return UWE_INVAL;

    if (device->flags.suspended)
        return UWE_INVAL;

    DBG_I(DMASS_POWER, ("DISK: Selective suspend on %s\n", device->product));

    CORE_SAFE_ENTER;
    rc = jms_devmgr_suspend_device(device);
    CORE_SAFE_LEAVE;

    return rc;
}

result_t uwh_mass_resume(uwh_mass_drv_h drv_ctx) 
{
    ms_device_t *device = (ms_device_t *)drv_ctx;
    result_t rc;

    LOCK_CHECK;

    if (!drv_ctx)
        return UWE_INVAL;

    if (!device->flags.suspended)
        return UWE_INVAL;

    DBG_I(DMASS_POWER, ("DISK: Selective resume on %s\n", device->product));

    CORE_SAFE_ENTER;
    rc = jms_devmgr_resume_device(device);
    CORE_SAFE_LEAVE;

    return rc;
}

result_t uwh_mass_do_scsi(uwh_mass_drv_h drv_ctx,
    uwh_mass_scsi_command_t *scsi_cmd)
{
    ms_device_t *device = (ms_device_t *)drv_ctx;
    result_t rc;
    scsi_cmd_t cmd;
    scsi_data_pkt_t *pdata = NULL;
    scsi_data_pkt_t data;
    scsi_data_pkt_t sense;

    DBG_V(DMASS_DISK, ("uwh_mass_do_scsi: Enter\n"));

    LOCK_CHECK;

    if (!drv_ctx)
    {
        return UWE_INVAL;
    }

    j_memset(&cmd, 0, sizeof(scsi_cmd_t));

    cmd.lun = device->lun;
    cmd.cmd = scsi_cmd->cmd_buff;
    cmd.size = scsi_cmd->cmd_len;
    cmd.timeout = scsi_cmd->timeout;
    
    if (scsi_cmd->direction == UWH_MASS_FROM_DEVICE)
    {
    	cmd.direction = DATA_IN;
    }
    else
    {
    	cmd.direction = DATA_OUT;
    }

    j_memset(&data, 0, sizeof(scsi_data_pkt_t));

    if (scsi_cmd->data_len)
    {
	data.transfer_size = scsi_cmd->data_len;
	j_memcpy(&data.buffer, &scsi_cmd->data_buff, sizeof(mem_desc_t));

	pdata = &data;
    }
 
    j_memset(&sense, 0, sizeof(scsi_data_pkt_t));

    sense.transfer_size = UWH_MASS_SENSE_BUFF_SIZE;

    MEM_DESC_SET(&sense.buffer, scsi_cmd->sense_buff, 0, NULL);

    rc = scsi_do_cmd(device, &cmd, pdata, &sense);
    
    scsi_cmd->status = rc;
    scsi_cmd->bytes_transfered = data.bytes_transfered;
    scsi_cmd->sense_len = sense.bytes_transfered;

    DBG_V(DMASS_DISK, ("uwh_mass_do_scsi: Finished (%s)\n", uwe_str(rc)));

    return rc;
}

