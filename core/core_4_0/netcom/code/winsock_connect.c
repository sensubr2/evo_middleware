#include <WinSock2.h>

int connect_win_hack(char *addr_to_connect, int socket, unsigned short port)
{
    struct sockaddr_in clientService;

    if(INVALID_SOCKET != socket)
    {
        clientService.sin_family = AF_INET;
        clientService.sin_addr.s_addr = inet_addr(addr_to_connect);
        clientService.sin_port = htons(port);
        if (0 == connect( socket, (struct sockaddr *) &clientService, 
                    sizeof(clientService)))
        {
            return 0;
        }
    }

    return 1;
}
