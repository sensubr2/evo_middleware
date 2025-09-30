/*
	slim_token_a1oid0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/ssl/a1oid.h>

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_ASN1

SLIM_ROM slim_char cSlim_TokenName_A1OID[] = {
	 85,  4, 41, 85,  4,  4, 85,  4, 42, 85,  4, 43, 85,  4, 44, 85,
	  4,  3, 85,  4,  7, 85,  4,  8, 85,  4, 10, 85,  4, 11, 85,  4,
	 12, 85,  4, 46, 85,  4,  6, 85,  4,  5, 85,  4, 65,  9,146, 38,
	137,147,242, 44,100,  1, 25, 85, 29,  9, 85, 29, 14, 85, 29, 15,
	 85, 29, 16, 85, 29, 17, 85, 29, 18, 85, 29, 19, 85, 29, 20, 85,
	 29, 21, 85, 29, 24, 85, 29, 27, 85, 29, 28, 85, 29, 29, 85, 29,
	 30, 85, 29, 31, 85, 29, 32, 85, 29, 33, 85, 29, 35, 85, 29, 36,
	 85, 29, 37, 85, 29, 46, 85, 29, 54, 43,  6,  1,  5,  5,  7,  1,
	  1, 43,  6,  1,  5,  5,  7,  1, 11, 43,  6,  1,  5,  5,  7, 48,
	  1, 43,  6,  1,  5,  5,  7, 48,  2, 43,  6,  1,  5,  5,  7, 48,
	  3, 43,  6,  1,  5,  5,  7, 48,  5, 42,134, 72,134,247, 13,  1,
	  1,  1, 42,134, 72,134,247, 13,  1,  1,  2, 42,134, 72,134,247,
	 13,  1,  1,  4, 42,134, 72,134,247, 13,  1,  1,  5, 43, 14,  3,
	  2, 26, 42,134, 72,134,247, 13,  2,  2, 42,134, 72,134,247, 13,
	  2,  5, 42,134, 72,134,247, 13,  1,  9,  1, 42,134, 72,134,247,
	 13,  1,  9,  3, 42,134, 72,134,247, 13,  1,  9,  4, 42,134, 72,
	134,247, 13,  1,  9,  5, 42,134, 72,134,247, 13,  1,  9, 20, 42,
	134, 72,134,247, 13,  1,  9, 21, 42,134, 72,134,247, 13,  1,  9,
	  3, 42,134, 72,134,247, 13,  1,  9,  4, 43, 14,  3,  2, 29,
#ifdef SLIM_CONFIG_USE_PKCS12
	 42,134, 72,134,247, 13,  1, 12,  1,  1, 42,134, 72,134,247, 13,
	  1, 12,  1,  2, 42,134, 72,134,247, 13,  1, 12,  1,  3, 42,134,
	 72,134,247, 13,  1, 12,  1,  4, 42,134, 72,134,247, 13,  1, 12,
	  1,  5, 42,134, 72,134,247, 13,  1, 12,  1,  6, 42,134, 72,134,
	247, 13,  1, 12, 10,  1,  1, 42,134, 72,134,247, 13,  1, 12, 10,
	  1,  2, 42,134, 72,134,247, 13,  1, 12, 10,  1,  3, 42,134, 72,
	134,247, 13,  1, 12, 10,  1,  4, 42,134, 72,134,247, 13,  1, 12,
	 10,  1,  5, 42,134, 72,134,247, 13,  1, 12, 10,  1,  6, 42,134,
	 72,134,247, 13,  1,  9, 22,  1, 42,134, 72,134,247, 13,  1,  9,
	 22,  2, 42,134, 72,134,247, 13,  1,  9, 23,  1,
#endif /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
	 42,134, 72,134,247, 13,  1,  5,  1, 42,134, 72,134,247, 13,  1,
	  5,  3, 42,134, 72,134,247, 13,  1,  5,  4, 42,134, 72,134,247,
	 13,  1,  5,  6, 42,134, 72,134,247, 13,  1,  5, 10, 42,134, 72,
	134,247, 13,  1,  5, 11,
#endif /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	 42,134, 72,134,247, 13,  1,  7,  1, 42,134, 72,134,247, 13,  1,
	  7,  2, 42,134, 72,134,247, 13,  1,  7,  3, 42,134, 72,134,247,
	 13,  1,  7,  4, 42,134, 72,134,247, 13,  1,  7,  5, 42,134, 72,
	134,247, 13,  1,  7,  6,
#endif /* SLIM_CONFIG_USE_PKCS7 */
};

