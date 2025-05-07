/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jms_scsi.h"
#include <jos.h>
#include "jms_quirks.h"
#include "jms_devmgr.h"
#include "jms_transport.h"

static result_t unsafe_scsi_get_sense_data(ms_device_t *device);
static result_t unsafe_scsi_inquiry(ms_device_t *device);
static result_t unsafe_scsi_mode_sense_10(ms_device_t *device);
static result_t unsafe_scsi_mode_sense_6(ms_device_t *device);
static result_t unsafe_scsi_read_capacity(ms_device_t *device);
static result_t unsafe_scsi_read_partsize(ms_device_t *device);
static result_t unsafe_scsi_test_unit_ready(ms_device_t *device);
static result_t unsafe_scsi_unit_attention(ms_device_t *device);
static result_t unsafe_scsi_send_diagnostic(ms_device_t *device);
static result_t unsafe_scsi_read_write(ms_device_t *device,
    uint32_t offset_sector, uint32_t num_sectors, mem_desc_h buffer,
    uint8_t flags, uint32_t *transferred, int_t direction);
static result_t unsafe_scsi_request_sense(ms_device_t *device,
    scsi_data_pkt_t *data);
static result_t unsafe_scsi_start_stop_unit(ms_device_t *device,
    int_t start, int_t eject);
#ifdef CONFIG_JUMASS_READ_GEOMETRY
static result_t scsi_part_size(uint8_t *bh, uint32_t capacity, uint32_t *hds, 
    uint32_t *secs, uint32_t *cyls);
#endif

#define SENSE_SKIP      1
#define SENSE_GET       0
static result_t perform_usb_io(ms_device_t *device, scsi_cmd_t *command,
    scsi_data_pkt_t *data, int_t skip_sense);

static result_t unsafe_scsi_do_cmd(ms_device_t *device, scsi_cmd_t *cmd,
    scsi_data_pkt_t *data, scsi_data_pkt_t *sense)
{
    result_t rc = UWE_OK;

    DBG_V(DMASS_SCSI, ("unsafe_scsi_do_cmd: Enter\n"));

    rc = perform_usb_io(device, cmd, data, 1);

    if ((rc) && (sense))
    {
	DBG_W(DMASS_SCSI, ("unsafe_scsi_do_cmd: Getting sense %d, %02X\n",
	    rc, cmd->cmd[0]));
	
	sense->bytes_transfered       = 0;
	sense->flags                  = 0;

	rc = unsafe_scsi_request_sense(device, sense);
    }

    DBG_V(DMASS_SCSI, ("unsafe_scsi_do_cmd: Ok %d\n", rc));
    
    return rc;
}

/* Handle device error, try restarting the device 
 * Parameters:
 * IN/OUT      device - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
static result_t unsafe_scsi_unit_attention(ms_device_t *device)
{
    uint32_t repeat;
    result_t rc = UWE_OK;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Unit attention %d\n", 
        device->vendor, device->lun));

    if (device->subclass == USBMSC_SUBCLASS_UFI)
    {
        /* UFI floppies seem to require start unit first */
        unsafe_scsi_start_stop_unit(device, 1,  0);
    }

    for (repeat = 0; repeat < UNIT_ATTENTION_REPEAT; repeat++)
    {
        rc = unsafe_scsi_test_unit_ready(device);
        if (!rc)
            break;

        /* If the error is irrecoverable or no media is 
         * inserted, exit immediately */
        if (rc == UWE_NXIO || rc == UWE_INVAL || rc == UWE_NODEV) 
            break;


        DBG_W(DMASS_SCSI, ("SCSI2: [%s] TEST UNIT READY failed(%d)\n", 
            device->vendor, rc));

        /* On first iteration give the device a chance to 
         * wake up on its own. Only on following iterations
         * try to wake it forecfuly */
        if (repeat)
            unsafe_scsi_start_stop_unit(device, 1,  0);

        jdelay_ms(30);
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished unit attention %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI2 SPC - TEST_UNIT_READY command (Check if ready for data IO)
 * Parameters:
 * IN/OUT      device - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_test_unit_ready(ms_device_t *device)
{
    scsi_cmd_t  command;
    uint8_t     CDB[MAX_CDB];
    result_t rc;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Test unit ready %d\n", 
        device->vendor, device->lun));

    command.direction   = DATA_OUT;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_6 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_TEST_UNIT_READY;
    CDB[1] = ((device->lun & 0x7) << 5);

    rc = perform_usb_io(device, &command, NULL, SENSE_GET);
    if (rc)
    {
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Test Unit Ready ERROR: %d\n",
            device->vendor, rc));
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished test unit ready %d\n",
        device->vendor, rc));

    /* If test_unit_ready succeeds a medium is present in drive */
    if (!rc && !device->flags.medium_present)
    {
        device->flags.medium_present = 1;
        device->flags.medium_changed = 1;
    }

    return rc;
}

