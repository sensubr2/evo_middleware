#ifndef _WIFI_DH_H_
#define _WIFI_DH_H_

#include <net/if.h>
#include "nds/xwifi.h"

#define WIFI_WPS_DH_G5_LENGTH   192


/**
*   @brief Diffie Hellman data
*/
typedef struct wifi_dh_data
{
    int length; /* length of the data */
    uint8_t *data;  /* diffie hellman data */    
}WifiDHData;



extern int wifi_dh_generate_private_key(WifiDHData *privatekey);


/**
*   @brief This function generates the Diffie Helman Key from the private key, generator and prime and stores in the out parameter dhKey.
*          *
*   @param[in] privateKey - The private key which we will be used as the power
*   @param[in] generator - The generator which will be used as the base
*   @param[in] prime    - the prime which will be used as the modulus
*   @param[out] dhKey   - The generated dh key will be stored in this parameter. The caller has to allocate memory for this before calling
*   @return returns 0 on success, -1 on failure
*/

extern int wifi_dh_generate_dh_key(int group,WifiDHData *privatekey,WifiDHData *generator,WifiDHData *dhKey);


#endif /* _WIFIDH_H_ */
/*end of file */


