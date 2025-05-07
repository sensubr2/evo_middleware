/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _APP_LIST_H_
#define _APP_LIST_H_

#include <jos.h>

/* Auto-init for non usb drivers */
typedef struct {
    driver_init_t init;
    driver_uninit_t uninit;
    bool_t init_done;
} load_arr_t;

/* Misc (non class/controller) drivers */
#ifdef CONFIG_PKG_XML
# include <pkg/xml/xml.h>
#endif

result_t mass_empty_init(void);
void mass_empty_uninit(void);

result_t mass_test_init(void);
void mass_test_uninit(void);

result_t devmon_sample_init(void);
void devmon_sample_uninit(void);

result_t jfs_initialize(void);
void jfs_uninitialize(void);

result_t cdc_ecm_init(void);
void cdc_ecm_uninit(void);

result_t cdc_acm_init(void);
void cdc_acm_uninit(void);

result_t qmi_app_init(void);
void qmi_app_uninit(void);

result_t csr_bluecore_init(void);
void csr_bluecore_uninit(void);

result_t bluetooth_sample_init(void);
void bluetooth_sample_uninit(void);

result_t audio_sample_init(void);
void audio_sample_uninit(void);

result_t audio_loopback_init(void);
void audio_loopback_uninit(void);

result_t wifi_app_init(void);
void wifi_app_uninit(void);

result_t hid_devmgr_app_init(void);
void hid_devmgr_app_uninit(void);

result_t video_sample_init(void);
void video_sample_uninit(void);

result_t ipod_devmgr_app_init(void);
void ipod_devmgr_app_uninit(void);

result_t ipod_sample_app_init(void);
void ipod_sample_app_uninit(void);

result_t test_init(void);
void test_uninit(void);

result_t sicd_sample_init(void);
void sicd_sample_uninit(void);

load_arr_t app_list[] = {
#ifdef CONFIG_PKG_XML
    { xml_init, xml_uninit },
#endif

#ifdef CONFIG_MASS_EMPTY_APP    
    { mass_empty_init, mass_empty_uninit },
#endif
    
#ifdef CONFIG_MASS_TEST_APP    
    { mass_test_init, mass_test_uninit },
#endif

#ifdef CONFIG_HOST_UTIL_DEVMON_SAMPLE
    { devmon_sample_init, devmon_sample_uninit },
#endif

#ifdef CONFIG_TEST
    { test_init, test_uninit },
#endif

#if defined CONFIG_EM_FS
    { jfs_initialize, jfs_uninitialize },
#endif

#ifdef CONFIG_JHOST_CDC_ECM_APP
    { cdc_ecm_init, cdc_ecm_uninit },
#endif

#if defined(CONFIG_JHOST_CDC_ACM_APP)
    { cdc_acm_init, cdc_acm_uninit },
#endif
    
#ifdef CONFIG_JHOST_CDC_QMI_APP
    { qmi_app_init, qmi_app_uninit },
#endif
    
#ifdef CONFIG_CSR_BLUECORE
    { csr_bluecore_init, csr_bluecore_uninit },
#endif

#ifdef CONFIG_JHOST_BLUETOOTH_APP
    { bluetooth_sample_init, bluetooth_sample_uninit },
#endif

#ifdef CONFIG_JHOST_AUDIO_APP
    { audio_sample_init, audio_sample_uninit },
#endif

#ifdef CONFIG_JHOST_AUDIO_LOOPBACK
    { audio_loopback_init, audio_loopback_uninit },
#endif

#ifdef CONFIG_JHOST_WIFI_APP
    { wifi_app_init, wifi_app_uninit },
#endif

#ifdef CONFIG_JHOST_HID_DEVMGR
    { hid_devmgr_app_init, hid_devmgr_app_uninit },
#endif

#ifdef CONFIG_JHOST_VIDEO_APP
    { video_sample_init, video_sample_uninit },
#endif

#ifdef CONFIG_JHOST_IPOD_APP
    { ipod_devmgr_app_init, ipod_devmgr_app_uninit },
#endif

#ifdef CONFIG_JHOST_IPOD_SAMPLE_APP
    { ipod_sample_app_init, ipod_sample_app_uninit },
#endif

#ifdef CONFIG_JHOST_SICD_APP
    { sicd_sample_init, sicd_sample_uninit },
#endif

    { NULL }
};

#endif