/* Perform a SCSI2 SPC - REQUEST_SENSE command (Get current status)
 * Parameters:
 * IN/OUT       device  - SCSI Device handle
 * IN/OUT       data    - Descriptor of data packet for the sense data 
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_request_sense(ms_device_t *device, scsi_data_pkt_t *data)
{
    scsi_cmd_t command;
    uint8_t CDB[MAX_CDB];
    result_t rc;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Request sense\n", 
        device->vendor));

    command.direction   = DATA_IN;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_6 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_REQUEST_SENSE;
    CDB[1] = ((device->lun & 0x7) << 5);
    CDB[4] = (uint8_t)data->transfer_size;

    rc = perform_usb_io(device, &command, data, SENSE_SKIP);

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished request sense %d\n", 
        device->vendor, rc));

    return rc;
}

/* Get sense data and parse it to get device status 
 * Parameters:
 * IN/OUT      device  - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_get_sense_data(ms_device_t *device)
{
    scsi_data_pkt_t     data;
    uint8_t     sense_data[18];
    uint8_t     sense_key, ASC, ASCQ;
    result_t    rc;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Get sense data %d\n",
        device->vendor, device->lun));

    data.bytes_transfered       = 0;
    data.transfer_size          = sizeof(sense_data);
    MEM_DESC_SET(&data.buffer, sense_data, 0, NULL);
    data.flags                  = 0;
    j_memset(sense_data, 0, sizeof(sense_data));

    rc = unsafe_scsi_request_sense(device, &data);

    if ((rc && rc != UWE_BUSY)
        || data.bytes_transfered < MIN_SENSE_LEN ||
        ((sense_data[0] & 0x7f) != 0x70 &&
        (sense_data[0] & 0x7f) != 0x71))
    {
        if (!rc)
            rc = UWE_INVAL;

        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Get Sense Data error: %d\n",
            device->vendor, rc));

        return rc;
    }

    sense_key   = sense_data[2] & 0x0f;
    ASC         = sense_data[12];
    ASCQ        = sense_data[13];

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Sense Key: 0x%x ASC:0x%x ASCQ:0x%x\n",
        device->vendor, sense_key, ASC, ASCQ));

    switch (sense_key) 
    {
    case SENSE_NONE:
    case SENSE_RECOVERED_ERROR:
        rc = UWE_OK;
        break;

    case SENSE_NOT_READY:
        switch (ASC)
        {
        case ASC_LUN:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_NOT_READY : ASC_LUN: %d\n", 
                device->vendor, device->lun));
            if (0x02 == ASCQ) 
            {
                /* Initialization Required */
                unsafe_scsi_start_stop_unit(device, START, 0);
            }
            rc = UWE_BUSY;
            break;

        case ASC_MEDIUM_NOT_PRESENT:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_NOT_READY: "
                "ASC_MEDIUM_NOT_PRESENT\n",
                device->vendor));

            if (device->flags.medium_present)
                device->flags.medium_changed = 1;

            device->flags.medium_present = 0;
            device->medium_type         = SCSI_MEDIUM_UNKNOWN;
            device->sector_size         = 0;
            device->sector_count        = 0;
            rc = UWE_NODEV;
            break;

        default:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_NOT_READY: " 
                "Unhandled ASC:0x%x ASCQ:0x%x\n",
                device->vendor, ASC, ASCQ));

            rc = UWE_BUSY;
            break;
        }
        break;

    case SENSE_MEDIUM_ERROR:
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] SENSE_MEDIUM_ERROR\n", device->vendor));
        rc = UWE_INVAL;
        break;

    case SENSE_HARDWARE_ERROR:
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] SENSE_HARDWARE_ERROR\n", 
            device->vendor));
        rc = UWE_IO;
        break;

    case SENSE_ILLEGAL_REQUEST:
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_ILLEGAL_REQUEST\n", 
            device->vendor));
        rc = UWE_INVAL;
        break;

    case SENSE_UNIT_ATTENTION:
        switch( ASC ) 
        {
        case ASC_MEDIA_CHANGED:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_UNIT_ATTENTION: "
                "ASC_MEDIA_CHANGED\n", device->vendor));

            device->flags.medium_present        = 1;
            device->flags.medium_changed        = 1;
            device->medium_type                 = SCSI_MEDIUM_UNKNOWN;
            device->sector_size                 = 0;
            device->sector_count                = 0;
            rc = UWE_BUSY;
            break;

        case ASC_RESET:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_UNIT_ATTENTION: ASC_RESET\n",
                device->vendor));
            rc = UWE_NOENT;
            break;

        case ASC_MEDIUM_NOT_PRESENT:
            DBG_W(DMASS_SCSI, ("SCSI2: [%s] SENSE_UNIT_ATTENTION: "
                "MEDIUM NOT PRESENT\n", device->vendor));

            if (device->flags.medium_present)
                device->flags.medium_changed = 1;

            device->flags.medium_present        = 0;
            device->medium_type                 = SCSI_MEDIUM_UNKNOWN;
            device->sector_size                 = 0;
            device->sector_count                = 0;
            rc = UWE_NODEV;
            break;

        case ASC_COMMANDS_CLEARED :
        default:
            DBG_E(DMASS_SCSI, ("SCSI2: [%s] SENSE_UNIT_ATTENTION: Unhandled "
                "ASC:0x%x\n", device->vendor, ASC));
            rc = UWE_NOENT;
            break;
        }
        break;

    case SENSE_DATA_PROTECT :
        rc = UWE_PERM;
        break;

    default:
        rc = UWE_IO;
        break;
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished get sense data %d\n",
        device->vendor, rc));

    return rc;
}

