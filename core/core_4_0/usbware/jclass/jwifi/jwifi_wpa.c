/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_md5.h"
#include "jwifi_aes.h"
#include "jwifi_arcfour.h"
#include "jrt_mlme.h"
#include "jrt_adapter.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"
#include "jwifi_tx_data.h"
#include "jwifi_wpa.h"

/****************************************************************************/
/* Public methods                                                           */
/****************************************************************************/

result_t jwifi_wpa_init(jwifi_wpa_t *wpa, jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jwifi_wpa_init: Enter\n"));

    if (!wpa)
    {
	DBG_E(DHOST_WIFI, ("jwifi_wpa_init: Invalid WPA context\n"));
	return UWE_INVAL;
    }

    j_memset(wpa, 0, sizeof(jwifi_wpa_t));

    wpa->sc = sc;
    wpa->sec_ctx = &sc->sec_ctx;
    wpa->encryption_type = JWIFI_ENCRYPTION_NONE;
    
    DBG_V(DHOST_WIFI, ("jwifi_wpa_init: OK\n"));

    return UWE_OK;
}

void jwifi_wpa_uninit(jwifi_wpa_t *wpa)
{
    DBG_V(DHOST_WIFI, ("jwifi_wpa_uninit: Enter\n"));

    if (!wpa)
    {
	DBG_W(DHOST_WIFI, ("jwifi_wpa_uninit: Invalid WPA context\n"));
	return;
    }
    
    DBG_V(DHOST_WIFI, ("jwifi_wpa_uninit: OK\n"));
}

result_t jwifi_wpa_set_key(jwifi_wpa_t *wpa, uint8_t *key, uint8_t key_len)
{
    DBG_V(DHOST_WIFI, ("jwifi_wpa_set_key: Enter\n"));

    if ((key_len < 8) || (key_len > 64))
    {
	DBG_E(DHOST_WIFI, ("jwifi_wpa_set_key: Invalid key\n"));
	return UWE_INVAL;
    }

    j_memset(wpa->key, 0, 128);

    j_memcpy(wpa->key, key, key_len);
    wpa->key_len = key_len;
    
    DBG_V(DHOST_WIFI, ("jwifi_wpa_set_key: OK\n"));

    return UWE_OK;
}

