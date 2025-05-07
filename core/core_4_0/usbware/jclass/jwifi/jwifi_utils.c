/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"

static jwifi_ssid_t zero_ssid = {
    0,
    { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
      0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
      0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
      0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 }};

bool_t jwifi_mac_equal(uint8_t *mac1, uint8_t *mac2)
{
    if (j_memcmp(mac1, mac2, MAC_ADDR_LEN))
	return 0;

    return 1;
}

bool_t jwifi_mac_zero(uint8_t *mac)
{
    return !(mac[0] | mac[1] | mac[2] | mac[3] | mac[4] | mac[5]);
}

bool_t jwifi_mac_broadcast(uint8_t *mac)
{
    return ((mac[0] == 0xff) && (mac[1] == 0xff) && (mac[2] == 0xff) &&
	(mac[3] == 0xff) && (mac[4] == 0xff) && (mac[5] == 0xff));
}

bool_t jwifi_mac_multicast(uint8_t *mac)
{
    return ((mac[0] != 0xff) && (0x01 & mac[0]));
}

bool_t jwifi_mac_valid(uint8_t *mac)
{
    return ((!jwifi_mac_multicast(mac)) && (!jwifi_mac_broadcast(mac)) &&
	(!jwifi_mac_zero(mac)));
}

void jwifi_mac_copy(uint8_t *dst_mac, uint8_t *src_mac)
{
    j_memcpy(dst_mac, src_mac, MAC_ADDR_LEN);
}

void jwifi_mac_clear(uint8_t *mac)
{
    j_memset(mac, 0, MAC_ADDR_LEN);
}

bool_t jwifi_ssid_equal(jwifi_ssid_t *ssid1, jwifi_ssid_t *ssid2)
{
    if (!ssid1)
    {
	zero_ssid.len = ssid2->len;

	ssid1 = &zero_ssid;
    }
    
    if (!ssid2)
    {
	zero_ssid.len = ssid1->len;

	ssid2 = &zero_ssid;
    }
    
    if (ssid1->len != ssid2->len)
	return 0;

    if (j_memcmp(ssid1->ssid, ssid2->ssid, ssid1->len))
	return 0;

    return 1;
}

bool_t jwifi_ssid_ex_valid(uint8_t *ssid, uint8_t ssid_len)
{
    int_t i;
    
    if ((!ssid) || (!ssid_len) || (ssid_len > MAX_LEN_OF_SSID))
	return 0;

    for (i = 0; i < ssid_len; i++)
    {
	if (ssid[i] <= ' ')
	    return 0;
    }

    return 1;
}

bool_t jwifi_ssid_valid(jwifi_ssid_t *ssid)
{
    return ((ssid) && (jwifi_ssid_ex_valid(ssid->ssid, ssid->len)));
}

void jwifi_ssid_copy(jwifi_ssid_t *dst_ssid, jwifi_ssid_t *src_ssid)
{
    dst_ssid->len = src_ssid->len;
    j_memcpy(dst_ssid->ssid, src_ssid->ssid, src_ssid->len);
}

void jwifi_ssid_clear(jwifi_ssid_t *ssid)
{
    j_memset(ssid, 0, sizeof(jwifi_ssid_t));
}

/* TODO : Use preprocessor for bitfield operations */

uint16_t jwifi_get_field_16(uint16_t word, uint16_t field)
{
    int_t i = 0;
    uint16_t offset;
    uint16_t value;

    for (i = 0; i < sizeof(uint16_t) * 8; i ++)
    {
	if (((field >> i) & 0x0001))
	    break;
    }

    offset = i;

    value = (word & field) >> offset;
    
    return value;
}

void jwifi_set_field_16(uint16_t *word, uint16_t field, uint16_t value)
{
    int_t i = 0;
    uint16_t offset;

    for (i = 0; i < sizeof(uint16_t) * 8; i ++)
    {
	if ((field >> i) & 0x0001)
	    break;
    }

    offset = i;

    *word &= ~(field);
    *word |= (value << offset);
}

void jwifi_inc_field_16(uint16_t *word, uint16_t field, uint16_t inc)
{
    int_t i = 0;
    uint16_t offset;
    uint16_t value;

    for (i = 0; i < sizeof(uint16_t) * 8; i ++)
    {
	if ((field >> i) & 0x0001)
	    break;
    }

    offset = i;

    value = (*word & field) >> offset;
    value += inc;

    *word &= ~(field);
    *word |= (value << offset);
}

uint32_t jwifi_get_field_32(uint32_t word, uint32_t field)
{
    int_t i = 0;
    uint32_t offset;
    uint32_t value;

    for (i = 0; i < sizeof(uint32_t) * 8; i ++)
    {
	if (((field >> i) & 0x0001))
	    break;
    }

    offset = i;

    value = (word & field) >> offset;
    
    return value;
}

void jwifi_set_field_32(uint32_t *word, uint32_t field, uint32_t value)
{
    int_t i = 0;
    uint32_t offset;

    for (i = 0; i < sizeof(uint32_t) * 8; i ++)
    {
	if ((field >> i) & 0x0001)
	    break;
    }

    offset = i;

    *word &= ~(field);
    *word |= (value << offset);
}

void jwifi_or_field_32(uint32_t *word, uint32_t field, uint32_t or_v)
{
    int_t i = 0;
    uint32_t offset;
    uint32_t value;

    for (i = 0; i < sizeof(uint32_t) * 8; i ++)
    {
	if ((field >> i) & 0x0001)
	    break;
    }

    offset = i;

    value = (*word & field) >> offset;
    value |= or_v;

    *word &= ~(field);
    *word |= (value << offset);
}

uint8_t jwifi_get_field_8(uint8_t word, uint8_t field)
{
    int_t i = 0;
    uint8_t offset;
    uint8_t value;

    for (i = 0; i < sizeof(uint8_t) * 8; i ++)
    {
	if (((field >> i) & 0x0001))
	    break;
    }

    offset = i;

    value = (word & field) >> offset;
    
    return value;
}

void jwifi_set_field_8(uint8_t *word, uint8_t field, uint8_t value)
{
    int_t i = 0;
    uint8_t offset;

    for (i = 0; i < sizeof(uint8_t) * 8; i ++)
    {
	if ((field >> i) & 0x0001)
	    break;
    }

    offset = i;

    *word &= ~(field);
    *word |= (value << offset);
}

