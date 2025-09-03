/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_TKIP_H_INCLUDED_
#define _JWIFI_TKIP_H_INCLUDED_

void jwifi_tkip_init(uint8_t key_id, uint8_t *tsc, uint32_t *iv16, 
    uint32_t *iv32);

#endif
