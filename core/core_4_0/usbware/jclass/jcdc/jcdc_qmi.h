/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

/* CDC QMI Class Driver Internal Definitions */

#ifndef _JCDC_QMI_H_
#define _JCDC_QMI_H_

#include    <uw_types.h>

#define     QMI_VENDOR_IDS_LIST         uint16_t  qmi_vids_list[] = {
#define     QMI_PRODUCT_IDS_LIST        uint16_t  qmi_pids_list[] = {
#define     QMI_CONF_PRODUCT_IDS_LIST   uint16_t  qmi_conf_pids_list[] = {
#define     QMI_END_OF_LIST             0};
#define     QMI_ADD_ID(id)              id,

/*---------------------------------------------------------------------------*/
/* QMI Device Match Criteria */
/*---------------------------------------------------------------------------*/

/* QMI interface number */
#define QMI_INTERFACE_NUM   1

/* QMI Vendor IDs: */
QMI_VENDOR_IDS_LIST
QMI_ADD_ID(0x12d1)          /* HUAWEI Technology */
QMI_END_OF_LIST

/* QMI Product IDs: */
QMI_PRODUCT_IDS_LIST
QMI_ADD_ID(0x1446)          /* HUAWEI Mobile */
QMI_END_OF_LIST

/* QMI Configured Product IDs: (supported after device reset) */
QMI_CONF_PRODUCT_IDS_LIST
QMI_ADD_ID(0x1001)          /* HUAWEI Mobile */
QMI_ADD_ID(0x140c)          /* HUAWEI Mobile */
QMI_END_OF_LIST

/*---------------------------------------------------------------------------*/

#undef      QMI_VENDOR_IDS_LIST
#undef      QMI_PRODUCT_IDS_LIST
#undef      QMI_CONF_PRODUCT_IDS_LIST
#undef      QMI_END_OF_LIST
#undef      QMI_ADD_ID

typedef enum {
    QMI_MATCH_NONE,
    QMI_MATCH_VENDOR_MOBILE,
    QMI_MATCH_VENDOR_MOBILE_CONF,
} qmi_match_id_t;

#endif