SLIM_ROM TASN1OIDInfo cSlim_Token_A1OID[] = {
{ { SLIM_TKOFF_A1OID_id_at_name, 50543, SLIM_TKID_A1OID_id_ad_timeStamping, SLIM_TKID_A1OID_id_at_name, SLIM_TKLEN_A1OID_id_at_name },
	SLIM_X509_X520Name },
{ { SLIM_TKOFF_A1OID_id_at_surname, 26532, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_safeContentsBag
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_at_surname, SLIM_TKLEN_A1OID_id_at_surname },
	SLIM_X509_X520Name },
{ { SLIM_TKOFF_A1OID_id_at_givenName, 37022, SLIM_TKID_A1OID_id_at_orgName, SLIM_TKID_A1OID_id_at_givenName, SLIM_TKLEN_A1OID_id_at_givenName },
	SLIM_X509_X520Name },
{ { SLIM_TKOFF_A1OID_id_at_initials, 23501, SLIM_TKID_A1OID_id_at_orgUnitName, SLIM_TKID_A1OID_id_at_initials, SLIM_TKLEN_A1OID_id_at_initials },
	SLIM_X509_X520Name },
{ { SLIM_TKOFF_A1OID_id_at_generationQualifier, 9980, SLIM_TKID_A1OID_id_at_title, SLIM_TKID_A1OID_id_at_generationQualifier, SLIM_TKLEN_A1OID_id_at_generationQualifier },
	SLIM_X509_X520Name },
{ { SLIM_TKOFF_A1OID_id_at_commonName, 40053, SLIM_TKID_A1OID_id_ce_extKeyUsage, SLIM_TKID_A1OID_id_at_commonName, SLIM_TKLEN_A1OID_id_at_commonName },
	SLIM_X509_X520CommonName },
{ { SLIM_TKOFF_A1OID_id_at_localityName, 51505, SLIM_TKID_A1OID_id_ce_subjectDirectoryAttributes, SLIM_TKID_A1OID_id_at_localityName, SLIM_TKLEN_A1OID_id_at_localityName },
	SLIM_X509_X520LocalityName },
{ { SLIM_TKOFF_A1OID_id_at_stateOrProvinceName, 37984, SLIM_TKID_A1OID_id_ad_caIssuers, SLIM_TKID_A1OID_id_at_stateOrProvinceName, SLIM_TKLEN_A1OID_id_at_stateOrProvinceName },
	SLIM_X509_X520StateOrProvinceName },
{ { SLIM_TKOFF_A1OID_id_at_orgName, 10942, SLIM_TKID_A1OID_id_pe_authorityInfoAccess, SLIM_TKID_A1OID_id_at_orgName, SLIM_TKLEN_A1OID_id_at_orgName },
	SLIM_X509_X520OrganizationName },
{ { SLIM_TKOFF_A1OID_id_at_orgUnitName, 62957, SLIM_TKID_A1OID_id_ad_caRepository, SLIM_TKID_A1OID_id_at_orgUnitName, SLIM_TKLEN_A1OID_id_at_orgUnitName },
	SLIM_X509_X520OrganizationalUnitName },
{ { SLIM_TKOFF_A1OID_id_at_title, 49436, SLIM_TKID_A1OID_id_ce_subjectKeyIdentifier, SLIM_TKID_A1OID_id_at_title, SLIM_TKLEN_A1OID_id_at_title },
	SLIM_X509_X520Title },
{ { SLIM_TKOFF_A1OID_id_at_dnQualifier, 48474, SLIM_TKID_A1OID_id_ce_privateKeyUsagePeriod, SLIM_TKID_A1OID_id_at_dnQualifier, SLIM_TKLEN_A1OID_id_at_dnQualifier },
	SLIM_X509_X520dnQualifier },
{ { SLIM_TKOFF_A1OID_id_at_countryName, 65026, SLIM_TKID_A1OID_id_sha1, SLIM_TKID_A1OID_id_at_countryName, SLIM_TKLEN_A1OID_id_at_countryName },
	SLIM_X509_X520CountryName },
{ { SLIM_TKOFF_A1OID_id_at_serialNumber, 13011, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_at_serialNumber, SLIM_TKLEN_A1OID_id_at_serialNumber },
	SLIM_X509_X520SerialNumber },
{ { SLIM_TKOFF_A1OID_id_at_pseudonym, 53719, SLIM_TKID_A1OID_id_ce_authorityKeyIdentifier, SLIM_TKID_A1OID_id_at_pseudonym, SLIM_TKLEN_A1OID_id_at_pseudonym },
	SLIM_X509_X520Pseudonym },
{ { SLIM_TKOFF_A1OID_id_domainComponent, 7719, SLIM_TKID_A1OID_id_ce_basicConstraints, SLIM_TKID_A1OID_id_domainComponent, SLIM_TKLEN_A1OID_id_domainComponent },
	SLIM_X509_DomainComponent },
{ { SLIM_TKOFF_A1OID_id_ce_subjectDirectoryAttributes, 23057, SLIM_TKID_A1OID_id_ad_ocsp, SLIM_TKID_A1OID_id_ce_subjectDirectoryAttributes, SLIM_TKLEN_A1OID_id_ce_subjectDirectoryAttributes },
	SLIM_X509_SubjectDirectoryAttributes },
{ { SLIM_TKOFF_A1OID_id_ce_subjectKeyIdentifier, 20988, SLIM_TKID_A1OID_id_ce_freshestCRL, SLIM_TKID_A1OID_id_ce_subjectKeyIdentifier, SLIM_TKLEN_A1OID_id_ce_subjectKeyIdentifier },
	SLIM_X509_SubjectKeyIdentifier },
{ { SLIM_TKOFF_A1OID_id_ce_keyUsage, 7467, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_ce_keyUsage, SLIM_TKLEN_A1OID_id_ce_keyUsage },
	SLIM_X509_KeyUsage },
{ { SLIM_TKOFF_A1OID_id_ce_privateKeyUsagePeriod, 59482, SLIM_TKID_A1OID_pkcs_9_at_friendlyName, SLIM_TKID_A1OID_id_ce_privateKeyUsagePeriod, SLIM_TKLEN_A1OID_id_ce_privateKeyUsagePeriod },
	SLIM_X509_PrivateKeyUsagePeriod },
{ { SLIM_TKOFF_A1OID_id_ce_subjectAltName, 45961, SLIM_TKID_A1OID_pkcs_9_at_localKeyId, SLIM_TKID_A1OID_id_ce_subjectAltName, SLIM_TKLEN_A1OID_id_ce_subjectAltName },
	SLIM_X509_SubjectAltName },
{ { SLIM_TKOFF_A1OID_id_ce_issuerAltName, 32440, SLIM_TKID_A1OID_id_md2, SLIM_TKID_A1OID_id_ce_issuerAltName, SLIM_TKLEN_A1OID_id_ce_issuerAltName },
	SLIM_X509_IssuerAltName },
{ { SLIM_TKOFF_A1OID_id_ce_basicConstraints, 18919, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_128BitRC4
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_basicConstraints, SLIM_TKLEN_A1OID_id_ce_basicConstraints },
	SLIM_X509_BasicConstraints },
{ { SLIM_TKOFF_A1OID_id_ce_cRLNumber, 5398, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_40BitRC4
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_cRLNumber, SLIM_TKLEN_A1OID_id_ce_cRLNumber },
	SLIM_X509_CRLNumber },
{ { SLIM_TKOFF_A1OID_id_ce_cRLReason, 57413, SLIM_TKID_A1OID_id_md5, SLIM_TKID_A1OID_id_ce_cRLReason, SLIM_TKLEN_A1OID_id_ce_cRLReason },
	SLIM_X509_CRLReason },
{ { SLIM_TKOFF_A1OID_id_ce_invalidityDate, 16850, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_40BitRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_invalidityDate, SLIM_TKLEN_A1OID_id_ce_invalidityDate },
	SLIM_X509_InvalidityDate },
{ { SLIM_TKOFF_A1OID_id_ce_deltaCRLIndicator, 41823, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_ce_deltaCRLIndicator, SLIM_TKLEN_A1OID_id_ce_deltaCRLIndicator },
	SLIM_X509_BaseCRLNumber },
{ { SLIM_TKOFF_A1OID_id_ce_issuingDistributionPoint, 28302, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_ce_issuingDistributionPoint, SLIM_TKLEN_A1OID_id_ce_issuingDistributionPoint },
	SLIM_X509_IssuingDistributionPoint },
{ { SLIM_TKOFF_A1OID_id_ce_certificateIssuer, 14781, SLIM_TKID_A1OID_pkcs_9_1_at_emailAddress, SLIM_TKID_A1OID_id_ce_certificateIssuer, SLIM_TKLEN_A1OID_id_ce_certificateIssuer },
	SLIM_X509_CertificateIssuer },
{ { SLIM_TKOFF_A1OID_id_ce_nameConstraints, 1260, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_data
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_id_ce_nameConstraints, SLIM_TKLEN_A1OID_id_ce_nameConstraints },
	SLIM_X509_NameConstraints },
{ { SLIM_TKOFF_A1OID_id_ce_cRLDistributionPoints, 53275, SLIM_TKID_A1OID_pkcs_9_3_at_contentType, SLIM_TKID_A1OID_id_ce_cRLDistributionPoints, SLIM_TKLEN_A1OID_id_ce_cRLDistributionPoints },
	SLIM_X509_CRLDistributionPoints },
{ { SLIM_TKOFF_A1OID_id_ce_certificatePolicies, 39754, SLIM_TKID_A1OID_pkcs_9_4_at_messageDigest, SLIM_TKID_A1OID_id_ce_certificatePolicies, SLIM_TKLEN_A1OID_id_ce_certificatePolicies },
	SLIM_X509_CertificatePolicies },
{ { SLIM_TKOFF_A1OID_id_ce_policyMappings, 26233, SLIM_TKID_A1OID_pkcs_9_5_at_signingTime, SLIM_TKID_A1OID_id_ce_policyMappings, SLIM_TKLEN_A1OID_id_ce_policyMappings },
	SLIM_X509_PolicyMappings },
{ { SLIM_TKOFF_A1OID_id_ce_authorityKeyIdentifier, 64727, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_certBag
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_encryptedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_authorityKeyIdentifier, SLIM_TKLEN_A1OID_id_ce_authorityKeyIdentifier },
	SLIM_X509_AuthorityKeyIdentifier },
{ { SLIM_TKOFF_A1OID_id_ce_policyConstraints, 51206, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_crlBag
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS5 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_policyConstraints, SLIM_TKLEN_A1OID_id_ce_policyConstraints },
	SLIM_X509_PolicyConstraints },
{ { SLIM_TKOFF_A1OID_id_ce_extKeyUsage, 37685, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_secretBag
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_ce_extKeyUsage, SLIM_TKLEN_A1OID_id_ce_extKeyUsage },
	SLIM_X509_ExtKeyUsageSyntax },
{ { SLIM_TKOFF_A1OID_id_ce_freshestCRL, 47068, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_ce_freshestCRL, SLIM_TKLEN_A1OID_id_ce_freshestCRL },
	SLIM_X509_FreshestCRL },
{ { SLIM_TKOFF_A1OID_id_ce_inhibitAnyPolicy, 4436, SLIM_TKID_A1OID_id_pe_subjectInfoAccess, SLIM_TKID_A1OID_id_ce_inhibitAnyPolicy, SLIM_TKLEN_A1OID_id_ce_inhibitAnyPolicy },
	SLIM_X509_SkipCerts },
{ { SLIM_TKOFF_A1OID_id_pe_authorityInfoAccess, 2046, SLIM_TKID_A1OID_md5WithRSAEncryption, SLIM_TKID_A1OID_id_pe_authorityInfoAccess, SLIM_TKLEN_A1OID_id_pe_authorityInfoAccess },
	SLIM_X509_AuthorityInfoAccess },
{ { SLIM_TKOFF_A1OID_id_pe_subjectInfoAccess, 63444, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_2KeyTripleDES_CBC
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_pe_subjectInfoAccess, SLIM_TKLEN_A1OID_id_pe_subjectInfoAccess },
	SLIM_X509_SubjectInfoAccess },
{ { SLIM_TKOFF_A1OID_id_ad_ocsp, 48433, SLIM_TKID_A1OID_rsaEncryption, SLIM_TKID_A1OID_id_ad_ocsp, SLIM_TKLEN_A1OID_id_ad_ocsp },
	SLIM_ASN1_UNKNOWN },
{ { SLIM_TKOFF_A1OID_id_ad_caIssuers, 34912, SLIM_TKID_A1OID_md2WithRSAEncryption, SLIM_TKID_A1OID_id_ad_caIssuers, SLIM_TKLEN_A1OID_id_ad_caIssuers },
	SLIM_ASN1_UNKNOWN },
{ { SLIM_TKOFF_A1OID_id_ad_timeStamping, 21391, SLIM_TKID_A1OID_sha_1WithRSAEncription, SLIM_TKID_A1OID_id_ad_timeStamping, SLIM_TKLEN_A1OID_id_ad_timeStamping },
	SLIM_ASN1_UNKNOWN },
{ { SLIM_TKOFF_A1OID_id_ad_caRepository, 59885, SLIM_TKID_A1OID_sha1WithRSAEncryption, SLIM_TKID_A1OID_id_ad_caRepository, SLIM_TKLEN_A1OID_id_ad_caRepository },
	SLIM_ASN1_UNKNOWN },
{ { SLIM_TKOFF_A1OID_rsaEncryption, 38449, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_11_pbeWithSHA1AndRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_rsaEncryption, SLIM_TKLEN_A1OID_rsaEncryption },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_md2WithRSAEncryption, 24928, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_md2WithRSAEncryption, SLIM_TKLEN_A1OID_md2WithRSAEncryption },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_md5WithRSAEncryption, 63422, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_md5WithRSAEncryption, SLIM_TKLEN_A1OID_md5WithRSAEncryption },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_sha1WithRSAEncryption, 49901, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_sha1WithRSAEncryption, SLIM_TKLEN_A1OID_sha1WithRSAEncryption },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_id_sha1, 42178, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_10_pbeWithSHA1AndDES_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_id_sha1, SLIM_TKLEN_A1OID_id_sha1 },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_id_md2, 7416, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_id_md2, SLIM_TKLEN_A1OID_id_md2 },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_id_md5, 32389, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_3KeyTripleDES_CBC
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_id_md5, SLIM_TKLEN_A1OID_id_md5 },
	SLIM_ASN1_NULL },
{ { SLIM_TKOFF_A1OID_pkcs_9_1_at_emailAddress, 33661, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pkcs_9_1_at_emailAddress, SLIM_TKLEN_A1OID_pkcs_9_1_at_emailAddress },
	SLIM_PKCS9_EmailAddress },
{ { SLIM_TKOFF_A1OID_pkcs_9_3_at_contentType, 6619, SLIM_TKID_A1OID_pkcs_9_at_randomNonce, SLIM_TKID_A1OID_pkcs_9_3_at_contentType, SLIM_TKLEN_A1OID_pkcs_9_3_at_contentType },
	SLIM_PKCS9_ContentType },
{ { SLIM_TKOFF_A1OID_pkcs_9_4_at_messageDigest, 58634, SLIM_TKID_A1OID_pkcs_9_at_sequenceNumber, SLIM_TKID_A1OID_pkcs_9_4_at_messageDigest, SLIM_TKLEN_A1OID_pkcs_9_4_at_messageDigest },
	SLIM_PKCS9_MessageDigest },
{ { SLIM_TKOFF_A1OID_pkcs_9_5_at_signingTime, 45113, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_keyBag
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedAndEnvelopedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_pkcs_9_5_at_signingTime, SLIM_TKLEN_A1OID_pkcs_9_5_at_signingTime },
	SLIM_PKCS9_SigningTime },
{ { SLIM_TKOFF_A1OID_pkcs_9_at_friendlyName, 38906, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_x509CRL
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_pkcs_9_at_friendlyName, SLIM_TKLEN_A1OID_pkcs_9_at_friendlyName },
	SLIM_PKCS9_FriendlyName },
{ { SLIM_TKOFF_A1OID_pkcs_9_at_localKeyId, 25385, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pkcs_9_at_localKeyId, SLIM_TKLEN_A1OID_pkcs_9_at_localKeyId },
	SLIM_PKCS9_LocalKeyId },
{ { SLIM_TKOFF_A1OID_pkcs_9_at_randomNonce, 6619, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_x509Certificate
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_pkcs_9_at_randomNonce, SLIM_TKLEN_A1OID_pkcs_9_at_randomNonce },
	SLIM_PKCS9_RandomNonce },
{ { SLIM_TKOFF_A1OID_pkcs_9_at_sequenceNumber, 58634, 
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_sdsiCertificate
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_envelopedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	, SLIM_TKID_A1OID_pkcs_9_at_sequenceNumber, SLIM_TKLEN_A1OID_pkcs_9_at_sequenceNumber },
	SLIM_PKCS9_SequenceNumber },
{ { SLIM_TKOFF_A1OID_sha_1WithRSAEncription, 1615, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_sha_1WithRSAEncription, SLIM_TKLEN_A1OID_sha_1WithRSAEncription },
	SLIM_ASN1_NULL },
