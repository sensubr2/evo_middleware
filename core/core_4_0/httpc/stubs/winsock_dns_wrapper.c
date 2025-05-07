
#include <WinSock2.h>

__inline void extract_ip_from_hostent(char resolved_data[][129], int max_array_size, struct hostent *host, int *count)
{
	struct in_addr **addr_list;
	addr_list = (struct in_addr **)(host->h_addr_list);
	while ((host->h_addr_list[*count] != NULL) && (*count < max_array_size))
	{
		strcpy((char *)resolved_data[*count],inet_ntoa(*addr_list[*count]));
		*count++;
	}
}
int gethostbyname_wrapper(char *fqdn, int *count, char resolved_data[][129], int max_array_size, int *address_type)
{
	struct hostent *host = NULL;
	
	*count = 0;
	host = gethostbyname((const char *)fqdn);

	if (NULL != host)
	{
		extract_ip_from_hostent(resolved_data, max_array_size, host, count);
		*address_type = host->h_addrtype;
		return 0;
	}

	return 1;
}

