/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_arcfour.h"

void jwifi_arcfour_init(jwifi_arcfour_t *ctx, uint8_t *key, uint_t key_len)
{
    uint8_t t;
    uint8_t u;
    uint_t key_index;
    uint_t state_index;
    uint8_t *state;
    uint_t counter;
    
    state = ctx->state;
    ctx->x = 0;
    ctx->y = 0;
    
    for (counter = 0; counter < 256; counter ++)
        state[counter] = (uint8_t)counter;
    
    key_index = 0;
    state_index = 0;
    
    for (counter = 0; counter < 256; counter ++)
    {
        t = state[counter];
        state_index = (state_index + key[key_index] + t) & 0xff;
        u = state[state_index];
        state[state_index] = t;
        state[counter] = u;
	
        if (++ key_index >= key_len)
            key_index = 0;
    }
}

uint8_t jwifi_arcfour_byte(jwifi_arcfour_t *ctx)
{
    uint_t x;
    uint_t y;
    uint8_t sx;
    uint8_t sy;
    uint8_t *state = ctx->state;

    x = (ctx->x + 1) & 0xff;
    sx = state[x];
    
    y = (sx + ctx->y) & 0xff;
    sy = state[y];
    
    ctx->x = x;
    ctx->y = y;
    
    state[y] = sx;
    state[x] = sy;

    return state[(sx + sy) & 0xff];
}

void jwifi_arcfour_decrypt(jwifi_arcfour_t *ctx, uint8_t *dest, uint8_t *src,
    uint_t len)
{
    uint_t i;

    for (i = 0; i < len; i ++)
	dest[i] = src[i] ^ jwifi_arcfour_byte(ctx);
}

void jwifi_arcfour_encrypt(jwifi_arcfour_t *ctx, uint8_t *dest, uint8_t *src,
    uint_t len)
{
    uint_t i;

    for (i = 0; i < len; i ++)
	dest[i] = src[i] ^ jwifi_arcfour_byte(ctx);
}

