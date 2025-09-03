/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#include "includes.h"
#include <xtvhd.h>
#include <uw_host_mass.h>

static void *usb_dev = NULL;

XBOOL XHddLowChkMediaChangeTag(int driveno)
{
    DBG_X(DPORT_BLOCK, ("BD: CheckMediaChange %d\n", driveno));
    return XFALSE;
}

XSTATUS XHddLowFlushTag(int driveno)
{
    DBG_I(DPORT_BLOCK, ("BD: LowFlush %d\n", driveno));
    return XSTATUS_OK;
}

XSTATUS XHddLowGetSerialNumberTag(int driveno, char* pserialno)
{
    DBG_I(DPORT_BLOCK, ("BD: GetSerialNumber %d\n", driveno));
    if (!usb_dev)
        return XSTATUS_ERROR;

    memset(pserialno, 0x01, 10);
    return XSTATUS_OK;
}
    
XHddLow_Status XHddLowGetStatusTag(int driveno)
{
    DBG_I(DPORT_BLOCK, ("BD: GetStatus %d\n", driveno));
    if (!usb_dev)
        return XHddLow_POWER_STATE_NOT_READY;
    return XHddLow_OK;
}

XSTATUS XHddLowInitTag(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
{
    if (!usb_dev)
    {
        DBG_E(DPORT_BLOCK, ("BD: Init before being ready %p\n", errorHandler));
        return XSTATUS_ERROR;
    }
        
    DBG_I(DPORT_BLOCK, ("BD: Init %p\n", errorHandler));
    return XSTATUS_OK;
}

XSTATUS XHddLowOpenTag(int driveno, XHddLow_DRIVE_INFO* pinfo)
{
    uwh_mass_media_t info;

    if (!usb_dev)
    {
        DBG_E(DPORT_BLOCK, ("BD: Open %d [%p : %d] before ready !\n",
            driveno, pinfo, pinfo->StructureSize));
        return XSTATUS_ERROR;
    }

    if (uwh_mass_get_media_info(usb_dev, &info))
    {
        DBG_E(DPORT_BLOCK, ("BD: Open %d failed getting device info [%p:%d]\n",
            driveno, pinfo, pinfo->StructureSize));
        return XSTATUS_ERROR;
    }

    pinfo->SectorSize           = info.sector_size;
    pinfo->TotalLba             = info.sector_count;
    pinfo->NumCylinders         = (info.sector_count / 128) / 128;
    pinfo->NumHeads             = 128;
    pinfo->SecPTrack            = 128;
    pinfo->MediaDescriptor      = 0xF8;
    pinfo->AllocationUnit       = 1;    

    DBG_I(DPORT_BLOCK, ("BD: Open return %d blocks of %d bytes\n",
        pinfo->TotalLba, pinfo->SectorSize));
    return XSTATUS_OK;
}

XSTATUS XHddLowReadTag(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
    int rc;
    XSTATUS ret = XSTATUS_OK;

    DBG_I(DPORT_BLOCK, ("BD: Read %d start %d total %d to %p\n", 
        driveno, lba, count, buffer));

    if (!usb_dev)
        return XSTATUS_ERROR;

    jsafe_enter();

    rc = uwh_mass_sync_transfer(usb_dev, buffer, 0, lba, count, 
        UWH_MASS_FROM_DEVICE);
    if (rc)
    {
        DBG_E(DPORT_BLOCK, ("BD: Read result %d\n", rc));
        ret = XSTATUS_ERROR;
        goto Exit;
    }

    DBG_V(DPORT_BLOCK, ("BD: Read result %d\n", rc));
    
Exit:
    jsafe_leave();
    return XSTATUS_OK;
}

XSTATUS XHddLowWriteTag(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
    int rc;
    XSTATUS ret = XSTATUS_OK;
    
    DBG_I(DPORT_BLOCK, ("BD: Write %d start %d total %d from %p\n",
        driveno, lba, count, buffer));
    
    if (!usb_dev)
        return XSTATUS_ERROR;

    jsafe_enter();

    rc = uwh_mass_sync_transfer(usb_dev, buffer, 0, lba, count, 
        UWH_MASS_TO_DEVICE);
    if (rc)
    {
        DBG_E(DPORT_BLOCK, ("BD: Write result %d\n", rc));
        rc = XSTATUS_ERROR;
        goto Exit;
    }

    DBG_V(DPORT_BLOCK, ("BD: Write result %d\n", rc));
    
Exit:
    jsafe_leave();
    return ret;
}

static result_t block_dev_attach_cb(uwh_mass_drv_h drv_ctx,
    uwh_mass_app_h *app_ctx)
{
    int rc;
    
    jsafe_leave();

    DBG_W(DPORT_BLOCK, ("BD: Attaching new dev\n"));
    usb_dev = drv_ctx;
    rc = XTVFS_Init();
    DBG_I(DPORT_BLOCK, ("XHD Init return %d\n", rc));
    
    jsafe_enter();
    
    return UWE_OK;
}

static void block_dev_detach_cb(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx)
{
    jsafe_leave();
    
    usb_dev = NULL;
    DBG_W(DPORT_BLOCK, ("BD: Starting detach\n"));
    
    jsafe_enter();
}

/* Interface to disk layer */
uwh_mass_callbacks_t disk_functions = {
    NULL,
    NULL,
    block_dev_attach_cb, 
    block_dev_detach_cb
};

int block_dev_init(void)
{
    DBG_W(DPORT_BLOCK, ("BD: Init\n"));
    return uwh_mass_register(&disk_functions);
}

void block_dev_uninit(void)
{
}