static void remove_trailing_white(uint8_t *str, int_t len)
{
    int_t i = len - 1;
    while (i >= 0 && str[i] == ' ')
    {
        str[i] = 0;
        i--;
    }
}

/* Perform a SCSI2 SPC - INQUIRY command (Get device information)
 * Parameters:
 * IN/OUT      device  - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_inquiry(ms_device_t *device)
{
    scsi_cmd_t          command;
    uint8_t             CDB[MAX_CDB];

    scsi_data_pkt_t     data;
    uint8_t             data_block[MIN_INQUIRY_LEN];
    uint8_t             *dev_info;
    uint8_t perq; /* peripherial qualifier */

    result_t rc = UWE_OK;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Inquiry %d\n",
        device->vendor, device->lun));

    j_memset(data_block, 0, sizeof(data_block));

    if (umass_get_quirks(device->transport) & NO_INQUIRY)
    {
        DBG_V(DMASS_SCSI, ("SCSI2: [%s] Faking Inquiry command for lun %d\n",
            device->vendor, device->lun));

        data_block[1] = 0x80;
        data_block[2] = 0x02;
        data_block[3] = 0x02;
        data_block[4] = 0x1F;

        goto Handle_Command;
    }

    command.direction   = DATA_IN;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_6 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_INQUIRY;
    CDB[1] = ((device->lun & 0x7) << 5);
    CDB[4] = sizeof(data_block);

    data.bytes_transfered       = 0;
    data.transfer_size          = sizeof(data_block);
    MEM_DESC_SET(&data.buffer, data_block, 0, NULL);
    data.flags                  = 0;

    rc = perform_usb_io(device, &command, &data, SENSE_GET);
    if (rc) 
    {
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Inquiry ERROR: %s\n", 
	    device->vendor, uwe_str(rc)));
        goto Exit;
    } 

    if (data.bytes_transfered < MIN_INQUIRY_LEN)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Scsi Inquiry not enough data: "
	    "[%ld/%ld]\n", device->vendor, 
	    data.bytes_transfered, data.transfer_size));
	rc = UWE_INVAL;
        goto Exit;
    } 

#define PERQ_LUN_CONNECTED      0x0
#define PERQ_LUN_DISCONNECTED   0x1
#define PERQ_LUN_INVALID        0x3

    DBG_V(DMASS_SCSI ,("SCSI2: [%s] Inquiry Data[0] = %x(%x) Size %ld:\n",
        device->vendor, data_block[0], data_block[0] & SCSI_DEVICE_UNKNOWN,
        data.bytes_transfered));

    if (data_block[0] == 0x7F)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Invalid parameter in Inquiry, %x\n",
            device->vendor, data_block[0]));
        rc = UWE_INVAL;
        goto Exit;
    } 

