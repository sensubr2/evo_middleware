/*
	eblcertificatemanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblcertificatemanager.h"
#include "eblsettingsmanager.h"

void EBLCertificateManager_InitCertificateStruct(hEBL self,
	 sEBLCertificate* out_cert)
{
	out_cert->fName = 0;
	out_cert->fNameLen = 0;
	out_cert->fPurposes = 0;
	out_cert->fSerialNumber = 0;
	out_cert->fSerialNumberLen = 0;
	out_cert->fIssuedToName = 0;
	out_cert->fIssuedToNameLen = 0;
	out_cert->fIssuedToOrganization = 0;
	out_cert->fIssuedToOrganizationLen = 0;
	out_cert->fIssuedToOrganizationalUnit = 0;
	out_cert->fIssuedToOrganizationalUnitLen = 0;
	out_cert->fIssuedByName = 0;			
	out_cert->fIssuedByNameLen = 0;
	out_cert->fIssuedByOrganization = 0;
	out_cert->fIssuedByOrganizationLen = 0;
	out_cert->fIssuedByOrganizationalUnit = 0;
	out_cert->fIssuedByOrganizationalUnitLen = 0;
	out_cert->fValidFromDay = 0;
	out_cert->fValidFromMsec = 0;
	out_cert->fValidToDay = 0;
	out_cert->fValidToMsec = 0;
	out_cert->fSubjectPublicKeyAlgorithm = 0;
	out_cert->fCertificateSignatureAlgorithm = 0;
	out_cert->fSHA5Fingerprint = 0;
	out_cert->fSHA5FingerprintLen = 0;
	out_cert->fMD5Fingerprint = 0;
	out_cert->fMD5FingerprintLen = 0;
	out_cert->fCertType = -1;
}

slim_bool EBLCertificateManager_WrapCertificate(hEBL self,
		  TCert* in_cert, sEBLCertificate* out_cert)
{
	slim_bool	ret;

	EBLCertificateManager_InitCertificateStruct(self, out_cert);

	/* certificate name */
	out_cert->fName = TCert_Name(in_cert);
	out_cert->fNameLen = TCert_NameLen(in_cert);

	/* purposes */
 	out_cert->fPurposes = in_cert->fKeyUsage;

	/*  serial number */
	out_cert->fSerialNumberLen = TCert_PeekSerialNumber(in_cert,
													&out_cert->fSerialNumber);
	/* issued by */
	ret = TCert_BeginPeekIssuerRDN(in_cert, SLIM_CERT_NAME_CN);
	out_cert->fIssuedByNameLen = TCert_PeekIssuerRDN(in_cert,
											&out_cert->fIssuedByName);
	TCert_EndPeekIssuerRDN(in_cert);

	ret = TCert_BeginPeekIssuerRDN(in_cert, SLIM_CERT_NAME_O);
	out_cert->fIssuedByOrganizationLen = TCert_PeekIssuerRDN(in_cert,
											&out_cert->fIssuedByOrganization);
	TCert_EndPeekIssuerRDN(in_cert);

	ret = TCert_BeginPeekIssuerRDN(in_cert, SLIM_CERT_NAME_OU);
	out_cert->fIssuedByOrganizationalUnitLen
			= TCert_PeekIssuerRDN(in_cert,
								  &out_cert->fIssuedByOrganizationalUnit);
	TCert_EndPeekIssuerRDN(in_cert);
	
	/* issued to */
	ret = TCert_BeginPeekSubjectRDN(in_cert, SLIM_CERT_NAME_CN);
	out_cert->fIssuedToNameLen = TCert_PeekSubjectRDN(in_cert,
											&out_cert->fIssuedToName);
	TCert_EndPeekSubjectRDN(in_cert);

	ret = TCert_BeginPeekSubjectRDN(in_cert, SLIM_CERT_NAME_O);
	out_cert->fIssuedToOrganizationLen = TCert_PeekSubjectRDN(in_cert,
											&out_cert->fIssuedToOrganization);
	TCert_EndPeekSubjectRDN(in_cert);

	ret = TCert_BeginPeekSubjectRDN(in_cert, SLIM_CERT_NAME_OU);
	out_cert->fIssuedToOrganizationalUnitLen
			= TCert_PeekSubjectRDN(in_cert,
								   &out_cert->fIssuedToOrganizationalUnit);
	TCert_EndPeekSubjectRDN(in_cert);

	/* valid from */
	out_cert->fValidFromDay = in_cert->fValidityStart.day;
	out_cert->fValidFromMsec = in_cert->fValidityStart.msec;

	/* valid to */
	out_cert->fValidToDay = in_cert->fValidityEnd.day;
	out_cert->fValidToMsec = in_cert->fValidityEnd.msec;

	/* public key */
	out_cert->fSubjectPublicKeyAlgorithm = SLIM_CERT_NAME_UNKNOWN;
	/* certificate signature */
	out_cert->fCertificateSignatureAlgorithm = in_cert->fSignAlgo;

	/* fingerprints */
	out_cert->fSHA5Fingerprint = 0;
	out_cert->fMD5Fingerprint = 0;

	return ret;
}

