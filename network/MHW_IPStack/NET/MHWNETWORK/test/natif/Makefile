# Program:	MTEST Makefile
#
# Author:	L.Elalem
#
# Date:		
# Last Edited:	
#

CC = gcc
CFLAGS = -I. -g -Wunused

# sur linux ce n'est pas necessaire, solaris si
# LDFLAGS = -lsocket -lnsl

MYEXEC=net_client_tcp  net_client_http net_client_udp  net_server_tcp  net_server_udp net_client_tcp_bench net_server_tcp_bench net_server_rate

all:	$(MYEXEC)

net_client_tcp : net_client_tcp.o
	$(CC) $(CFLAGS) -o net_client_tcp net_client_tcp.o $(LDFLAGS)

net_client_http : net_client_http.o
	$(CC) $(CFLAGS) -o net_client_http net_client_http.o $(LDFLAGS)

net_server_tcp : net_server_tcp.o
	$(CC) $(CFLAGS) -o net_server_tcp net_server_tcp.o $(LDFLAGS)

net_server_rate : net_server_rate.o
	$(CC) $(CFLAGS) -o net_server_rate net_server_rate.o $(LDFLAGS)

net_client_tcp_bench : net_client_tcp_bench.o
	$(CC) $(CFLAGS) -o net_client_tcp_bench net_client_tcp_bench.o $(LDFLAGS)

net_server_tcp_bench : net_server_tcp_bench.o
	$(CC) $(CFLAGS) -o net_server_tcp_bench net_server_tcp_bench.o $(LDFLAGS)
	cp net_server_tcp_bench $(HOME)
net_client_udp : net_client_udp.o
	$(CC) $(CFLAGS) -o net_client_udp net_client_udp.o $(LDFLAGS)

net_server_udp : net_server_udp.o
	$(CC) $(CFLAGS) -o net_server_udp net_server_udp.o $(LDFLAGS)

clean:
	rm -f *.o $(MYEXEC) *~ || true
