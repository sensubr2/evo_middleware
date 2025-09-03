/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#ifndef _DEBUG_H_
#define _DEBUG_H_

#ifdef DEBUG 

/* Define to allow the usage of Performance Logs */
#define DEBUG_PERF_LOG

/* --- Debug printing --- */
/* Define to add timing to regular DBG prints */
#define DEBUG_WITH_TIMERS

#ifdef DEBUG_WITH_TIMERS
long dbg_get_time_diff(void);
#endif

#ifndef PRINTF_SUPPORTED
#define os_printf               CoreDebug
#define os_panic                CoreDebug
#define os_dprintf              CoreDebug
#endif

/* Default debug output function */
#define DBG_FUNC os_dprintf

#define DBG_E(type, message) PRINT_DBG((type), DL_ERROR,        message)
#define DBG_W(type, message) PRINT_DBG((type), DL_WARNING,      message)
#define DBG_I(type, message) PRINT_DBG((type), DL_INFO,         message)
#define DBG_V(type, message) PRINT_DBG((type), DL_VERBOSE,      message)
#define DBG_X(type, message) PRINT_DBG((type), DL_EX_VERBOSE,   message)

#define DBG_HEX_DUMP(type, level, buffer, size, per_row) \
    DBG_RUN(type, level, \
        jdbg_hex_dump(__FILE__, __LINE__, (uint8_t *)(buffer), (size), \
        (per_row)));

#define RETURN_WITH_ERROR(type, code, message) \
    do { \
        PRINT_DBG((type), DL_ERROR, message); \
        return code; \
    } while (0)

#define DBG_RUN(type, level, code) \
        do { \
        valid_type(type); \
        if ((level) <= debug_bank[(int_t)(type) - ((int_t)(type) % 10)] && \
            (level) <= debug_bank[(int_t)(type)]) \
            do { code ; } while (0); \
        } while (0)

#define DBG_IF(expr)    if (expr)

#ifndef CONFIG_DBG_TRACE_NO_FILE_INFO
#define DBG_PRINT_FUNC_INFO DBG_FUNC("%s:%d: ", __FILE__, __LINE__);
#else
#define DBG_PRINT_FUNC_INFO
#endif

#define PRINT_DBG(type, level, message) \
        do { \
        valid_type(type); \
        if ((level) <= debug_bank[(int_t)(type) - ((int_t)(type) % 10)] && \
            (level) <= debug_bank[(int_t)(type)]) \
            { \
                DBG_PRINT_FUNC_INFO \
                os_printf message ; \
            } \
        } while (0)

#define DBG_SET_LEVEL(type, level) \
        do { \
        valid_type(type); \
        debug_bank[(int_t)(type)] = (level); \
        } while (0)

#define DBG_SET_GLOBAL_LEVEL(level) \
        do { \
                int_t i; \
                for (i = 0; i < DLAST; i++) \
                    debug_bank[i] = (level); \
        } while(0)

#define DBG_GET_LEVEL(type) debug_bank[(int_t)(type)]

#ifdef DEBUG_PERF_LOG
extern bool_t jstart_perf;
void jdump_time(void);
void jmark_time_v(char *file, int32_t line);
#define j_mark_time() j_mark_time_v(__FILE__, __LINE__)
# define DEBUG_PERF_LOG_ON jstart_perf = 1;
# define DEBUG_PERF_LOG_OFF do { jdump_time(); jstart_perf = 0; } while(0);
# define DEBUG_PERF_LOG_MARK do { jmark_time_v(__FILE__, __LINE__); } while(0);
#else
# define DEBUG_PERF_LOG_ON 
# define DEBUG_PERF_LOG_OFF 
# define DEBUG_PERF_LOG_MARK 
#endif

void mem_log_print(void);

void jdbg_hex_dump(const char *file, int_t line_no, uint8_t *buf, uint32_t size,
    uint8_t per_row);

#define KASSERT(expr,msg) do {                                  \
        if (!(expr)) {                                          \
            os_dprintf msg ;                                    \
            os_panic("%s: %d: Assertion", __FILE__, __LINE__);  \
        } } while(0)

#define KASSERT0(expr) do {                                     \
        if (!(expr)) {                                          \
            os_panic("%s: %d: Assertion", __FILE__, __LINE__);  \
        } } while(0)

enum DEBUG_LEVELS {
    DL_NONE,
    DL_ERROR,
    DL_WARNING,
    DL_INFO,
    DL_VERBOSE,
    DL_EX_VERBOSE,
    DL_ALL
};

