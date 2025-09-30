#include <stdio.h>
#include <unistd.h>
#include <errno.h>

#include "panmw.h"

#define MK_ATTR(attr, type, val) {attr, { .dt = PAN_DATATYPE_##type , { .type = val }}}
#define MK_ATTR_S(attr, val) MK_ATTR(attr, string, val)
#define MK_ATTR_U(attr, val) MK_ATTR(attr, uint32, val)


int main(int argc, char *argv[])
{
    PANMW_ATTRIB_T attr[] = {
		MK_ATTR_S(PANMW_ATTR_CODE_S_ROOTFS, "/"),
        MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR, "/NDS/config"),
        MK_ATTR_S(PANMW_ATTR_CODE_S_CFG_FILE, ""),
        MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY, 5),
        MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__STACKSIZE, 32768),
        MK_ATTR_U(PANMW_ATTR_CODE_U_SAMPLER__INTERVAL, 60),
        MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, "http://10.63.3.64:4444/acs"),
        MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, "eric"),
        MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, "eric"),
        MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__CA_CERT_FILE, "/NDS/config/cert.pem"), 
        MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP_PERIODIC_INFORM__ENABLED, 1),
        MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP_PERIODIC_INFORM__INTERVAL, 120)
    };
    PANMW_M2P_PanInit(attr, sizeof(attr)/sizeof(attr[0]));
		sleep(5);
		for (;;) {
			sleep(2);
		}

	return 0;
}