Handle_Command:

    device->devtype = data_block[0] & SCSI_DEVICE_UNKNOWN;

    perq = (data_block[0] & 0xE0) >> 5;

    if (perq == PERQ_LUN_INVALID || 
        (device->devtype != SCSI_DEVICE_DIRECT_ACCESS &&
        device->devtype != SCSI_DEVICE_CDROM))
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Unsupported device type %d perq %d!\n",
            device->vendor, device->devtype, perq));
        rc = UWE_INVAL;
        goto Exit;
    }

    device->flags.removable = (data_block[1] & 0x80) ? 1 : 0;

    dev_info = &data_block[8]; /* Start of ID strings */

    /* ASCI Vendor id string */
    j_memcpy(&device->vendor, dev_info, VENDOR_ID_LEN); 
    device->vendor[VENDOR_ID_LEN] = 0;
    remove_trailing_white(device->vendor, VENDOR_ID_LEN);
    dev_info += VENDOR_ID_LEN;

    /* ASCI Product id string */
    j_memcpy(&device->product, dev_info, PRODUCT_ID_LEN);
    device->product[PRODUCT_ID_LEN] = 0;
    remove_trailing_white(device->product, PRODUCT_ID_LEN);
    dev_info += PRODUCT_ID_LEN;

    /* Four ASCI hex digits describing product release */
    device->release =
        (dev_info[0] - '0') << 12 |
        (dev_info[1] - '0') << 8 |
        (dev_info[2] - '0') << 4 |
        (dev_info[3] - '0');

    DBG_I(DMASS_SCSI, ("SCSI2: Device properties: [%s] from [%s] "
        "release %x type %x %s\n", device->product, device->vendor, 
        device->release, device->devtype,
        device->flags.removable ? "removable" : ""));

Exit:

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished scsi inquiry %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI2 SPC - SEND_DIAGNOSTIC command (not supported)
 * Parameters:
 * IN/OUT      device  - SCSI Device handle
 * Return Value:
 * Always -1 */
result_t unsafe_scsi_send_diagnostic(ms_device_t *device)
{
    DBG_E(DMASS_SCSI, ("SCSI2: [%s] Send diagnostic is not supported !\n",
        device->vendor));
    return UWE_NOTSUP;
}
#define MASS_BLOCK_SIZE 128*32

result_t unsafe_scsi_read_partsize(ms_device_t *device)
{
    uint32_t temp_cyl, cylinders = 0;
    uint32_t heads = 0, sectors = 0;
    uint32_t size = device->sector_count;

        heads = 64;
        sectors = 32;
        temp_cyl = size / (heads * sectors);

        if (temp_cyl > 65534) 
        {
            heads = 255;
            sectors = 63;
        }
        cylinders = size / (heads * sectors);
    device->heads = (uint8_t)heads;
    device->sectors = (uint8_t)sectors;
    device->cylinders = cylinders;
    
    return UWE_OK;
}