enum DEBUG_MODULES {
    DPORT       =       0,
        DPORT_INIT,
        DPORT_SYNC,
        DPORT_BUS,
        DPORT_MEM,
        DPORT_PCI,
        DPORT_UTIL,
        DPORT_ENTRY,
        DPORT_IRQ,
	DPORT_HAL,

    DPORT_APP      =    10,
        DPORT_BLOCK,
        DPORT_NET,
        DPORT_SERIAL,
        DPORT_PRINTER,
        DPORT_ECM,
        DPORT_ACM,

    DUTIL       =       20,
        DUTIL_XFRAG,
        DUTIL_DEVMON,
        DUTIL_XML,

    DJOS        =       30,
        DJOS_DEVICE,
        DJOS_INIT,
        DJOS_MEM,
        DJOS_DRIVER,
        DJOS_SYNC,
        DJOS_GENERAL,

#ifdef CONFIG_JSLAVE
    DSLAVE      =       40,
        DSLAVE_CORE,
        DSLAVE_DCD,
        DSLAVE_FD,
        DSLAVE_LOOP,
        DSLAVE_SERIAL,
#endif

#ifdef CONFIG_FD_MASS   
    DSLAVE_MS   =       50,
        DSLAVE_MS_USB,
        DSLAVE_MS_SCSI,
        DSLAVE_MS_API,
#endif

#ifdef CONFIG_FD_CDC
    DSLAVE_CDC_ALL  =	60,
        DSLAVE_CDC,
        DSLAVE_CDC_ACM,
        DSLAVE_CDC_RNDIS,
        DSLAVE_CDC_ECM,
        DSLAVE_CDC_OBEX,
#endif

#ifdef CONFIG_FD_SICD
    DSLAVE_SICD_ALL =	70,
        DSLAVE_SICD,
        DSLAVE_SICD_API,
        DSLAVE_MTP_API,
        DSLAVE_DPS_API,
#endif

#ifdef CONFIG_JHOST     
    DHCD        =       80,
        DHCD_INIT,
        DHCD_TRANSFER,
        DHCD_ABORT,
        DHCD_POWER,
        DHCD_INTR,
        DHCD_HUB,
        
    DHOST       =       90,
        DHOST_EXPLORE,
        DHOST_SUBR,
        DHOST_USBDI,
        DHOST_MEM,
        DHOST_USB,
        DHOST_TRANSFER,
        DHOST_ROOT,
        DHOST_POWER,

    DHUB        =       100,
        DHUB_EXPLORE,
        DHUB_ATTACH,
        DHUB_POWER,

    DCOMPOSITE  =       110,
        DCOMPOSITE_ATTACH,
        DCOMPOSITE_DETACH,
        DCOMPOSITE_POWER,
#endif

#ifdef CONFIG_JUMASS    
    DMASS       =       120,
        DMASS_UMASS,
        DMASS_SCSI,
        DMASS_DEVICE,
        DMASS_DISK,
        DMASS_ASYNC,
        DMASS_POWER,
#endif

#if defined(CONFIG_TEST) || defined(CONFIG_EM_FS_TEST) || \
    defined(CONFIG_USB_TESTING)
    DTESTS      =       130,
        DTEST_PARAM,
#endif

#ifdef CONFIG_EM_FS
    DFS         =       140,
#endif

#ifdef CONFIG_FD_TEST
    DSLAVE_TEST =       150,
#endif

#ifdef CONFIG_FD_HID
    DSLAVE_HID =        160,
        DSLAVE_HID_LIB,
        DSLAVE_HID_KBD,
#endif

#ifdef CONFIG_JHOST_HID
    DHOST_HID =         170,
        DHOST_HID_LIB,
        DHOST_HID_KBD,
        DHOST_HID_GENERAL,
        DHOST_HID_POWER,
# ifdef CONFIG_JHOST_HID_DEVMGR 
        DHID_DEVMGR,
# endif
#endif
#ifdef CONFIG_JHOST_SERIAL
    DHOST_SERIAL =      180,
#endif

#ifdef CONFIG_USB_TESTING 
    DJTEST =            190,
        DJTEST_USBD,    
        DJTEST_TESTS, 
        DJTEST_HARNESS, 
#endif

#ifdef CONFIG_FD_VIDEO
    DSLAVE_VIDEO =      200,
        DSLAVE_VIDEO_FD,
        DSLAVE_VIDEO_DESC,
        DSLAVE_VIDEO_API,
#endif

#ifdef CONFIG_FD_DFU
    DSLAVE_DFU =        210,
        DSLAVE_DFU_API,
        DSLAVE_DFU_FD,
#endif

#ifdef CONFIG_PROTO
    DPROTO =            220,
        DPROTO_PTP,
        DPROTO_PTPI,
        DPROTO_PTPI_SYNC,
        DPROTO_MTP,
        DPROTO_DPS,
	DPROTO_IPOD, 
#endif

#ifdef CONFIG_JOTG
    DJOTG =             230,
        DJOTG_OCD,
        DJOTG_CORE,
        DJOTG_API,
#endif