slim_int EBLCertificateManager_GetAllCertificates
		 (hEBL self, void* in_arg, slim_int in_certType,
		  EBL_onEnumCertificateType in_proc)
{
	slim_int		ret = -1;

	sEBL*			iself;
	TCertList		certList;
	TCert*			cert = slim_nil;
	slim_int		listLength;
	slim_int		i;
	sEBLCertificate	certStruct;
	slim_int		type = SLIM_CERT_TYPE_NONE;

	iself = slim_handle_lock(self);

	ret = TBrowser_OpenCertDB(iself->browserLib->fBrowser, &certList);
	listLength = TCertList_Length(certList);

	for (i = 0; i < listLength; ++i)
	{
		type = TCertList_CertType(certList, i);
		if ((type == in_certType) || (in_certType == SLIM_CERT_TYPE_NONE))
		{		
			ret = TCertList_BeginDecode(certList, i, &cert);
			if (ret == SLIM_CERT_E_OK)
			{		
				if (EBLCertificateManager_WrapCertificate(self, cert, &certStruct))
				{
					certStruct.fCertType = type;
					certStruct.fIndex = i;
					(*in_proc)(self, in_arg, certStruct);
				}
				TCertList_EndDecode(certList, cert);
			}
		}
	}

	TBrowser_CloseCertDB(iself->browserLib->fBrowser, certList);
	slim_handle_unlock(self);
	return ret;
}

void EBLCertificateManager_GetCertificateBuffer(hEBL self,
											slim_byte* out_certBuffer,
											slim_int* inout_certBufferLength)
{
	TCertList	certList;
	slim_int	ret;
	slim_int	listLength;
	sEBL*	iself;

	iself = slim_handle_lock(self);

	ret = TBrowser_OpenCertDB(iself->browserLib->fBrowser, &certList);
	listLength = TCertList_Length(certList);

	if (inout_certBufferLength)
	{
		if ((ret == SLIM_E_OK) && (*inout_certBufferLength > 0) && (out_certBuffer))
		{
			slim_memcpy(out_certBuffer, (slim_byte *)&certList,
						*inout_certBufferLength);
		}
		else
		{
			*inout_certBufferLength = listLength * sizeof(TCert);
			out_certBuffer = slim_nil;
		}
	}

	slim_handle_unlock(self);
}

void EBLCertificateManager_SetCertificateBuffer(hEBL self,
											 slim_byte* in_certBuffer)
{
	sEBL*		iself;
	TCertList		certList;
	slim_int		ret = SLIM_E_OK;

	iself = slim_handle_lock(self);

	ret = TBrowser_OpenCertDB(iself->browserLib->fBrowser, &certList);

	if (ret == SLIM_E_OK)
	{
		TCertList_Delete(certList);
		certList = (TCertList)in_certBuffer;
		TBrowser_CloseCertDB(iself->browserLib->fBrowser, certList);
	}
}

void EBLCertificateManager_ImportCertificate(hEBL self,
											 TCertListImportInfo* in_certInfo,
											 slim_bool in_overwrite)
{
	sEBL*	iself;
	slim_int	ret;
	TCertList	certList;

	iself = slim_handle_lock(self);

	ret = TBrowser_OpenCertDB(iself->browserLib->fBrowser, &certList);
	TCertList_ImportCert(certList, in_certInfo, in_overwrite);
	TBrowser_CloseCertDB(iself->browserLib->fBrowser, certList);

	slim_handle_unlock(self);
}
