/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _WIFI_SCAN_APP_H_
#define _WIFI_SCAN_APP_H_

/*
 * This file is a hack to demonstrate how to select and connect to a wireless
 * network.
 * It is based on provisional APIs which WILL be changed in the near future.
 */
#include <port/include/os/port_net_dev.h>

result_t wifi_scan_app_attach(app_ctx_h appctx, 
    uwh_wifi_extension_cb_t *wifi_ext);
void wifi_scan_app_detach(app_ctx_h ctx);
void wifi_scan_app_assoc_completed(app_ctx_h ctx);

#endif