    DVENDOR =           240,
        DVENDOR_CSR,

#ifdef CONFIG_JHOST_PRINTER
    DJPRINTER =         250,
        DJPRINTER_CTRL,
        DJPRINTER_API,
#endif
	
#ifdef CONFIG_HID_TEST
    DHOST_HID_TEST =    260,
    DHID_MOUSE,
    DHID_KEYBOARD,
    DHID_JOYSTICK,
#endif
	
#ifdef CONFIG_JHOST_CDC
    DHOST_CDC =         270,
        DHOST_CDC_GENERAL,
        DHOST_CDC_UTILS,
        DHOST_CDC_ECM,
        DHOST_CDC_ACM,
        DHOST_CDC_OBEX,
        DHOST_CDC_QMI,
#endif

#ifdef CONFIG_JTRANSCEIVER
    DTRCV =             280,
        DTRCV_TCD,
        DTRCV_CORE,
#endif

#ifdef CONFIG_JHOST_ETEST
        DHOST_ETEST =   290,
#endif

#ifdef CONFIG_JHOST_BLUETOOTH
    DHOST_BLTH_TOPLVL = 300,
        DHOST_BLTH,
        DHOST_BLTH_APP,
#endif

#ifdef CONFIG_JHOST_AUDIO
    DHOST_AUDIO_GLOBAL = 310,
        DHOST_AUDIO,
        DHOST_AUDIO_STREAM,
        DHOST_AUDIO_APP,
#endif

#ifdef CONFIG_JHOST_WIFI
    DHOST_WIFI = 320,
    DHOST_WIFI_APP,
#endif

#ifdef CONFIG_JHOST_IPOD
    DHOST_IPOD_GLOBAL = 330,
        DHOST_IPOD,
        DHOST_IPOD_APP,
#endif

#ifdef CONFIG_JHOST_SICD
    DHOST_SICD_TOPLVL = 340,
        DHOST_SICD,
        DHOST_SICD_APP,
#endif

#ifdef CONFIG_JHOST_VIDEO
    DHOST_VIDEO_GLOBAL = 360,
        DHOST_VIDEO,
        DHOST_VIDEO_STREAM,
        DHOST_VIDEO_APP,
#endif

#ifdef CONFIG_JHOST_ETH
    DHOST_ETH = 420,
#endif

#ifdef CONFIG_JOS_MBUF
    DMBUF_GLOBAL = 470,
        DMBUF,
#endif

#ifdef CONFIG_PROTO_QMI
    DQMI = 590,
        DQMI_GENERAL,
        DQMI_LINK,
        DQMI_QMUX,
        DQMI_CTL,
        DQMI_WDS,
        DQMI_DMS,
        DQMI_NAS,
        DQMI_TEST,
        DQMI_APP,
#endif

#ifdef CONFIG_JHOST_AUTO_INSTALL
    DHOST_AUTO_INSTALL_GLOBAL = 690,
#endif

    DLAST
};

void valid_type(enum DEBUG_MODULES type);

extern enum DEBUG_LEVELS debug_bank[DLAST];

#define DECLARE_FNAME(name) static const char *fname = (name)

#else

#define DBG_E(type, message) do { } while (0)
#define DBG_W(type, message) do { } while (0)
#define DBG_I(type, message) do { } while (0)
#define DBG_V(type, message) do { } while (0)
#define DBG_X(type, message) do { } while (0)

#define RETURN_WITH_ERROR(type, code, message) do { return code; } while (0)

#define DBG_HEX_DUMP(type, level, buffer, size, per_row) do { } while (0)

#define DBG_RUN(type, level, code)      do { } while (0)
#define DBG_IF(expr)                    if (0)
#define DBG_SET_LEVEL(type, level)      do { } while (0)
#define DBG_SET_GLOBAL_LEVEL(level)     do { } while (0)
#define DBG_GET_LEVEL(type)             do { } while (0)
#define PRINT_DBG(type, level, message) do { } while (0)
#define DECLARE_FNAME(name)

#define KASSERT(expr, msg)                                      
#define KASSERT0(expr)                                      

#endif

#endif

