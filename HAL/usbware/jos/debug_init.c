/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#include "jos_internal.h"

enum DEBUG_LEVELS debug_bank[DLAST];

void debug_init(void)
{
    DBG_SET_GLOBAL_LEVEL(DL_ALL);
    {
        DBG_SET_LEVEL(DPORT,            DL_ALL);
        {
            DBG_SET_LEVEL(DPORT_INIT,           DL_ERROR);
            DBG_SET_LEVEL(DPORT_SYNC,           DL_ERROR);
            DBG_SET_LEVEL(DPORT_BUS,            DL_ERROR);
            DBG_SET_LEVEL(DPORT_MEM,            DL_ERROR);
            DBG_SET_LEVEL(DPORT_PCI,            DL_ERROR);
            DBG_SET_LEVEL(DPORT_UTIL,           DL_ERROR);
            DBG_SET_LEVEL(DPORT_ENTRY,          DL_ERROR);
            DBG_SET_LEVEL(DPORT_IRQ,            DL_ERROR);
            DBG_SET_LEVEL(DPORT_HAL,            DL_ERROR);
        }
        
        DBG_SET_LEVEL(DPORT_APP,        DL_ALL);
        {
            DBG_SET_LEVEL(DPORT_BLOCK,          DL_ERROR);
            DBG_SET_LEVEL(DPORT_SERIAL,         DL_ERROR);
            DBG_SET_LEVEL(DPORT_NET,            DL_ALL);
            DBG_SET_LEVEL(DPORT_PRINTER,        DL_ERROR);
            DBG_SET_LEVEL(DPORT_ECM,            DL_ERROR);
            DBG_SET_LEVEL(DPORT_ACM,            DL_ERROR);
        }

        DBG_SET_LEVEL(DUTIL,            DL_ALL);
        {
            DBG_SET_LEVEL(DUTIL_XFRAG,          DL_ERROR);
            DBG_SET_LEVEL(DUTIL_DEVMON,         DL_ERROR);
            DBG_SET_LEVEL(DUTIL_XML,            DL_ERROR);
        }
        
        DBG_SET_LEVEL(DJOS,             DL_ALL);
        {
            DBG_SET_LEVEL(DJOS_DRIVER,          DL_ERROR);
            DBG_SET_LEVEL(DJOS_DEVICE,          DL_ERROR);
            DBG_SET_LEVEL(DJOS_INIT,            DL_ERROR);
            DBG_SET_LEVEL(DJOS_MEM,             DL_ERROR);
            DBG_SET_LEVEL(DJOS_SYNC,            DL_ERROR);
            DBG_SET_LEVEL(DJOS_GENERAL,         DL_ERROR);
        }

#ifdef CONFIG_JSLAVE
        DBG_SET_LEVEL(DSLAVE,           DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_FD,            DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_DCD,           DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_CORE,          DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_LOOP,          DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_SERIAL,        DL_ERROR);
        }
#endif
#ifdef CONFIG_FD_MASS   
        DBG_SET_LEVEL(DSLAVE_MS,        DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_MS_USB,        DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_MS_SCSI,       DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_MS_API,        DL_ERROR);
        }
#endif
#ifdef CONFIG_FD_CDC
        DBG_SET_LEVEL(DSLAVE_CDC_ALL,  DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_CDC,           DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_CDC_ACM,       DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_CDC_RNDIS,     DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_CDC_ECM,       DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_CDC_OBEX,      DL_ERROR);
        }
#endif
#ifdef CONFIG_FD_SICD
        DBG_SET_LEVEL(DSLAVE_SICD_ALL,  DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_SICD,          DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_SICD_API,      DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_MTP_API,       DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_DPS_API,       DL_ERROR);
        }
#endif
#ifdef CONFIG_FD_HID
        DBG_SET_LEVEL(DSLAVE_HID,       DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_HID_LIB,       DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_HID_KBD,       DL_ERROR);
        }
#endif
        
#ifdef CONFIG_FD_TEST
        DBG_SET_LEVEL(DSLAVE_TEST,      DL_INFO);
#endif

#ifdef CONFIG_FD_VIDEO
        DBG_SET_LEVEL(DSLAVE_VIDEO,     DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_VIDEO_FD,   DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_VIDEO_DESC, DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_VIDEO_API, DL_ERROR);
        }
#endif

#ifdef CONFIG_FD_DFU
        DBG_SET_LEVEL(DSLAVE_DFU,     DL_ALL);
        {
            DBG_SET_LEVEL(DSLAVE_DFU_FD,   DL_ERROR);
            DBG_SET_LEVEL(DSLAVE_DFU_API,  DL_ERROR);
        }
#endif

