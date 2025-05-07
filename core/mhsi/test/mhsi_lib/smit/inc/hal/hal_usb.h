/**
 * @file   : $RCSfile: usb_pctv.h,v $
 * @brief  : usb pctv heard file 
 * @author : danny
 * @Email  : jyshan@smit.com.cn
 * @create : 2010/10/11
 * @Project: SM1670
 * Copyright (c) SMIT All Rights Reserved
 * @History:
 *--------------------------------------------------------------------------------------------
 * @Info   : $Log: usb_pctv.h,v $
 * @Info   : Revision 1.3  2011/06/08 08:39:11  danny
 * @Info   : 1.tsp_clk=72M
 * @Info   : 2.fpga code 20110602A_qslin/sm1670_fpga.bit
 * @Info   : 3.more pcr value combination
 * @Info   : 4.use interrupt for switch frequency
 * @Info   :
 * @Info   : Revision 1.2  2011/04/27 06:48:37  danny
 * @Info   : 1.timeshift of the time and timeshift of the pcr is tsp2 record ,tsp1 play
 * @Info   :
 * @Info   : 2.pvr of the pcr tsp2 take pcr,tsp1 play
 * @Info   :
 * @Info   : 3.usb ci replant is Ok
 * @Info   :
 * @Info   : 4.usb ts transfer at the iso and bulk is OK
 * @Info   :
 * @Info   : Revision 1.1  2011/04/11 03:31:38  danny
 * @Info   : *** empty log message ***
 * @Info   :
 *--------------------------------------------------------------------------------------------
*/

#ifndef __HAL_USB_H__
#define __HAL_USB_H__


#ifdef __cplusplus
     extern "C" {
#endif

enum usb_msg {
    HAL_USB_RECEIVED_NOTIFY = 0,
    HAL_USB_SEND_NOTIFY,
    HAL_USB_LINK_OK,
};

enum usb_endpoint {
    CONTROL_EP = 0,
    CI_OUT_EP,
    CI_IN_EP,
    TS_OUT_EP,
    TS_IN_EP,
};

#define CI_EP_NUM       4

typedef int (*usb_callback_func_t)(int msg, unsigned char *buf, unsigned long count);  
typedef void (*start_pipe_func_t)(unsigned long pipe_index);

void usbd_install_tsin_buf(void *i_buf, unsigned long i_size, unsigned long i_threshold);
void usbd_install_tsout_buf(void *i_buf, unsigned long i_size, unsigned long i_threshold);
void usbd_register_ci_callback(usb_callback_func_t i_func);
void usbd_register_ts_callback(usb_callback_func_t i_func);
void usbd_register_vendor_callback(usb_callback_func_t i_func);
void usbd_ci_ep_transfer(unsigned char *bytes, unsigned long count);
void usbd_tsi_ep_transfer(unsigned long addr, unsigned long size);
void usbd_tso_ep_transfer(unsigned long addr, unsigned long size);

void usbd_enable_iep_bulk_transfer(enum usb_endpoint i_ep);
void usbd_enable_oep_bulk_transfer(enum usb_endpoint i_ep);
void usbd_install_epbuf(enum usb_endpoint i_ep, unsigned char *i_buf, unsigned long i_size);
void usbd_get_epbuf_info(enum usb_endpoint i_ep, unsigned char **o_ptr, unsigned long *o_size);
int usbd_get_link_status(void);
void usbd_init(void);

#ifdef __cplusplus
 }
#endif

#endif  //> __HAL_USB_H__

    
