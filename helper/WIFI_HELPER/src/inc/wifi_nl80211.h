#ifndef _WIFI_NL_H_
#define _WIFI_NL_H_


#ifdef __cplusplus
extern "C"
{
#endif


#include "nds/xwifi.h"
#include "wifi_handler.h"
#include "wifi_manager.h"
#include "wifi_nl_comm.h"
#include "wifi_ieee80211.h"




typedef struct wifi_key_info
{
	uint8_t keyIndex;
	uint32_t cipher;
	uint8_t *key;
	int keyLength;
	uint8_t *keySeq;
	uint8_t keySeqLength;
	uint8_t flags;
	uint8_t *mac;
}WifiSetKeyInfo;


extern WifiConfigOps *wifi_cfg_initialize(int priority);

extern void wifi_cfg_associate_with_ap(char *interfaceName);
extern void wifi_cfg_associated_with_ap(char *interfaceName);
extern void wifi_cfg_authenticate_with_ap(char *interfaceName);
extern void wifi_cfg_do_nothing(char *interfaceName);
extern void wifi_cfg_disassociate(char *interfaceName);

#ifdef __cplusplus
}
#endif
#endif


/*
he Status Code ?eld is used in a response management frame to
> > > indicate the success or failure of a requested operation. The length
> > > of the Status Code ?eld is 2 octets. If an operation is successful,
> > > then the status code is set to 0. If an operation results in failure,
> > > the status code indicates a failure cause. The failure cause codes are
> > > de?ned in Table 19.
> > >
> > > Table 19—Status codes
> > >
> > >          Status code    Meaning
> > >                 0       Successful
> > >                 1       Unspeci?ed failure
> > >               2–9       Reserved
> > >                10       Cannot support all requested capabilities in the Capability Information ?eld
> > >                11       Reassociation denied due to inability to con?rm that association exists
> > >                12       Association denied due to reason outside the scope of this standard
> > >                13       Responding station does not support the speci?ed authentication algorithm
> > >                14       Received an Authentication frame with authentication transaction sequence number
> > >                         out of expected sequence
> > >                15       Authentication rejected because of challenge failure
> > >                16       Authentication rejected due to timeout waiting for next frame in sequence
> > >                17       Association denied because AP is unable to handle additional associated stations
> > >                18       Association denied due to requesting station not supporting all of the data rates in the
> > >                         BSSBasicRateSet parameter
> > >           19–65 535     Reserved
> > >
> > > So the status code response being seen are in the "Reserved" range.
> > >
> > > I suppose that "Reserved" range is manufacturer specific?
> > >
> > > If so, what could be the meaning for status codes 4 in association
> > > response from Linksys WRT54G and status code 3 in reponse from "unknown
> > > vendor at neighbour".
> > >
> > > Some recent driver change could be causing it, should try an older build.
> > >
> > > Useful datapoint is that it used to work before with exact same AP!
*/

