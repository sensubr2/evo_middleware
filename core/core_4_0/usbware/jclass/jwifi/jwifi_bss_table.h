/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_BSS_TABLE_H_INCLUDED_
#define _JWIFI_BSS_TABLE_H_INCLUDED_

void jwifi_bss_table_init(jwifi_bss_table_t *table);
void jwifi_bss_table_uninit(jwifi_bss_table_t *table);
void jwifi_bss_table_clear(jwifi_bss_table_t *table);

jwifi_bss_t *jwifi_bss_table_get_by_bssid(jwifi_bss_table_t *table,
    uint8_t *bssid, uint8_t channel);

jwifi_bss_t *jwifi_bss_table_get_by_ssid(jwifi_bss_table_t *table,
    jwifi_ssid_t *ssid, uint8_t channel);

jwifi_bss_t *jwifi_bss_table_get_by_bssid_ssid(jwifi_bss_table_t *table,
    uint8_t *bssid, jwifi_ssid_t *ssid, uint8_t channel);

jwifi_bss_t *jwifi_bss_table_get_by_bssid_ssid_z(jwifi_bss_table_t *table,
    uint8_t *bssid, jwifi_ssid_t *ssid, uint8_t channel);

jwifi_bss_t *jwifi_bss_table_set_bss(jwifi_bss_table_t *table,
    jwifi_bss_t *bss);

bool_t jwifi_bss_table_not_empty(jwifi_bss_table_t *table);
bool_t jwifi_bss_table_move_first(jwifi_bss_table_t *table);
bool_t jwifi_bss_table_move_next(jwifi_bss_table_t *table);
jwifi_bss_t *jwifi_bss_table_get(jwifi_bss_table_t *table);

#endif

