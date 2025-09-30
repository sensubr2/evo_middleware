/*
	x509cert.h
	Copyright(c) 1996-2004 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /Work/harp/v2xx/package/slim/slim/package/app/x509cert.h 10    04/02/17 11:32 Sekine $ */

/*!
*	\file x509cert.h
*	\brief X509Cert.h
*/

#ifndef SLIM_X509CERT_H
#define SLIM_X509CERT_H

#include <slim/ssl/cert.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign1_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign2_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign3_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign4_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign5_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign6_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign7_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign8_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign9_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign10_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign11_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_VeriSign12_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Entrust0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Entrust1_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Entrust2_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Thawte0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Thawte1_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Baltimore0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_Baltimore1_Info;
extern SLIM_ROM	TCertListImportInfo cSlim_X509_Baltimore2_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_GeoTrust0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_GeoTrust1_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_GeoTrust2_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_SECOM0_Info;
extern SLIM_ROM TCertListImportInfo cSlim_X509_SECOM1_Info;

#define X509CERT_INFO_VERISIGN_CLASS1		&cSlim_X509_VeriSign0_Info
#define X509CERT_INFO_VERISIGN_CLASS2		&cSlim_X509_VeriSign1_Info
#define X509CERT_INFO_VERISIGN_CLASS3		&cSlim_X509_VeriSign2_Info
#define X509CERT_INFO_VERISIGN_SECURESERVER	&cSlim_X509_VeriSign3_Info
#define X509CERT_INFO_VERISIGN_TIMESTAMPCA	&cSlim_X509_VeriSign4_Info
#define X509CERT_INFO_VERISIGN_CLASS1G2		&cSlim_X509_VeriSign5_Info
#define X509CERT_INFO_VERISIGN_CLASS2G2		&cSlim_X509_VeriSign6_Info
#define X509CERT_INFO_VERISIGN_CLASS3G2		&cSlim_X509_VeriSign7_Info
#define X509CERT_INFO_VERISIGN_CLASS4G2		&cSlim_X509_VeriSign8_Info
#define X509CERT_INFO_VERISIGN_CLASS1G3		&cSlim_X509_VeriSign9_Info
#define X509CERT_INFO_VERISIGN_CLASS2G3		&cSlim_X509_VeriSign10_Info
#define X509CERT_INFO_VERISIGN_CLASS3G3		&cSlim_X509_VeriSign11_Info
#define X509CERT_INFO_VERISIGN_CLASS4G3		&cSlim_X509_VeriSign12_Info
#define X509CERT_INFO_ENTRUST_2048			&cSlim_X509_Entrust0_Info
#define X509CERT_INFO_ENTRUST_SSLCPS		&cSlim_X509_Entrust1_Info
#define X509CERT_INFO_ENTRUST_CPS			&cSlim_X509_Entrust2_Info
#define X509CERT_INFO_THAWTE				&cSlim_X509_Thawte0_Info
#define X509CERT_INFO_THAWTE_PREMIUM		&cSlim_X509_Thawte1_Info
#define X509CERT_INFO_BALTIMORE_GLOBAL		&cSlim_X509_Baltimore0_Info
#define X509CERT_INFO_BALTIMORE				&cSlim_X509_Baltimore1_Info
#define X509CERT_INFO_BALTIMORE_CYBERTRUST		&cSlim_X509_Baltimore2_Info
#define X509CERT_INFO_GEOTRUST_GLOBALEBUSINESS	&cSlim_X509_GeoTrust0_Info
#define X509CERT_INFO_GEOTRUST_EBUSINESS		&cSlim_X509_GeoTrust1_Info
#define X509CERT_INFO_GEOTRUST_GLOBAL			&cSlim_X509_GeoTrust2_Info
#define X509CERT_INFO_SECOM_CLASS1              &cSlim_X509_SECOM0_Info
#define X509CERT_INFO_SECOM_ROOTCA1             &cSlim_X509_SECOM1_Info

#ifdef SLIM_CONFIG_SSL_DEBUG
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_512_RootCA_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_1024_RootCA_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_2048_RootCA_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_512_Client_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_1024_Client_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_Proto_test_2048_Client_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_DCM_512_sha1_RootCA_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_DCM_1024_sha1_RootCA_Experimental_Info;
extern SLIM_ROM TCertListImportInfo cSlim_DCM_2048_sha1_RootCA_Experimental_Info;

#define PROTO_TEST_512_ROOTCA_EXPERIMENTAL	&cSlim_Proto_test_512_RootCA_Experimental_Info
#define PROTO_TEST_1024_ROOTCA_EXPERIMENTAL	&cSlim_Proto_test_1024_RootCA_Experimental_Info
#define PROTO_TEST_2048_ROOTCA_EXPERIMENTAL	&cSlim_Proto_test_2048_RootCA_Experimental_Info
#define PROTO_TEST_512_CLIENT_EXPERIMENTAL	&cSlim_Proto_test_512_Client_Experimental_Info
#define PROTO_TEST_1024_CLIENT_EXPERIMENTAL	&cSlim_Proto_test_1024_Client_Experimental_Info
#define PROTO_TEST_2048_CLIENT_EXPERIMENTAL	&cSlim_Proto_test_2048_Client_Experimental_Info
#define DCM_512_ROOTCA_EXPERIMENTAL		&cSlim_DCM_512_sha1_RootCA_Experimental_Info
#define DCM_1024_ROOTCA_EXPERIMENTAL	&cSlim_DCM_1024_sha1_RootCA_Experimental_Info
#define DCM_2048_ROOTCA_EXPERIMENTAL	&cSlim_DCM_2048_sha1_RootCA_Experimental_Info
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_X509CERT_H */
