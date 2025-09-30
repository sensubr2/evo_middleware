SLIM SSL library package Ver 1.00	2001/5/27	ACCESS CO., LTD.


1. Copyright notice

All rights are reserved by ACCESS CO., LTD., whether the whole or part
of the source code and documents including any modifications.


2. Overview

This package provides SSL library of SLIM (Suite of Lightweight
Internet Modules), which is the core library of ACCESS internet micro
browser NetFront 3.

SLIM library provides portablity to any CPU architecture and any C
compiler as much as possible. Because it is written in ANSI C and has
its own C library minimum set by itself. Target dependent functions
(such as network, system time) are separated as the "peer" functions. 
The only task for porting is defining basic data types and re-writing 
peer functions for the target platform.


3. Porting guide

The typical porting step is described as below.

  1. re-write config.h of basic type definition for the target.
  2. write glue code of the peer functions for the target.
     API specification of the peer functions are defined in API
     reference, and the APIs are very similar to the general C library. 


3. Sample program

Sample program is written in WIN32 Microsoft Visual C++ 6.0.
Peer funcions for WIN32 are also provided.
It can demonstrate sending simple HTTP1.0 GET method over SSL
connection, and receiving response using SLIM SSL library.


4. Function description, API reference

Please see, attached API reference document.


5. File list

<package>	: package directory. this package.
| 
+-<document>	: API reference document directory. 
| |
| +- contents.html
| +- 0001.html
| +- 0002.html
| +- 0003.html
| +- 0004.html
| +- 0005.html
| +- 0006.html
| 
+-<libslim>	: slim library directory.
| |
| +-<clib>	: standard C library directory.
| | |
| | +- slim_clib.c
| | +- slim_clib_memxxx.c
| | +- slim_clib_numeric.c
| | +- slim_clib_strxxx.c
| | +- slim_clib_time.c  
| |
| +-<math>	: math library directory.
| | |
| | +- slim_bignum.c
| | +- slim_bignum_64.c
| | +- slim_bignum_addsub.c
| | +- slim_bignum_divmod.c
| | +- slim_bignum_expmod.c
| | +- slim_bignum_mulshift.c
| |
| +-<memory>	: memory management library directory.
|   |
|   +- slim_memory.c
|
+-<libcrypt>	: cryptographic library directory.
| |
| +- slim_crypt_des.c
| +- slim_crypt_md2.c
| +- slim_crypt_md5.c
| +- slim_crypt_random.c
| +- slim_crypt_rc2.c  
| +- slim_crypt_rc4.c
| +- slim_crypt_rsa.c
| +- slim_crypt_shs1.c
|
+-<libssl>	: SSL library directory.
| |
| +-<cert>	: X509 certificate library directory.
| | |
| | +- slim_cert.c
| | +- slim_cert_ber.c
| | +- slim_cert_db.c
| | +- slim_cert_memdbs.c
| | +- slim_cert_romdbs.c
| |
| +-<proto>	: SSL protocol library directory.
| | |
| | +- slim_ssl.c
| | +- slim_ssl_cipher.c
| | +- slim_ssl_client.c
| | +- slim_ssl_client2.c
| | +- slim_ssl_client3.c
| | +- slim_ssl_message2.c
| | +- slim_ssl_message3.c
| | +- slim_ssl_packet.c
| | +- slim_ssl_record2.c
| | +- slim_ssl_record3.c
| | +- slim_ssl_rw.c
| | +- slim_ssl_testcert.c
| | +- slim_ssl_tls.c
|
+-<slim>	: SLIM include file directory.
| |
| +-<config>	: configuration include file directory.
| | |
| | +- config.h
| |
| +-<basis>	: libslim include file directory.
| | |
| | +- base.h
| | +- bignum.h
| | +- clib.h
| | +- from.h
| | +- memory.h
| | +- peer.h
| |
| +-<crypt>	: libcrypt include file directory.
| | |
| | +- crypt.h
| |
| +-<ssl>	: libssl include file directory.
| | |
| | +- cert.h
| | +- ssl.h
| | 
| +- libcore.h
| +- slim.h
| 
+-<test>	: sample test code and peer functions for WIN32
  |
  +- readme.doc	: this file
  +- libslim.dsp
  +- libcrypt.dsp
  +- libssl.dsp
  +- test.dsp
  +- package.dsw
  +- StdAfx.cpp
  +- StdAfx.h
  +- slim_peer_net.c
  +- slim_peer_system.c
  +- slim_peer_time.c
  +- slim_peer_debug.c
  +- test.cpp