/* Perform a SCSI2 SPC - READ_CAPACITY command (get media size)
 * Parameters:
 * IN/OUT      device  - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_read_capacity(ms_device_t *device)
{
    scsi_cmd_t  command;
    uint8_t     CDB[MAX_CDB];

    scsi_data_pkt_t data;
    uint8_t     data_block[8];
    uint32_t    size_db = sizeof(data_block);

    result_t rc = UWE_OK; 

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Read capacity %d\n",
        device->vendor, device->lun));

    command.direction   = DATA_IN;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_10 : UFI_CDB; 

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_READ_CAPACITY;
    CDB[1] = ((device->lun & 0x7) << 5);

    j_memset(data_block, 0, size_db);
    data.bytes_transfered       = 0;
    data.transfer_size          = size_db;
    MEM_DESC_SET(&data.buffer, data_block, 0, NULL);
    data.flags                  = 0;

    rc = perform_usb_io(device, &command, &data, SENSE_GET);

    if (rc || (data.transfer_size != data.bytes_transfered))
    {
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Read Capacity ERROR: %d\n",
            device->vendor, rc));
        rc = UWE_IO;
    } 
    else 
    {
        /* The value received in position 0 is the last LBA index. This
         * number is zero based, therefor to get the sector count we must
         * add 1 to the last LBA index */
        device->sector_count    = be32toh_t(&data_block[0]) + 1;
        device->sector_size     = be32toh_t(&data_block[4]); 

        DBG_I(DMASS_SCSI, ("SCSI2: [%s] Disk size %ld sectors of %ld bytes "
            "each\n", device->vendor, device->sector_count, 
            device->sector_size));
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished read capacity %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI2 SPC - MODE_SENSE_10 command (get device type)
 * Parameters:
 * IN/OUT       device  - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_mode_sense_10(ms_device_t *device)
{
    scsi_data_pkt_t     data;
    scsi_cmd_t          command;
    uint8_t             CDB[MAX_CDB];
    uint8_t             data_block[MAX_SENSE_LEN];
    uint16_t            header_size = sizeof(data_block);

    result_t rc = UWE_OK;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Mode sense 10 %d\n",
        device->vendor, device->lun));

    if (device->devtype != SCSI_DEVICE_CDROM &&
        device->devtype != SCSI_DEVICE_DIRECT_ACCESS)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Mode sense is supported for CD/HD "
            "only.\n", device->vendor));
        return UWE_INVAL;
    }

    command.direction   = DATA_IN;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_10 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_MODE_SENSE10;
    CDB[1] = ((device->lun & 0x7) << 5);
    CDB[2] = 0x3f;   /* Get all page codes*/

    switch (device->devtype) 
    {
    case SCSI_DEVICE_DIRECT_ACCESS:
        if (device->subclass == USBMSC_SUBCLASS_UFI)
            CDB[2] = MODE_PAGE_FLEXIBLE_DISK;
        break;

    case SCSI_DEVICE_CDROM:
        CDB[2]  = MODE_PAGE_CDROM;
        break;

    default:
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Scsi Mode Sense 10: "
            "Unknown DeviceType: 0x%x\n", device->vendor, device->devtype));
        break;
    }

    CDB[7] = (header_size & 0xFF00) >> 8; /* MSB */
    CDB[8] =  header_size & 0x00FF;       /* LSB */

    j_memset(data_block, 0, sizeof(data_block));

    /* Note: some devices fail with only 8 byte header request length, 
     * but all should recover with extra buffer space. */
    data.bytes_transfered       = 0;
    data.transfer_size          = header_size;
    MEM_DESC_SET(&data.buffer, data_block, 0, NULL);
    data.flags                  = 0;

    rc = perform_usb_io(device, &command, &data, SENSE_GET);

    if (rc)
    { 
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Mode Sense ERROR:%d\n",
            device->vendor, rc));
    } 
    else if (data.bytes_transfered < SCSI_MODE_SENSE10_MIN_RESPONSE) 
    { 
        DBG_W(DMASS_SCSI,
            ("SCSI2: mode sense 10 returned no data - using defaults\n"));
        device->medium_type             = 0;
        device->flags.write_protected   = 0;
    }
    else 
    {
        /* look at the Header */
        DBG_I(DMASS_SCSI, ("SCSI2: [%s] Medium Type:0x%x\n",
            device->vendor, data_block[1]));
        device->medium_type = data_block[1];

        /* bit7 is WP bit */
        DBG_I(DMASS_SCSI, ("SCSI2: [%s] Device Specific:0x%x\n",
            device->vendor, data_block[2]));

        device->flags.write_protected = (data_block[2] & 0x80) ? 1 : 0;
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished mode sense 10 %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI1 SPC - MODE_SENSE_6 command (get device type)
 * Parameters:
 * IN/OUT       device  - SCSI Device handle
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_mode_sense_6(ms_device_t *device)
{
    scsi_data_pkt_t     data;
    scsi_cmd_t          command;
    uint8_t             CDB[MAX_CDB];
    uint8_t             data_block[MAX_SENSE_LEN];
    uint16_t            header_size = sizeof(data_block); 
    result_t rc = UWE_OK;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Mode sense 6 %d\n",
        device->vendor, device->lun));

    if (device->devtype != SCSI_DEVICE_CDROM &&
        device->devtype != SCSI_DEVICE_DIRECT_ACCESS)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Mode sense is supported for CD/HD "
            "only.\n", device->vendor));
        return UWE_INVAL;
    }

    command.direction   = DATA_IN;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_6 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_MODE_SENSE6;
    CDB[1] = ((device->lun & 0x7) << 5);
    CDB[2] = 0x3f;

    switch (device->devtype)
    {
    case SCSI_DEVICE_DIRECT_ACCESS:
        if (device->subclass == USBMSC_SUBCLASS_UFI) 
            CDB[2] = MODE_PAGE_FLEXIBLE_DISK;
        break;
    case SCSI_DEVICE_CDROM:
        CDB[2] = MODE_PAGE_CDROM;
        break;
    default:
        break;
    }

    CDB[4] = MIN(header_size, MAX_CMD_DATA_LEN); 

    j_memset(data_block, 0, sizeof(data_block));

    data.bytes_transfered       = 0;
    data.transfer_size          = header_size;
    MEM_DESC_SET(&data.buffer, data_block, 0, NULL);
    data.flags                  = 0;

    rc = perform_usb_io(device, &command, &data, SENSE_GET);

    if (rc)
    {
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Mode Sense 6: device "
            "failed command %d\n", device->vendor, rc));
    }
    else if (data.bytes_transfered < SCSI_MODE_SENSE6_MIN_RESPONSE)
    {
        DBG_W(DMASS_SCSI,
            ("SCSI2: mode sense 6 returned no data - using defaults\n"));
        device->medium_type             = 0;
        device->flags.write_protected   = 0;
    }   
    else 
    {
        DBG_I(DMASS_SCSI, ("SCSI2: [%s] Scsi Mode Sense 6: medium type=0x%x\n",
            device->vendor, data_block[2]));

        device->medium_type             = data_block[1];
        device->flags.write_protected   = (data_block[2] & 0x80) ? 1 : 0;
    }

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished mode sense 6 %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI2 SPC - START_STOP command (restart/stop device)
 * Parameters:
 * IN/OUT       device  - SCSI Device handle
 * IN           start   - Boolean (True - Start the unit, False - Stop it)
 * IN           eject   - Boolean (True - Try to eject the unit)
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_start_stop_unit(ms_device_t *device, int_t start,
    int_t eject)
{
    scsi_cmd_t  command;
    uint8_t     CDB[MAX_CDB];

    result_t rc = UWE_OK;

    DBG_I(DMASS_SCSI, ("SCSI2: [%s] Start Stop %d\n", device->vendor,
        device->lun));

    command.direction   = DATA_OUT;
    command.timeout     = SCSI_COMMAND_TIMEOUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_6 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = SCSI_START_STOP;
    CDB[1] = ((device->lun & 0x7) << 5);
    CDB[4] = (eject & 0x1) << 1;
    CDB[4] |= start & 0x1;

    rc = perform_usb_io(device, &command, NULL, SENSE_GET);
    if (rc )
    {
        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Start Stop Unit ERROR:%d\n",
            device->vendor, rc));
    }

    DBG_V(DMASS_SCSI, ("SCSI2: [%s] Finished start stop unit %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform a SCSI2 SBC - WRITE10 command (transfer data)
 * Parameters:
 * IN   device  - Device to perform transfer to 
 * IN   offset_sector - Sector to start from
 * IN   num_sectors - Number of sectors to transfer
 * IN   *buffer - Buffer of data to transfer
 * IN   flags   - Transfer specific flags
 * OUT  *transferred - Number of sectors transferred
 * IN   direction - Direction to transfer
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
result_t unsafe_scsi_read_write(ms_device_t *device, uint32_t offset_sector,
    uint32_t num_sectors, mem_desc_h buffer, uint8_t flags, 
    uint32_t *transferred, int_t direction)
{
    scsi_cmd_t          command;
    uint8_t             CDB[MAX_CDB];
    scsi_data_pkt_t     data;
    uint32_t            bytes;
    uint8_t             retries = 0;
    result_t rc = UWE_OK;

    DBG_V(DMASS_SCSI, ("SCSI2: [%s] Transfer from %ld, %ld sector(s). "
        "Direction: %d\n", 
        (device != NULL ? (char *)device->vendor : "NO DEVICE"),
        offset_sector, num_sectors, direction));

    if (!device || !device->sector_size || !buffer || !transferred)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Bad parameters in transfer command:\n"
            "   Device     : %p\n"
            "   Sector size: %ld\n"
            "   Buffer     : %p\n"
            "   Buffer size: %ld\n",
            device->vendor, 
            device, (device ? device->sector_size : 0),
            buffer, (transferred ? *transferred : 0)));

        return UWE_INVAL;
    }

    if (offset_sector + num_sectors > device->sector_count)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] Trying to %s beyound disk size.\n", 
            device->vendor, direction == DATA_IN ? "read" : "write"));
        return UWE_INVAL;
    }

    if (device->flags.pending_removal)
    {
        DBG_W(DMASS_SCSI, ("SCSI2: Transfer command, while pending removal\n"));
        return UWE_STATE;
    }

    if (!*transferred || !num_sectors)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] ScsiReadWrite: invalid transfer "
            "size:%lu, %lu\n", device->vendor, *transferred, num_sectors));
        return UWE_INVAL;
    }

    bytes = num_sectors * device->sector_size;

    /* Check that the buffer is big enough for requested info */
    if (*transferred < bytes)
    {
        DBG_E(DMASS_SCSI, ("SCSI2: [%s] ScsiReadWrite: buffer too small "
            "(%lu < %lu)\n", device->vendor, *transferred, bytes));
        return UWE_NOMEM;
    }

    command.direction   = direction ? DATA_IN : DATA_OUT;
    command.lun         = device->lun;
    command.cmd         = CDB;
    command.timeout     =  
        (direction ? SCSI_READ_SECTOR_TIMEOUT : SCSI_WRITE_SECTOR_TIMEOUT);
    command.size        = device->subclass == USBMSC_SUBCLASS_SCSI ? 
        SCSI_CDB_10 : UFI_CDB;

    j_memset(CDB, 0, sizeof(CDB));
    CDB[0] = direction ? SCSI_READ10 : SCSI_WRITE10;
    CDB[1] = ((device->lun & 0x7) << 5);

    /* Logical Block Address */
    htobe32_t(&CDB[2], offset_sector);

    /* TransferLength (in sectors) */
    htobe16_t(&CDB[7], (uint16_t)num_sectors);

    data.bytes_transfered       = 0;
    data.transfer_size          = bytes;
    MEM_DESC_COPY(&data.buffer, buffer);
    data.flags                  = flags;

    DBG_V(DMASS_SCSI, ("SCSI2: [%s] Scsi %s - LBA:%ld Num:%ld TimeOut:%ld\n",
        device->vendor, direction ? "Read" : "Write", offset_sector,
        num_sectors, command.timeout));

    *transferred = 0;

    do 
    {
        rc = perform_usb_io(device, &command, &data, SENSE_GET);
        if (!rc)
        {
            DBG_V(DMASS_SCSI, ("SCSI2: [%s] IO finished %ld bytes\n",
                (device != NULL ? (char *)device->vendor : "NO DEVICE"),
                data.bytes_transfered));

            *transferred = data.bytes_transfered;
            break;
        }

        DBG_W(DMASS_SCSI, ("SCSI2: [%s] Scsi Read Write Sense error:%d\n",
            device->vendor, rc));

        /* Cannot pass cmds to device, recovery impossible */
        if (rc == UWE_NXIO)
            break;

        rc = unsafe_scsi_unit_attention(device);
        if (rc) 
            break;

    } while (++retries < 3);

    DBG_X(DMASS_SCSI, ("SCSI2: [%s] Finished transfer command %d\n",
        device->vendor, rc));

    return rc;
}

