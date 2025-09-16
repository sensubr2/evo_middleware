GSOAP=../gsoap/soapcpp2
SOAPH=../gsoap/stdsoap2.h
SOAPC=../gsoap/stdsoap2.c
SOAPCPP=../gsoap/stdsoap2.cpp
CC=gcc
CPP=g++
LIBS=
COFLAGS=-O2
CWFLAGS=-Wall
CIFLAGS=-Igsoap
CMFLAGS=
CFLAGS= $(CWFLAGS) $(COFLAGS) $(CIFLAGS) $(CMFLAGS)
all:		msl_server
wsdl:
		$(GSOAP) -c msl.h
msl_server:	msl.h msl_server.c $(SOAPH) $(SOAPC)
		$(GSOAP) -c msl.h
		$(CC) $(CFLAGS) -o msl_server msl_server.c soapC.c soapServer.c $(SOAPC) -lm $(LIBS)
clean:
		rm -f *.o soapH.h soapStub.h soapC.cpp soapC.c soapServer.cpp soapServer.c soap*Proxy.h
distclean:
		rm -f *.o *.wsdl *.xsd *.xml *.nsmap *.log soapH.h soapStub.h soapC.cpp soapC.c  soapServer.cpp soapServer.c soap*Proxy.h  msl_server
