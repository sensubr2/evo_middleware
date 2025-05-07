/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_bss_table.h"

void jwifi_bss_table_init(jwifi_bss_table_t *table)
{
    TAILQ_INIT(&table->t);
    table->ce = NULL;
}

void jwifi_bss_table_uninit(jwifi_bss_table_t *table)
{
    jwifi_bss_table_clear(table);
}

void jwifi_bss_table_clear(jwifi_bss_table_t *table)
{
    jwifi_bss_table_entry_t *e = NULL;
    
    for (e = TAILQ_FIRST(&table->t); e; e = TAILQ_FIRST(&table->t))
    {
	TAILQ_REMOVE_HEAD(&table->t, next);
	jfree(e);
    }

    jwifi_bss_table_init(table);
}

jwifi_bss_t *jwifi_bss_table_get_by_bssid(jwifi_bss_table_t *table,
    uint8_t *bssid, uint8_t channel)
{
    jwifi_bss_table_entry_t *e;

    TAILQ_FOREACH(e, &table->t, next)
    {
	if (!jwifi_mac_equal(e->bss.bssid, bssid))
	    continue;

	if (((e->bss.channel <= 14) && (channel <= 14)) ||
	    ((e->bss.channel > 14) && (channel > 14)))
	{
	    return &e->bss;
	}
    }
	
    return NULL;
}

jwifi_bss_t *jwifi_bss_table_get_by_ssid(jwifi_bss_table_t *table,
    jwifi_ssid_t *ssid, uint8_t channel)
{
    jwifi_bss_table_entry_t *e;

    TAILQ_FOREACH(e, &table->t, next)
    {
	if (!jwifi_ssid_equal(&e->bss.ssid, ssid))
	    continue;

	if (((e->bss.channel <= 14) && (channel <= 14)) ||
	    ((e->bss.channel > 14) && (channel > 14)))
	{
	    return &e->bss;
	}
    }
	
    return NULL;
}

jwifi_bss_t *jwifi_bss_table_get_by_bssid_ssid(jwifi_bss_table_t *table,
    uint8_t *bssid, jwifi_ssid_t *ssid, uint8_t channel)
{
    jwifi_bss_table_entry_t *e;

    TAILQ_FOREACH(e, &table->t, next)
    {
	if (!jwifi_mac_equal(e->bss.bssid, bssid))
	    continue;

	if (!jwifi_ssid_equal(&e->bss.ssid, ssid))
	    continue;

	if (((e->bss.channel <= 14) && (channel <= 14)) ||
	    ((e->bss.channel > 14) && (channel > 14)))
	{
	    return &e->bss;
	}
    }
	
    return NULL;
}

jwifi_bss_t *jwifi_bss_table_get_by_bssid_ssid_z(jwifi_bss_table_t *table,
    uint8_t *bssid, jwifi_ssid_t *ssid, uint8_t channel) 
{
    jwifi_bss_table_entry_t *e;

    TAILQ_FOREACH(e, &table->t, next)
    {
	if (!jwifi_mac_equal(e->bss.bssid, bssid))
	    continue;

	if (jwifi_ssid_equal(&e->bss.ssid, ssid) ||
	    jwifi_ssid_equal(&e->bss.ssid, NULL) ||
	    jwifi_ssid_equal(ssid, NULL))
	{
	    if (((e->bss.channel <= 14) && (channel <= 14)) ||
		((e->bss.channel > 14) && (channel > 14)))
	    {
		return &e->bss;
	    }
	}
    }
	
    return NULL;
}

jwifi_bss_t *jwifi_bss_table_set_bss(jwifi_bss_table_t *table,
    jwifi_bss_t *bss) 
{
    jwifi_bss_t *b;

    uint8_t ssid_str[MAX_LEN_OF_SSID + 1];

    j_memset(ssid_str, 0, sizeof(ssid_str));
    j_memcpy(ssid_str, bss->ssid.ssid, bss->ssid.len);

    DBG_I(DHOST_WIFI, ("bss_entry_set: BSSID: %02x:%02x:%02X:%02x:%02x:%02X, "
        "SSID: %s, len: %d\n", bss->bssid[0], bss->bssid[1], bss->bssid[2],
	bss->bssid[3], bss->bssid[4], bss->bssid[5], ssid_str, bss->ssid.len));
    
    b = jwifi_bss_table_get_by_bssid_ssid_z(table, bss->bssid, &bss->ssid, 
        bss->channel);

    if (!b)
    {
	jwifi_bss_table_entry_t *e;
	
	e = (jwifi_bss_table_entry_t *)jmalloc(sizeof(jwifi_bss_table_entry_t),
            M_ZERO);

	if (!e)
	{
	    DBG_E(DHOST_WIFI, ("jwifi_bss_table_set_bss: Error - no memory\n"));
	    return NULL;
	}

	TAILQ_INSERT_TAIL(&table->t, e, next);

	b = &e->bss;
    }
    else
    {
	if (bss->max_rate_mbps > b->max_rate_mbps)
	    j_memcpy(b, bss, sizeof(jwifi_bss_t));
    }
    
    j_memcpy(b, bss, sizeof(jwifi_bss_t));

    return b;
}

bool_t jwifi_bss_table_not_empty(jwifi_bss_table_t *table)
{
    return TAILQ_FIRST(&table->t) ? 1 : 0;
}

bool_t jwifi_bss_table_move_first(jwifi_bss_table_t *table)
{
    table->ce = TAILQ_FIRST(&table->t);
    
    if (table->ce)
	return 1;

    return 0;
}

bool_t jwifi_bss_table_move_next(jwifi_bss_table_t *table)
{
    if (!table->ce)
	return 0;
    
    table->ce = TAILQ_NEXT(table->ce, next);
    
    if (table->ce)
	return 1;

    return 0;
}

jwifi_bss_t *jwifi_bss_table_get(jwifi_bss_table_t *table)
{
    if (!table->ce)
	return NULL;

    return &table->ce->bss;
}