/* Perform transfer via lower level layers.
 * Parameters:
 * IN   device  - Device to transfer to
 * IN   command - SCSI command to perfrom
 * IN/OUT *data - Data packet descriptor
 * IN   skip_sense - Do not request sense at completion
 * Return Value:
 * 0 on success or one of the error.h error codes for failure */
static result_t perform_usb_io(ms_device_t *device, scsi_cmd_t *command,
    scsi_data_pkt_t *data, int_t skip_sense)
{
    result_t rc = UWE_OK;
    int_t retry;
    uint32_t dummy;

    if (device->flags.pending_removal)
    {
        DBG_W(DMASS_SCSI, ("SCSI: Got command while pending removal %s\n",
            device->vendor));
        return UWE_NXIO;
    }

    DBG_V(DMASS_SCSI, ("SCSI2: [%s] IO Cmd[%ld:%d] Data[%p:%ld]\n",
        device->vendor, command->size, command->direction & DATA_IN,
        data ? data->buffer.vaddr : NULL,
        data ? data->transfer_size : 0));

    retry = WIRE_FAILURE_RETRIES;
    do
    {
        /* Give the controllers a few msec to sync */
        if (rc == UWE_NXIO)
            jdelay_ms(10);

        rc = jms_transfer(device->transport, command->lun, command->cmd, 
            command->size, command->direction & DATA_IN, command->timeout,
            data ? &(data->buffer) : NULL, 
            data ? data->transfer_size : 0, 
            data ? data->flags : 0,
            data ? &data->bytes_transfered : &dummy);
    } 
    while (rc == UWE_NXIO && retry--);

    DBG_V(DMASS_SCSI, ("SCSI2: [%s] IO Result %d\n", 
        device->vendor, rc));

    /* If this is a mass storage error */
    if (rc == UWE_IO && !skip_sense)
    {
        rc = unsafe_scsi_get_sense_data(device);
    }
    /* CBI reports we need to get status with get_sense */
    else if (rc == UWE_BUSY && !skip_sense)
    {
        retry = CBI_GET_STATUS_RETRIES;
        do
        {
            rc = unsafe_scsi_get_sense_data(device);
            if (rc == UWE_BUSY)
                jdelay_ms(1);
        } 
        while (rc == UWE_BUSY && retry--);
    }

    return rc;
}

