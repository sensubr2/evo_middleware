/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
//#include <xtvtypes.h>
#include "jungo_error.h"

#include <jos.h>
#include <uw_host_mass.h>

result_t media_insert(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx);
void media_remove(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx);

#ifdef CONFIG_MASS_TEST_BUFF_SIZE
# define BUFF_SIZE       CONFIG_MASS_TEST_BUFF_SIZE
#else
# define BUFF_SIZE       (1024 * 1024 * 4)
#endif

static void *usb_dev = NULL;

Jungo_XBOOL XHddLowChkMediaChangeTag(int driveno)
{
    DBG_X(DPORT_BLOCK, ("BD: CheckMediaChange %d\n", driveno));
    return Jungo_XFALSE;
}

Jungo_XSTATUS XHddLowFlushTag(int driveno)
{
    DBG_I(DPORT_BLOCK, ("BD: LowFlush %d\n", driveno));
    return Jungo_XSTATUS_OK;
}

Jungo_XSTATUS XHddLowGetSerialNumberTag(int driveno, char* pserialno)
{
    DBG_I(DPORT_BLOCK, ("BD: GetSerialNumber %d\n", driveno));
    if (!usb_dev)
        return Jungo_XSTATUS_ERROR;

    memset(pserialno, 0x01, 10);
    return Jungo_XSTATUS_OK;
}
    
Jungo_XHddLow_Status XHddLowGetStatusTag(int driveno)
{
    DBG_I(DPORT_BLOCK, ("BD: GetStatus %d\n", driveno));
    if (!usb_dev)
        return Jungo_XHddLow_POWER_STATE_NOT_READY;
    return Jungo_XHddLow_OK;
}

#if 0
Jungo_XSTATUS XHddLowInitTag(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
{
    if (!usb_dev)
    {
        DBG_E(DPORT_BLOCK, ("BD: Init before being ready %p\n", errorHandler));
        return Jungo_XSTATUS_ERROR;
    }
        
    DBG_I(DPORT_BLOCK, ("BD: Init %p\n", errorHandler));
    return Jungo_XSTATUS_OK;
}
#endif

Jungo_XSTATUS XHddLowCloseTag(int driveno)
{
    DBG_I(DPORT_BLOCK, ("BD: LowClose %d\n", driveno));
    return Jungo_XSTATUS_OK;
}


Jungo_XSTATUS XHddLowOpenTag(int driveno, Jungo_XHddLow_DRIVE_INFO* pinfo)
{
    uwh_mass_media_t info;
   
    if (!usb_dev)
    {
        DBG_E(DPORT_BLOCK, ("BD: Open %d [%p : %d] before ready !\n",
            driveno, pinfo, pinfo->StructureSize));
        return Jungo_XSTATUS_ERROR;
    }
   
    jsafe_enter();

    if (uwh_mass_get_media_info(usb_dev, &info))
    {
        DBG_E(DPORT_BLOCK, ("BD: Open %d failed getting device info [%p:%d]\n",
            driveno, pinfo, pinfo->StructureSize));
        jsafe_leave();
        return Jungo_XSTATUS_ERROR;
    }

    pinfo->SectorSize           = info.sector_size;
    pinfo->TotalLba             = info.sector_count;
    pinfo->NumCylinders         = (info.sector_count / 128) / 128;
    pinfo->NumHeads             = 128;
    pinfo->SecPTrack            = 128;
    pinfo->MediaDescriptor      = 0xF8;
    pinfo->AllocationUnit       = 1;    

    jsafe_leave();

    DBG_E(DPORT_BLOCK, ("SectorSize[%ld] \n TotalLba[%ld] \n NumCylinders[%ld] \n NumHeads[%ld] ", 
                           pinfo->SectorSize, pinfo->TotalLba, pinfo->NumCylinders, pinfo->NumHeads ));

    DBG_I(DPORT_BLOCK, ("BD: Open return %d blocks of %d bytes\n",
        pinfo->TotalLba, pinfo->SectorSize));
    
    return Jungo_XSTATUS_OK;
}

Jungo_XSTATUS XHddLowReadTag(int driveno, Jungo_XULONG lba, void *buffer, Jungo_XUSHORT count)
{
    int rc;
    Jungo_XSTATUS ret = Jungo_XSTATUS_OK;
    mem_desc_t mem_desc;

    MEM_DESC_SET(&mem_desc, buffer, 0, NULL);

    if (!usb_dev)
        return Jungo_XSTATUS_ERROR;

    jsafe_enter();

    rc = uwh_mass_sync_transfer(usb_dev, &mem_desc, 0, lba, count, 
        UWH_MASS_FROM_DEVICE);

    DBG_E(DPORT_BLOCK, ("BD: Read %d start %d total %d to %p rc[%d] \n", 
            driveno, lba, count, buffer, rc));

    if (rc)
    {
        DBG_E(DPORT_BLOCK, ("BD: Read result %d\n", rc));
        ret = Jungo_XSTATUS_ERROR;
        goto Exit;
    }

    DBG_V(DPORT_BLOCK, ("BD: Read result %d\n", rc));
    
Exit:
    jsafe_leave();
    return Jungo_XSTATUS_OK;
}

Jungo_XSTATUS XHddLowWriteTag(int driveno, Jungo_XULONG lba, void *buffer, Jungo_XUSHORT count)
{
    int rc;
    Jungo_XSTATUS ret = Jungo_XSTATUS_OK;
    mem_desc_t mem_desc;
    
    MEM_DESC_SET(&mem_desc, buffer, 0, NULL);
    
    DBG_E(DPORT_BLOCK, ("BD: Write %d start %d total %d from %p\n",
        driveno, lba, count, buffer));
    
    if (!usb_dev)
        return Jungo_XSTATUS_ERROR;

    jsafe_enter();

    rc = uwh_mass_sync_transfer(usb_dev, &mem_desc, 0, lba, count, 
        UWH_MASS_TO_DEVICE);
    if (rc)
    {
        DBG_E(DPORT_BLOCK, ("BD: Write result %d\n", rc));
        rc = Jungo_XSTATUS_ERROR;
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
   // rc = XTVFS_Init();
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

result_t media_insert(uwh_mass_drv_h drv_ctx, uwh_mass_app_h *app_ctx)
{
   jsafe_leave();

   jsafe_enter();

   return UWE_OK;

}

void media_remove(uwh_mass_drv_h drv_ctx, uwh_mass_app_h app_ctx)
{
    DBG_E(DPORT_BLOCK, ("MassTest: Starting detach for drive\n"));
}

/* Interface to disk layer */
uwh_mass_callbacks_t disk_functions = {
    media_insert, 
    media_remove, 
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
