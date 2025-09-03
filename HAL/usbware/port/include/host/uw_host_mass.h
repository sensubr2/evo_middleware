/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _UW_HOST_MASS_H_
#define _UW_HOST_MASS_H_

#define UWH_MASS_BLK_MAX_CDB		16
#define UWH_MASS_SENSE_BUFF_SIZE	96

/* Device context types */
typedef void *uwh_mass_drv_h;
typedef void *uwh_mass_app_h;

typedef struct {
    uint32_t    sector_count;
    uint32_t    sector_size;
    uint8_t     medium_type;
    uint8_t     write_protect;
    uint8_t     heads;
    uint8_t     sectors;
    uint32_t    cylinders;
} uwh_mass_media_t;

typedef struct {
    uint8_t     subclass;
    uint8_t     devtype;
    uint8_t     lun;
    uint8_t     *vendor;  /* ASCII vendor ID */
    uint8_t     *product; /* ASCII product ID */
    uint16_t    release;
    uint8_t     removable;
} uwh_mass_device_t;

typedef enum {
    UWH_MASS_TO_DEVICE,
    UWH_MASS_FROM_DEVICE
} uwh_mass_transfer_dir_t;

typedef struct uwh_mass_scsi_command {
    uint8_t			cmd_buff[UWH_MASS_BLK_MAX_CDB];
    uint8_t			cmd_len;
    uwh_mass_transfer_dir_t	direction;
    uint32_t			timeout;

    mem_desc_t			data_buff;
    uint32_t			data_len;

    uint32_t    		bytes_transfered;
    result_t			status;

    uint8_t			sense_buff[UWH_MASS_SENSE_BUFF_SIZE];
    uint8_t			sense_len;
} uwh_mass_scsi_command_t;

result_t uwh_mass_get_media_info(uwh_mass_drv_h drv_ctx, 
    uwh_mass_media_t *pinfo);
result_t uwh_mass_get_device_info(uwh_mass_drv_h drv_ctx, 
    uwh_mass_device_t *pinfo);

result_t uwh_mass_sync_transfer(uwh_mass_drv_h drv_ctx, mem_desc_h buffer, 
    uint8_t flags, uint32_t start_sector, uint32_t num_sectors, 
    uwh_mass_transfer_dir_t dir);

void *uwh_mass_get_usbd_handle(uwh_mass_drv_h drv_ctx);

result_t uwh_mass_suspend(uwh_mass_drv_h drv_ctx);
result_t uwh_mass_resume(uwh_mass_drv_h drv_ctx);

result_t uwh_mass_do_scsi(uwh_mass_drv_h drv_ctx,
    uwh_mass_scsi_command_t *scsi_cmd);

typedef struct {
    /* Media insertion and removal */
    result_t (*media_insert)(uwh_mass_drv_h drv_ctx, 
        uwh_mass_app_h *app_ctx);
    void     (*media_remove)(uwh_mass_drv_h drv_ctx, 
        uwh_mass_app_h app_ctx);

    /* Optional callbacks, device connection (prior to any media exploring) */
    result_t (*device_attach)(uwh_mass_drv_h drv_ctx, 
        uwh_mass_app_h *app_ctx);
    void     (*device_detach)(uwh_mass_drv_h drv_ctx, 
        uwh_mass_app_h app_ctx);
} uwh_mass_callbacks_t;

/* Register the application with the mass-storage class driver */
result_t uwh_mass_register(uwh_mass_callbacks_t *functions);
void uwh_mass_unregister(void);

#endif

