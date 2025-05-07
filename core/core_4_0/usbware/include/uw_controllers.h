/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _CONTROLLERS_H_
#define _CONTROLLERS_H_

/* Hosts types */
#define controller_type_xxx                     0x0000
#define controller_type_isp176x                 0x0001
#define controller_type_isp1362                 0x0002
#define controller_type_isp116x_local           0x0003
#define controller_type_isp116x_pci             0x0103
#define controller_type_ehci_local              0x0004
#define controller_type_ehci_pci                0x0104
#define controller_type_ohci_local              0x0005
#define controller_type_ohci_pci                0x0105
#define controller_type_uhci                    0x0006
#define controller_type_ahci_local              0x0007
#define controller_type_ahci_pci                0x0107
#define controller_type_td243hc                 0x0008
#define controller_type_ci13hc                  0x0009
#define controller_type_syn_hshc                0x000A
#define controller_type_td243hc_rev2            0x000B

/* Devices types */
#define controller_type_netchip                 0x0501
#define controller_type_atmel                   0x0502
#define controller_type_tdi_4x                  0x0503
#define controller_type_isp_1582                0x0504
#define controller_type_omapv1030               0x0505
#define controller_type_td243fc                 0x0506
#define controller_type_s3c2413                 0x0507
#define controller_type_str91x                  0x0508
#define controller_type_udphs                   0x0509
#define controller_type_td243fc_rev2            0x0510
#define controller_type_musbhsfc                0x0511
#define controller_type_syn_hsfc                0x0512
#define controller_type_ci13dc                  0x0513
#define controller_type_isp1183                 0x0514
/* Dummy value for template DCD */
#define controller_type_dcd_name                0x05FF

/* Transceiver Controllers */
#define controller_type_twl3029                 0x0701

/* OTG Controllers */
#define controller_type_tdi_4x_otg              0x0903
#define controller_type_omapv1030_otg           0x0904

#endif