#ifdef SLIM_CONFIG_USE_PKCS12
{ { SLIM_TKOFF_A1OID_pbe_SHA_128BitRC4, 61255, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_128BitRC4, SLIM_TKLEN_A1OID_pbe_SHA_128BitRC4 },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_pbe_SHA_40BitRC4, 47734, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_40BitRC4, SLIM_TKLEN_A1OID_pbe_SHA_40BitRC4 },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_pbe_SHA_3KeyTripleDES_CBC, 34213, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_3KeyTripleDES_CBC, SLIM_TKLEN_A1OID_pbe_SHA_3KeyTripleDES_CBC },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_pbe_SHA_2KeyTripleDES_CBC, 20692, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_2KeyTripleDES_CBC, SLIM_TKLEN_A1OID_pbe_SHA_2KeyTripleDES_CBC },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_pbe_SHA_128BitRC2_CBC, 7171, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_128BitRC2_CBC, SLIM_TKLEN_A1OID_pbe_SHA_128BitRC2_CBC },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_pbe_SHA_40BitRC2_CBC, 59186, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pbe_SHA_40BitRC2_CBC, SLIM_TKLEN_A1OID_pbe_SHA_40BitRC2_CBC },
	SLIM_PKCS12_PbeParams },
{ { SLIM_TKOFF_A1OID_keyBag, 65273, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedAndEnvelopedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_keyBag, SLIM_TKLEN_A1OID_keyBag },
	SLIM_PKCS12_KeyBag },
{ { SLIM_TKOFF_A1OID_pkcs8ShroudedKeyBag, 51752, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_digestedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_pkcs8ShroudedKeyBag, SLIM_TKLEN_A1OID_pkcs8ShroudedKeyBag },
	SLIM_PKCS12_ShroudedKeyBag },
{ { SLIM_TKOFF_A1OID_certBag, 38231, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_encryptedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_certBag, SLIM_TKLEN_A1OID_certBag },
	SLIM_PKCS12_CertBag },
{ { SLIM_TKOFF_A1OID_crlBag, 24710, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_crlBag, SLIM_TKLEN_A1OID_crlBag },
	SLIM_PKCS12_CRLBag },
{ { SLIM_TKOFF_A1OID_secretBag, 11189, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_secretBag, SLIM_TKLEN_A1OID_secretBag },
	SLIM_PKCS12_SecretBag },
{ { SLIM_TKOFF_A1OID_safeContentsBag, 63204, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_safeContentsBag, SLIM_TKLEN_A1OID_safeContentsBag },
	SLIM_PKCS12_SafeContentsBag },
{ { SLIM_TKOFF_A1OID_x509Certificate, 45819, 
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
	, SLIM_TKID_A1OID_x509Certificate, SLIM_TKLEN_A1OID_x509Certificate },
	SLIM_ASN1_OCTET_STRING },
{ { SLIM_TKOFF_A1OID_sdsiCertificate, 32298, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_envelopedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_sdsiCertificate, SLIM_TKLEN_A1OID_sdsiCertificate },
	SLIM_ASN1_OCTET_STRING },
{ { SLIM_TKOFF_A1OID_x509CRL, 51706, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_x509CRL, SLIM_TKLEN_A1OID_x509CRL },
	SLIM_ASN1_OCTET_STRING },
