#include "vws_common.h"


typedef struct
{
  char                              httpserver_ipaddr[16];          /** @brief HTTP server IP address */
  uint32_t                          httpserver_portnum;             /** @brief HTTP server port number */
  char                              base_uri[100];                  /** @brief VWSC RESTful URI */

  char                              https_server_ipaddr[16];        /** @brief HTTPS server IP address */
  uint32_t                          https_server_portnum;           /** @brief HTTPS server port number */
  char                              https_server_realm[100];        /** @brief HTTPS server Realm */
  char                              https_server_user[100];         /** @brief HTTPS server Username */
  char                              https_server_passwd[100];       /** @brief HTTPS server Password */

  char                              sgwserver_ipaddr[80];           /** @brief SGW server IP address */
  uint32_t                          sgwserver_portnum;              /** @brief SGW server port number */
  char                              sgw_security_scheme[25];        /** @brief SGW  security scheme */

} VWSC_API_Ctxt_t;

VWSC_API_Ctxt_t  VWSC_API_Ctxt;      /** @brief VWSC Internal Context */

SYSTEM_STATUS VWS_Init(void)
{
    return VWS_STATUS_OK;
}

