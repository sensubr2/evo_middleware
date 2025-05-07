/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth.h"
#include "jeth_utils.h"

#define ETH_POLYNOMIAL  0x04c11db7

uint32_t jeth_mac_crc(uint8_t *mac)
{
    uint32_t crc = 0xFFFFFFFF;
    int_t i;

    for (i = 0; i < MAC_ADDR_LEN; i++)
    {
        uint8_t cur_byte = mac[i];
        int_t bit;

        for (bit = 0; bit < 8; bit++, cur_byte >>= 1)
        {
            crc = (crc << 1) ^
                ((crc < 0) ^ (cur_byte & 1) ? ETH_POLYNOMIAL : 0);
        }
    }

    return crc;
}