#endif /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
{ { SLIM_TKOFF_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC, 31835, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC, SLIM_TKLEN_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC },
	SLIM_PKCS5_PBEParameter },
{ { SLIM_TKOFF_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC, 4793, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_signedAndEnvelopedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC, SLIM_TKLEN_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC },
	SLIM_PKCS5_PBEParameter },
{ { SLIM_TKOFF_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC, 56808, 
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_digestedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
	, SLIM_TKID_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC, SLIM_TKLEN_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC },
	SLIM_PKCS5_PBEParameter },
{ { SLIM_TKOFF_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC, 29766, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC, SLIM_TKLEN_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC },
	SLIM_PKCS5_PBEParameter },
{ { SLIM_TKOFF_A1OID_pkcs_5_10_pbeWithSHA1AndDES_CBC, 41218, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pkcs_5_10_pbeWithSHA1AndDES_CBC, SLIM_TKLEN_A1OID_pkcs_5_10_pbeWithSHA1AndDES_CBC },
	SLIM_PKCS5_PBEParameter },
{ { SLIM_TKOFF_A1OID_pkcs_5_11_pbeWithSHA1AndRC2_CBC, 27697, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_pkcs_5_11_pbeWithSHA1AndRC2_CBC, SLIM_TKLEN_A1OID_pkcs_5_11_pbeWithSHA1AndRC2_CBC },
	SLIM_PKCS5_PBEParameter },
