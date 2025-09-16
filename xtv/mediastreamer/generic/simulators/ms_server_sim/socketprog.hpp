#ifndef _SOCKET_PROG_HPP_
#define _SOCKET_PROG_HPP_

typedef void* (*CONNECTION_CB)(
    void* arg);

class SocketAPI{
    int m_socket_fd;
    int m_listen_sock_fd;
public:
    /*Ctor , receives IP/Port */
    SocketAPI(CONNECTION_CB cb, char *port = "3490",char *i_ip ="10.63.3.206");

    static int sendOverTheNet(int socket_fd, char *i_buf,int i_len);
    static int recvFromNet(int socket_fd, char *i_buf,int i_len);
    /*Dtor, close the socket implicitly*/
    virtual ~SocketAPI(); 
};
#endif