#ifdef CONFIG_JHOST     
        DBG_SET_LEVEL(DHOST,            DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_EXPLORE,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_SUBR,           DL_ERROR);
            DBG_SET_LEVEL(DHOST_USBDI,          DL_ERROR);
            DBG_SET_LEVEL(DHOST_MEM,            DL_ERROR);
            DBG_SET_LEVEL(DHOST_USB,            DL_ERROR);
            DBG_SET_LEVEL(DHOST_TRANSFER,       DL_ERROR);
            DBG_SET_LEVEL(DHOST_ROOT,           DL_ERROR);
            DBG_SET_LEVEL(DHOST_POWER,          DL_ERROR);
        }

        DBG_SET_LEVEL(DHCD,             DL_ALL);
        {
            DBG_SET_LEVEL(DHCD_INIT,            DL_ERROR);
            DBG_SET_LEVEL(DHCD_ABORT,           DL_ERROR);
            DBG_SET_LEVEL(DHCD_POWER,           DL_ERROR);
            DBG_SET_LEVEL(DHCD_INTR,            DL_ERROR);
            DBG_SET_LEVEL(DHCD_TRANSFER,        DL_ERROR);
            DBG_SET_LEVEL(DHCD_HUB,             DL_ERROR);
        }

        DBG_SET_LEVEL(DHUB,             DL_ALL);
        {
            DBG_SET_LEVEL(DHUB_ATTACH,          DL_ERROR);
            DBG_SET_LEVEL(DHUB_EXPLORE,         DL_ERROR);
            DBG_SET_LEVEL(DHUB_POWER,           DL_ERROR);
        }

        DBG_SET_LEVEL(DCOMPOSITE,       DL_ALL);
        {
            DBG_SET_LEVEL(DCOMPOSITE_ATTACH,    DL_ERROR);
            DBG_SET_LEVEL(DCOMPOSITE_DETACH,    DL_ERROR);
            DBG_SET_LEVEL(DCOMPOSITE_POWER,     DL_ERROR);
        }
#endif
#ifdef CONFIG_JUMASS    
        {
        DBG_SET_LEVEL(DMASS,            DL_ALL);
            DBG_SET_LEVEL(DMASS_SCSI,           DL_ERROR);
            DBG_SET_LEVEL(DMASS_DEVICE,         DL_ERROR);
            DBG_SET_LEVEL(DMASS_UMASS,          DL_ERROR);
            DBG_SET_LEVEL(DMASS_DISK,           DL_ERROR);
            DBG_SET_LEVEL(DMASS_ASYNC,          DL_ERROR);
            DBG_SET_LEVEL(DMASS_POWER,          DL_ERROR);
        }
#endif
	
#ifdef CONFIG_HID_TEST
	{
	    DBG_SET_LEVEL(DHOST_HID_TEST,   DL_ALL);
	    DBG_SET_LEVEL(DHID_MOUSE,		DL_ERROR);
	    DBG_SET_LEVEL(DHID_KEYBOARD,	DL_ERROR);
	    DBG_SET_LEVEL(DHID_JOYSTICK,	DL_ERROR);
	}
#endif

#if defined(CONFIG_TEST) || defined(CONFIG_EM_FS_TEST) || \
    defined(CONFIG_USB_TESTING)
        DBG_SET_LEVEL(DTESTS,           DL_INFO);
            DBG_SET_LEVEL(DTEST_PARAM,          DL_ERROR);
#endif
#ifdef CONFIG_EM_FS
        DBG_SET_LEVEL(DFS,              DL_ERROR);
#endif
#ifdef CONFIG_JHOST_HID 
        DBG_SET_LEVEL(DHOST_HID,                DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_HID_LIB,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_HID_KBD,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_HID_GENERAL,    DL_ERROR);
            DBG_SET_LEVEL(DHOST_HID_POWER,      DL_ERROR);
# ifdef CONFIG_JHOST_HID_DEVMGR 
            DBG_SET_LEVEL(DHID_DEVMGR,          DL_ERROR);
# endif
        }
#endif
#ifdef CONFIG_JHOST_CDC 
        DBG_SET_LEVEL(DHOST_CDC,                DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_CDC_GENERAL,    DL_ERROR);
            DBG_SET_LEVEL(DHOST_CDC_UTILS,      DL_ERROR);
            DBG_SET_LEVEL(DHOST_CDC_ECM,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_CDC_ACM,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_CDC_OBEX,       DL_ERROR);
            DBG_SET_LEVEL(DHOST_CDC_QMI,        DL_ALL);
        }
#endif
#ifdef CONFIG_JHOST_SERIAL
        DBG_SET_LEVEL(DHOST_SERIAL, DL_ERROR);
#endif
#ifdef CONFIG_USB_TESTING
        DBG_SET_LEVEL(DJTEST, DL_ALL);
        {
            DBG_SET_LEVEL(DJTEST_USBD, DL_ALL);
            DBG_SET_LEVEL(DJTEST_TESTS, DL_ALL);
            DBG_SET_LEVEL(DJTEST_HARNESS, DL_ALL);
        }
#endif

#ifdef CONFIG_PROTO
        DBG_SET_LEVEL(DPROTO, DL_ALL);
        {
            DBG_SET_LEVEL(DPROTO_PTP, DL_ERROR);
            DBG_SET_LEVEL(DPROTO_PTPI, DL_ERROR);
            DBG_SET_LEVEL(DPROTO_MTP, DL_ERROR);
            DBG_SET_LEVEL(DPROTO_DPS, DL_ERROR);
            DBG_SET_LEVEL(DPROTO_IPOD, DL_INFO);
        }