#endif /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
{ { SLIM_TKOFF_A1OID_data, 44108, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_data, SLIM_TKLEN_A1OID_data },
	SLIM_PKCS7_Data },
{ { SLIM_TKOFF_A1OID_signedData, 30587, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_signedData, SLIM_TKLEN_A1OID_signedData },
	SLIM_PKCS7_SignedData },
{ { SLIM_TKOFF_A1OID_envelopedData, 17066, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_envelopedData, SLIM_TKLEN_A1OID_envelopedData },
	SLIM_PKCS7_EnvelopedData },
{ { SLIM_TKOFF_A1OID_signedAndEnvelopedData, 3545, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_signedAndEnvelopedData, SLIM_TKLEN_A1OID_signedAndEnvelopedData },
	SLIM_PKCS7_SignedAndEnvelopedData },
{ { SLIM_TKOFF_A1OID_digestedData, 55560, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_digestedData, SLIM_TKLEN_A1OID_digestedData },
	SLIM_PKCS7_DigestedData },
{ { SLIM_TKOFF_A1OID_encryptedData, 42039, SLIM_TOKEN_NONEXT, SLIM_TKID_A1OID_encryptedData, SLIM_TKLEN_A1OID_encryptedData },
	SLIM_PKCS7_EncryptedData },
