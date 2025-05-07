/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_UTILS_H_INCLUDED_
#define _JWIFI_UTILS_H_INCLUDED_

bool_t jwifi_mac_equal(uint8_t *mac1, uint8_t *mac2);
bool_t jwifi_mac_zero(uint8_t *mac);
bool_t jwifi_mac_broadcast(uint8_t *mac);
bool_t jwifi_mac_multicast(uint8_t *mac);
bool_t jwifi_mac_valid(uint8_t *mac);
void jwifi_mac_copy(uint8_t *dst_mac, uint8_t *src_mac);
void jwifi_mac_clear(uint8_t *mac);
bool_t jwifi_ssid_equal(jwifi_ssid_t *ssid1, jwifi_ssid_t *ssid2);
bool_t jwifi_ssid_ex_valid(uint8_t *ssid, uint8_t ssid_len);
bool_t jwifi_ssid_valid(jwifi_ssid_t *ssid);
void jwifi_ssid_copy(jwifi_ssid_t *dst_ssid, jwifi_ssid_t *src_ssid);
void jwifi_ssid_clear(jwifi_ssid_t *ssid);

uint16_t jwifi_get_field_16(uint16_t word, uint16_t field);
void jwifi_set_field_16(uint16_t *word, uint16_t field, uint16_t value);
void jwifi_inc_field_16(uint16_t *word, uint16_t field, uint16_t inc);

uint32_t jwifi_get_field_32(uint32_t word, uint32_t field);
void jwifi_set_field_32(uint32_t *word, uint32_t field, uint32_t value);
void jwifi_or_field_32(uint32_t *word, uint32_t field, uint32_t or_v);

uint8_t jwifi_get_field_8(uint8_t word, uint8_t field);
void jwifi_set_field_8(uint8_t *word, uint8_t field, uint8_t value);

#endif