#endif

#ifdef CONFIG_JOTG
        DBG_SET_LEVEL(DJOTG, DL_ALL);
        {
            DBG_SET_LEVEL(DJOTG_OCD,  DL_ERROR);
            DBG_SET_LEVEL(DJOTG_CORE, DL_ERROR);
            DBG_SET_LEVEL(DJOTG_API,  DL_ERROR);
        }
#endif

        DBG_SET_LEVEL(DVENDOR, DL_ALL);
        {
            DBG_SET_LEVEL(DVENDOR_CSR, DL_ERROR);
        }

#ifdef CONFIG_JHOST_PRINTER
        DBG_SET_LEVEL(DJPRINTER, DL_ALL);
        {
            DBG_SET_LEVEL(DJPRINTER_CTRL,       DL_ERROR);
            DBG_SET_LEVEL(DJPRINTER_API,        DL_ERROR);
        }
#endif

#ifdef CONFIG_JTRANSCEIVER
        DBG_SET_LEVEL(DTRCV, DL_ALL);
        {
            DBG_SET_LEVEL(DTRCV_CORE, DL_ERROR);
            DBG_SET_LEVEL(DTRCV_TCD,  DL_ERROR);
        }
#endif

#ifdef CONFIG_JHOST_ETEST
        DBG_SET_LEVEL(DHOST_ETEST, DL_ALL);
#endif

#ifdef CONFIG_JHOST_BLUETOOTH
        DBG_SET_LEVEL(DHOST_BLTH_TOPLVL, DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_BLTH, DL_ERROR);
            DBG_SET_LEVEL(DHOST_BLTH_APP, DL_ERROR);
        }
#endif

#ifdef CONFIG_JHOST_AUDIO
        DBG_SET_LEVEL(DHOST_AUDIO_GLOBAL, DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_AUDIO,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_AUDIO_STREAM, DL_ERROR);
            DBG_SET_LEVEL(DHOST_AUDIO_APP,    DL_ERROR);
        }
#endif

#ifdef CONFIG_JHOST_WIFI
        DBG_SET_LEVEL(DHOST_WIFI,	DL_ERROR);
        DBG_SET_LEVEL(DHOST_WIFI_APP,	DL_ERROR);
#endif

#ifdef CONFIG_JHOST_ETH
        DBG_SET_LEVEL(DHOST_ETH,                DL_ERROR);
#endif

#ifdef CONFIG_JHOST_IPOD
        DBG_SET_LEVEL(DHOST_IPOD_GLOBAL, DL_VERBOSE);
        {
	    DBG_SET_LEVEL(DHOST_IPOD,           DL_ERROR);
	    DBG_SET_LEVEL(DHOST_IPOD_APP,       DL_VERBOSE);
	}
#endif

#ifdef CONFIG_JHOST_VIDEO
        DBG_SET_LEVEL(DHOST_VIDEO, DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_VIDEO,        DL_ERROR);
            DBG_SET_LEVEL(DHOST_VIDEO_STREAM, DL_ERROR);
            DBG_SET_LEVEL(DHOST_VIDEO_APP,    DL_ERROR);
        }
#endif

#ifdef CONFIG_JHOST_SICD
        DBG_SET_LEVEL(DHOST_SICD_TOPLVL, DL_ALL);
        {
            DBG_SET_LEVEL(DHOST_SICD,     DL_ERROR);
            DBG_SET_LEVEL(DHOST_SICD_APP, DL_ERROR);
        }
#endif

#ifdef CONFIG_JOS_MBUF
        DBG_SET_LEVEL(DMBUF_GLOBAL,             DL_ALL);
        {
            DBG_SET_LEVEL(DMBUF,                DL_ALL);
        }
#endif

        DBG_SET_LEVEL(DQMI,                     DL_ALL);
        {
            DBG_SET_LEVEL(DQMI_GENERAL,         DL_ALL);
            DBG_SET_LEVEL(DQMI_LINK,            DL_ALL);
            DBG_SET_LEVEL(DQMI_QMUX,            DL_ALL);
            DBG_SET_LEVEL(DQMI_CTL,             DL_ALL);
            DBG_SET_LEVEL(DQMI_WDS,             DL_ALL);
            DBG_SET_LEVEL(DQMI_DMS,             DL_ALL);
            DBG_SET_LEVEL(DQMI_NAS,             DL_ALL);
            DBG_SET_LEVEL(DQMI_TEST,            DL_ALL);
            DBG_SET_LEVEL(DQMI_APP,             DL_ALL);
        }
#ifdef CONFIG_JHOST_AUTO_INSTALL
        DBG_SET_LEVEL(DHOST_AUTO_INSTALL_GLOBAL, DL_ALL);
#endif

    }
}

void valid_type(enum DEBUG_MODULES type)
{
    UNUSED_VAR(type);
}