result_t scsi_do_cmd(ms_device_t *device, scsi_cmd_t *cmd,
    scsi_data_pkt_t *data, scsi_data_pkt_t *sense)
{
    result_t rc = UWE_OK;

    device_lock(device->devmgr);
    
    rc = unsafe_scsi_do_cmd(device, cmd, data, sense);
    
    device_unlock(device->devmgr);
    return rc;
}

/* "Safe" wrappers for scsi commands. 
 * These assure no concurrent access is made
 * to a single mass storage device */
result_t scsi_get_sense_data(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_get_sense_data(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_inquiry(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_inquiry(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_mode_sense_10(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_mode_sense_10(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_mode_sense_6(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_mode_sense_6(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_read_capacity(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_read_capacity(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_read_partsize(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_read_partsize(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_read_write(ms_device_t *device, uint32_t offset_sector,
    uint32_t num_sectors, mem_desc_h buffer, uint8_t flags, 
    uint32_t *transferred, int_t direction)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_read_write(device, offset_sector, num_sectors,
        buffer, flags, transferred, direction);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_request_sense(ms_device_t *device,
    scsi_data_pkt_t *data)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_request_sense(device, data);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_send_diagnostic(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_send_diagnostic(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_start_stop_unit(ms_device_t *device, int_t start, int_t eject)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_start_stop_unit(device, start, eject);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_test_unit_ready(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_test_unit_ready(device);
    device_unlock(device->devmgr);
    return rc;
}

result_t scsi_unit_attention(ms_device_t *device)
{
    result_t rc;
    device_lock(device->devmgr);
    rc = unsafe_scsi_unit_attention(device);
    device_unlock(device->devmgr);
    return rc;
}

#define MSDOS_MBR_FIRST  0x55
#define MSDOS_MBR_SECOND 0xAA
#define MSDOS_MBR_OFFSET 510
#define FAT_OFFSET 0x1BE
#define CYL_MASK 0xc0
#define SECTOR_MASK 0x3f 

#ifdef CONFIG_JUMASS_READ_GEOMETRY
static result_t scsi_part_size(uint8_t *bh, uint32_t capacity, uint32_t *hds, 
    uint32_t *secs, uint32_t *cyls)
{
    ms_partition_t *p, *largest = NULL;
    int_t i, largest_cyl;
    int_t cyl, ext_cyl, end_head, end_cyl, end_sector;
    uint32_t logical_end, physical_end, ext_physical_end;
    result_t rc = UWE_INVAL;

    if (bh[MSDOS_MBR_OFFSET + 0] == MSDOS_MBR_FIRST &&
        bh[MSDOS_MBR_OFFSET + 1] == MSDOS_MBR_SECOND)
    {
        for (largest_cyl = -1, p = (ms_partition_t *)
            ((void *)(FAT_OFFSET + bh)), i = 0; i < 4; ++i, ++p) 
        {
            if (!p->sys_ind)
                continue;

            DBG_V(DMASS_SCSI, ("scsi_part_size : partition %d has system \n"
                ,i));
            cyl = p->cyl + ((p->sector & CYL_MASK) << 2);
            if (cyl > largest_cyl) 
            {
                largest_cyl = cyl;
                largest = p;
            }
        }
    }

    if (largest) 
    {
        end_cyl = largest->end_cyl + ((largest->end_sector & CYL_MASK) << 2);
        end_head = largest->end_head;
        end_sector = largest->end_sector & SECTOR_MASK;

        if (end_head + 1 == 0 || end_sector == 0)
            goto Exit;

        DBG_V(DMASS_SCSI,("scsi_part_size : end at h = %d, c = %d, s = %d\n",
            end_head, end_cyl, end_sector));

        physical_end = end_cyl * (end_head + 1) * end_sector +
            end_head * end_sector + end_sector;

        /* This is the actual _sector_ number at the end */
        logical_end = largest->start_sect + largest->nr_sects;
        DBG_V(DMASS_SCSI,("scsi_part_size : largest start = %u, "
            "num_sect = %u\n", largest->start_sect, largest->nr_sects)) ;

        /* This is for >1023 cylinders */
        ext_cyl = (logical_end - (end_head * end_sector + end_sector))
            / (end_head + 1) / end_sector;
        ext_physical_end = ext_cyl * (end_head + 1) * end_sector +
            end_head * end_sector + end_sector;


        DBG_V(DMASS_SCSI,(" scsi_part_size: logical_end=%u physical_end=%u "
            "ext_physical_end=%u ext_cyl=%u\n", logical_end, physical_end,
            ext_physical_end, ext_cyl));

        if ((logical_end == physical_end) ||
            (end_cyl == 1023 && ext_physical_end == logical_end)) 
        {
            *secs = end_sector;
            *hds = end_head + 1;
            *cyls = capacity / ((end_head + 1) * end_sector);
            rc = UWE_OK;
            goto Exit;
        }
        DBG_E(DMASS_SCSI,("scsi_part_size : logical (%u) != physical (%u)\n",
            logical_end, physical_end));
    }

Exit:
    return rc;
}
#endif

#define MAX_CYLINDERS 1024L
#define MAX_SECTORS 62L