#endif /* SLIM_CONFIG_USE_PKCS7 */
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_A1OID[] = {
	SLIM_TKID_A1OID_id_at_stateOrProvinceName,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_A1OID_id_at_countryName,
	
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pbe_SHA_128BitRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS12 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS12 */
	,
	SLIM_TKID_A1OID_id_at_surname,
	SLIM_TKID_A1OID_id_ce_cRLReason,
	SLIM_TKID_A1OID_id_ce_policyConstraints,
	SLIM_TKID_A1OID_id_domainComponent,
	
#ifdef SLIM_CONFIG_USE_PKCS12
	SLIM_TKID_A1OID_pkcs8ShroudedKeyBag
#else /* SLIM_CONFIG_USE_PKCS12 */
#ifdef SLIM_CONFIG_USE_PKCS5
	SLIM_TKID_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC
#else /* SLIM_CONFIG_USE_PKCS5 */
#ifdef SLIM_CONFIG_USE_PKCS7
	SLIM_TKID_A1OID_digestedData
#else /* SLIM_CONFIG_USE_PKCS7 */
	SLIM_TOKEN_NONEXT
#endif /* SLIM_CONFIG_USE_PKCS7 */
#endif /* SLIM_CONFIG_USE_PKCS5 */
#endif /* SLIM_CONFIG_USE_PKCS12 */
	,
	SLIM_TKID_A1OID_id_ce_subjectAltName,
	SLIM_TKID_A1OID_id_ce_certificatePolicies,
	SLIM_TKID_A1OID_id_ce_keyUsage,
	SLIM_TKID_A1OID_id_ce_nameConstraints,
	SLIM_TKID_A1OID_id_at_initials,
	SLIM_TKID_A1OID_id_ce_issuingDistributionPoint,
	SLIM_TKID_A1OID_id_at_name,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_A1OID_id_at_localityName,
	SLIM_TKID_A1OID_id_ce_invalidityDate,
	SLIM_TKID_A1OID_id_at_serialNumber,
	SLIM_TKID_A1OID_id_ce_inhibitAnyPolicy,
	SLIM_TKID_A1OID_id_at_commonName,
	SLIM_TKID_A1OID_id_ce_cRLNumber,
	SLIM_TKID_A1OID_id_at_pseudonym,
	SLIM_TKID_A1OID_id_ce_issuerAltName,
	SLIM_TKID_A1OID_id_ce_policyMappings,
	SLIM_TKID_A1OID_id_at_dnQualifier,
	SLIM_TKID_A1OID_id_ce_cRLDistributionPoints,
	SLIM_TKID_A1OID_id_at_generationQualifier,
	SLIM_TKID_A1OID_id_ce_certificateIssuer,
	SLIM_TKID_A1OID_id_at_givenName,
	SLIM_TKID_A1OID_id_ce_deltaCRLIndicator,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_A1OID = {
	sizeof(TASN1OIDInfo), 32, 31
};

TASN1OIDInfo *
ASN1OIDInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_A1OID,
		(slim_char *)cSlim_TokenName_A1OID, (slim_byte *)cSlim_Token_A1OID,
		(slim_short *)cSlim_TokenHashTable_A1OID, in_s, in_slen);
}

#endif /* SLIM_CONFIG_USE_ASN1 */
