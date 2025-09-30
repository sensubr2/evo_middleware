
#ifndef __TRECK_DNS_RESOLUTION_H__
#define __TRECK_DNS_RESOLUTION_H__

typedef struct _http_async_dns_query
{
  DNS_RESP_CB dns_resp_callback; /* input */
  unsigned long *dns_handle; /* output */
}HTTP_ASYNC_DNS_QUERY;


SHORT HttpGetHostByNameAsync(BYTE* name,HTTP_ASYNC_DNS_QUERY* http_async_dns_query);

#endif

