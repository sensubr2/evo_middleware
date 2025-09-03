/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#ifndef _DRIVERS_H_
#define _DRIVERS_H_

#include <jos.h>

/* Host Controller drivers */
result_t ehci_pci_init(void);
result_t ehci_local_init(void);
result_t ohci_pci_init(void);
result_t ohci_local_init(void);
result_t uhci_init(void);
result_t ahci_local_init(void);
result_t isp176x_init(void);
result_t isp116x_pci_init(void);
result_t isp116x_local_init(void);
result_t isp1362_init(void);
result_t td243hc_init(void);
result_t td243hc_rev2_init(void);
result_t ci13hc_init(void);
result_t syn_hshc_init(void);

/* Device Controller drivers */
result_t netchip_init(void);
result_t atmel_init(void);
result_t tdi_4x_init(void);
result_t isp_1582_init(void);
result_t omapv1030_init(void);
result_t td243fc_init(void);
result_t td243fc_rev2_init(void);
result_t s3c2413_init(void);
result_t str91x_init(void);
result_t udphs_init(void);
result_t syn_fs_init(void);
result_t syn_hsfc_init(void);
result_t musbhsfc_init(void);
result_t ci13dc_init(void);
result_t isp1183_init(void);
result_t dcd_name_init(void);

/* OTG Controllers drivers */
result_t tdi_4x_otg_init(void);

/* Usb drivers */
result_t uhub_init(void);
result_t ucompdev_init(void);
result_t ugen_init(void);
result_t umass_init(void);
result_t jkbd_init(void);
result_t jhid_general_init(void);
result_t jcdc_ecm_init(void);
result_t jcdc_qmi_init(void);
result_t jcdc_acm_init(void);
result_t jserial_init(void);
result_t jloopback_init(void);
result_t jprinter_init(void);
result_t jbluetooth_init(void);
result_t jaudio_init(void);
result_t jrt_init(void);
result_t jeth_init(void);
result_t jvideo_init(void);
result_t jipod_init(void);
result_t jsicd_init(void);
result_t jauto_install_init(void);

/* Transceiver drivers */
result_t twl3029_init(void);

/* Embedded HS host electrical test driver */
result_t jetest_init(void);

void clear_events(void);
void usb_free_all_mem(void);
result_t utest_init(void);

driver_init_t driver_load_list[] = {
#ifndef CONFIG_TEST_HCI
#ifdef CONFIG_OHCI
# ifdef CONFIG_BUS_PCI
    ohci_pci_init,
# else
    ohci_local_init,
# endif
#endif
    
#ifdef CONFIG_UHCI
    uhci_init,
#endif

#ifdef CONFIG_EHCI
# ifdef CONFIG_BUS_PCI
    ehci_pci_init,
# else
    ehci_local_init,
# endif
#endif

#ifdef CONFIG_AHCI
    ahci_local_init,
#endif

#ifdef CONFIG_ISP176x
    isp176x_init,
#endif

#ifdef CONFIG_ISP116X
# ifdef CONFIG_BUS_PCI
    isp116x_pci_init,
# else
    isp116x_local_init,
# endif
#endif

#ifdef CONFIG_ISP1362
    isp1362_init,
#endif

#ifdef CONFIG_TD243HC
    td243hc_init,
#endif

#ifdef CONFIG_TD243HC_REV2
    td243hc_rev2_init,
#endif

#ifdef CONFIG_CI13HC
    ci13hc_init,
#endif

#ifdef CONFIG_SYN_HSHC
    syn_hshc_init,
#endif
#endif

#ifdef CONFIG_JSLAVE

    #ifdef CONFIG_NETCHIP
        netchip_init,
    #endif

    #ifdef CONFIG_AT91RM9200
        atmel_init,
    #endif

    #ifdef CONFIG_TDI_4X
        tdi_4x_init,
    #endif
    #ifdef CONFIG_ISP_1582
        isp_1582_init,
    #endif
    #ifdef CONFIG_OMAPV1030
        omapv1030_init,
    #endif
    #ifdef CONFIG_TD243FC
        td243fc_init,
    #endif
    #ifdef CONFIG_SAMSUNG_S3C2413
        s3c2413_init,
    #endif
    #ifdef CONFIG_STR_91X
        str91x_init,
    #endif
    #ifdef CONFIG_UDPHS
        udphs_init,
    #endif
    #ifdef CONFIG_TD243FC_REV2
        td243fc_rev2_init,
    #endif
    #ifdef CONFIG_SYN_HSFC
	syn_hsfc_init,
    #endif
    #ifdef CONFIG_MUSBHSFC
        musbhsfc_init,
    #endif
    #ifdef CONFIG_CI13DC
        ci13dc_init,
    #endif
    #ifdef CONFIG_ISP1183
        isp1183_init,
    #endif
    #ifdef CONFIG_DCD_TEMPLATE
        dcd_name_init,
    #endif

#endif

#ifdef CONFIG_JOTG
    #ifdef CONFIG_TDI_4X
        tdi_4x_otg_init,
    #endif
#endif
    
#if defined CONFIG_JHOST
    uhub_init,
    ucompdev_init,
#endif
    
#if defined CONFIG_UGEN
    ugen_init,
#endif

#if defined CONFIG_JUMASS
    umass_init,
#endif

#if defined CONFIG_JHOST_HID_KBD
    jkbd_init,
#endif

#if defined CONFIG_JHOST_HID_GENERAL
    jhid_general_init,
#endif
    
#if defined CONFIG_JHOST_CDC_ECM
    jcdc_ecm_init,
#endif
    
#if defined CONFIG_JHOST_CDC_QMI
    jcdc_qmi_init,
#endif

#if defined CONFIG_JHOST_CDC_ACM
    jcdc_acm_init,
#endif
    
#if defined CONFIG_JHOST_SERIAL
    jserial_init,
#endif

#if defined CONFIG_JHOST_LOOPBACK
    jloopback_init,
#endif
#if defined CONFIG_TEST_CORE
    utest_init,
#endif

#if defined CONFIG_JHOST_PRINTER
    jprinter_init,
#endif

#if defined CONFIG_JTRANSCEIVER

    #ifdef CONFIG_TWL3029
        twl3029_init,
    #endif

#endif

#if defined CONFIG_JHOST_ETEST
    jetest_init,
#endif

#if defined CONFIG_JHOST_BLUETOOTH
    jbluetooth_init,
#endif
    
#if defined CONFIG_JHOST_AUDIO
    jaudio_init,
#endif

#if defined CONFIG_JHOST_WIFI
    jrt_init,
#endif

#if defined CONFIG_JHOST_ETH
    jeth_init,
#endif
    
#if defined CONFIG_JHOST_VIDEO
    jvideo_init,
#endif

#if defined CONFIG_JHOST_IPOD
    jipod_init,
#endif

#if defined CONFIG_JHOST_SICD
    jsicd_init,
#endif

#if defined CONFIG_JHOST_AUTO_INSTALL
    jauto_install_init,
#endif

    NULL
};

   
#endif

