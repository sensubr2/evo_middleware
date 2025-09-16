/*! \file conmgr.h
 *  \brief Functions for initalizing reading hotplug events
 */
#ifndef _CON_MGR_H
/*! \internal */
#define _CON_MGR_H 1

/*! \brief Limit on number of bytes used by string buffer for device paths */
#define CONMGR_MAX_PATH         64
#define CONMGR_MAX_USB_STR      127
#define CONMGR_FIFO_MSG_LEN     512

/*! \brief Default FIFO path */
#define CONMGR_FIFO_PATH "/fifo/hotplug"

/*! \brief Number of cold plug devices scanned */
#define CONMGR_MAX_COLDPLUG_DEVICES 3
#define CONMGR_USB_ID_UNAVAILABLE   0x10000

/*! \brief Device addition/removal event enumeration, self explanatory */
typedef enum {
     eCONMGR_DEV_ADD,
     eCONMGR_DEV_REMOVE,
     eCONMGR_DEV_ERROR
} CONMGR_EVENT;

/*! \brief Error status for various functions */
typedef enum {
     eCONMGR_OK = 0,            /*!< Success */
     eCONMGR_ERROR = 1,         /*!< Error, specific reason unknown */
     eCONMGR_CREATE_FIFO = 2,   /*!< Creation of FIFO failed */
     eCONMGR_READ_FIFO = 3,     /*!< Read FIFO failed */
     eCONMGR_FILE_NONFIFO = 4,  /*!< Existing file with the same path is non-fifo */
     eCONMGR_BAD_PARAM = 5,     /*!< Invalid parameter value */
     eCONMGR_MESSAGE_ERROR = 6, /*!< Bad Message received */
     eCONMGR_NOMEM = 7          /*!< Out of mem */
} CONMGR_STATUS;

/*! \brief Device descriptor bit field semantics */
typedef enum {
     CONMGR_DEV_REMOVABLE     = 0x0001, /*!< Drive uses removable media */
     CONMGR_DEV_MEDIA_HDD     = 0x0002, /*!< Drive is a hard-disk drive */
     CONMGR_DEV_MEDIA_FLASH   = 0x0004, /*!< Drive uses flash media     */
     CONMGR_DEV_MEDIA_OPTICAL = 0x0008,  /*!< Drive uses optical media   */
     CONMGR_DEV_LINK_USB      = 0x0010, /*!< Drive uses 'external' device USB link with host  */
     CONMGR_DEV_LINK_ESATA    = 0x0020, /*!< Drive uses 'external' device ESATA link with host  */
     CONMGR_DEV_INTERNAL      = 0x8000  /*!< Drive is internal to the host  */
} CONMGR_DEV_DESC_FLAGS;

/*! \brief Connection message Extra info type */
typedef enum {
     CONMGR_EXINFO_USB_DEV,
     /* CONMGR_EXINFO_ATA - or something else later */
} CONMGR_EXINFO_TYPE;

/*! \brief Connection message Extra info for devices */
typedef struct {
    CONMGR_EXINFO_TYPE type; /*!< extra info type */
    union device_extra {
       struct {
          unsigned int vendorId;    /*!< USB Vendor ID */
          unsigned int productId; /*!< Product ID */
	  char * productName;     /*!< Product name, string */
          char * manufacturer;    /*!< Manufacturer Name */
          char * serialNumber;    /*!< Serialnumber */
       } usb_dev;
    } info;
} CONMGR_ExtraInfo;

/*! \brief Connection manager message */
typedef struct t_CONMGR_Message {
     CONMGR_EVENT event;   /*!< Plug/Unplug event */
     /*@dependent@*/char *sysfs_dev;      /*!< Sysfs path (direct from kernel) */
     /*@dependent@*/char *device_name;    /*!< Device node path */
     /*@dependent@*/char *usb_port;       /*!< "bus-port.port.port" */
     int   dev_desc;       /*!< Device Descriptor */
     int   sect_size;      /*!< Sector size in bytes */
     int   num_sect_hi;    /*!< Number of sectors (higher 32 bits) */
     int   num_sect_lo;    /*!< Number of sectors (lower 32 bits) */
     int   extra_len;      /*!< Length (in bytes) of extra information (parameter bucket) */
     /*@dependent@*/ /*@null@*/ CONMGR_ExtraInfo* extra_info;      /*!< Extra information (a.k.a parameter bucket) */
} CONMGR_Message;

/*! \brief Initialize Connection Manager 
 *  \param path Path to fifo to use for receiving messages
 *  \returns Error if any.
 */
CONMGR_STATUS    CONMGR_Init      (char *path);

/*! \brief Wait for and read an event messaeg
 *  The message structure is allocated and returned. It should be freed
 *  after use. This function blocks on reading the fifo.
 *
 *  \param msg reference to pointer to CONMGR_Message structure. 
 *  \returns Error if any.
 */
CONMGR_STATUS    CONMGR_ReadEvent (/*@special@*/ CONMGR_Message **msg) /*@defines *msg@*/;

/*! \brief Free the new message allocated by CONMGR_ReadEvent
 * 
 *  \param msg Reference to CONMGR_Message structure whose memory is to be released.
 */
void             CONMGR_FreeEvent (/*@special@*/ CONMGR_Message *msg) /*@releases msg@*/;

/*! \brief Forget the fifo path and abort a running event wait.
 */
void 		 CONMGR_Close 	  (void);

#endif
