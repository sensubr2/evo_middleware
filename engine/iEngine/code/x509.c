#include <stdio.h>
#ifdef FEATURE_APPLICATION_SIGNING
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "api_ieng.h"
#include "api_util.h"

#include "x509.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)   IENG_APPSIGN_DBG(params)
#else
    #define IENG_DBG(params)
#endif

#ifndef TRUE
  #define FALSE 0
  #define TRUE  ( !FALSE )
#endif /* TRUE */

/* Universal tags */

#define TAG_MASK        0x1F    /* Bits 5 - 1 */
#define EOC             0x00    /*  0: End-of-contents octets */
#define BOOLEAN         0x01    /*  1: Boolean */
#define INTEGER         0x02    /*  2: Integer */
#define BITSTRING       0x03    /*  2: Bit string */
#define OCTETSTRING     0x04    /*  4: Byte string */
#define NULLTAG         0x05    /*  5: NULL */
#define OID             0x06    /*  6: Object Identifier */
#define OBJDESCRIPTOR   0x07    /*  7: Object Descriptor */
#define EXTERNAL        0x08    /*  8: External */
#define REAL            0x09    /*  9: Real */
#define ENUMERATED      0x0A    /* 10: Enumerated */
#define EMBEDDED_PDV    0x0B    /* 11: Embedded Presentation Data Value */
#define UTF8STRING      0x0C    /* 12: UTF8 string */
#define SEQUENCE        0x10    /* 16: Sequence/sequence of */
#define SET             0x11    /* 17: Set/set of */
#define NUMERICSTRING   0x12    /* 18: Numeric string */
#define PRINTABLESTRING 0x13    /* 19: Printable string (ASCII subset) */
#define T61STRING       0x14    /* 20: T61/Teletex string */
#define VIDEOTEXSTRING  0x15    /* 21: Videotex string */
#define IA5STRING       0x16    /* 22: IA5/ASCII string */
#define UTCTIME         0x17    /* 23: UTC time */
#define GENERALIZEDTIME 0x18    /* 24: Generalized time */
#define GRAPHICSTRING   0x19    /* 25: Graphic string */
#define VISIBLESTRING   0x1A    /* 26: Visible string (ASCII subset) */
#define GENERALSTRING   0x1B    /* 27: General string */
#define UNIVERSALSTRING 0x1C    /* 28: Universal string */
#define BMPSTRING       0x1E    /* 30: Basic Multilingual Plane/Unicode string */

/* Length encoding */

#define LEN_XTND  0x80      /* Indefinite or long form */
#define LEN_MASK  0x7F      /* Bits 7 - 1 */


typedef struct
{
    SHORT id;                   /* Tag class + primitive/constructed */
    SHORT tag;                  /* Tag */
    LONG  length;               /* Data length */
    SHORT indefinite;           /* Item has indefinite length */
    SHORT headerSize;           /* Size of tag+length */
    UBYTE header[ 8 ];          /* Tag+length data */
} ASN1_ITEM;


static ULONG f_bytes_processed = 0;
/* Structure to hold info on an ASN.1 item */



static STATUS GetItem(ASN1_ITEM *item, UBYTE *buf);
static STATUS ExtractPublicKey(UBYTE *buf,X509 *fX509);
static STATUS ExtractSignature(UBYTE *buf,X509 *fX509);
static STATUS ParseX509(UBYTE *buf,LEN_INFO *tbs_len_info,X509 *x509);


/****************************************************************************
 *
 *  Function Name : X509_GetX509
 *  Description   : This routine parses the ASN.1 DER encoded data into an X509 struct,
 *                  which consists of the certificate public key and the certificate
 *                  signature
 *  Arguments     : UBYTE *buf - buffer containing ASN.1 DER encoded certificate bytes.
 *  Modifies      : Nothing.
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/

STATUS X509_GetX509(UBYTE * buf, X509 *x509,LEN_INFO *tbs_len_info)
{
    STATUS rc;
    IENG_ENTRY_DBG(("X509_GetX509"));
    f_bytes_processed = 0;
    rc = ParseX509(buf,tbs_len_info,x509);
    IENG_DBG(("X509_GetX509=> returning (%d)\n", rc));
    IENG_EXIT_DBG(("X509_GetX509"));
    return rc;
}



/* function to get header and length of ANs.1 item*/
static STATUS GetItem(ASN1_ITEM *item, UBYTE *buf )
{
    /* Get Item Tag */
    SHORT tag =0;
    SHORT length = 0;
    SHORT index = 0;
    IENG_ENTRY_DBG(("GetItem"));
    IENG_DBG(("X509_GetX509=> item = 0x%x => buf = 0x%x\n", item, buf));

    if (buf == NULL)
    {
        return ERROR;
    }

    item->indefinite = FALSE;
    tag = item->header[ index++ ] = buf[f_bytes_processed];
    item->id = tag & ~TAG_MASK;
    tag &= TAG_MASK;
    item->tag = tag;

    /* Get item length */
    (f_bytes_processed)++;
    /* Tag + length */
    length = item->header[ index++ ] = buf[f_bytes_processed];
    item->headerSize = index;
    f_bytes_processed++;
    /* Whether the length is extended one */
    if( length & LEN_XTND )
    {
        SHORT i = 0;

        length &= LEN_MASK;
        if( length > 4 )
            /* Impossible length value, probably because we've run into
               the weeds */
            return( ERROR );
        item->headerSize += length;
        item->length = 0;
        if( !length )
            item->indefinite = TRUE;
        for( i = 0; i < length; i++ )
            {
                USHORT ch = buf[(f_bytes_processed)++];
            item->length = ( item->length << 8 ) | ch;
            item->header[ i + index ] = (UBYTE) ch;
            }

    }
    else
    {
        item->length = length;
    }
    IENG_EXIT_DBG(("GetItem"));
    return OK;

}


/* function to parse the certificate */
/* Extracting sequence is tbs certificate, public key then signature */
static STATUS ParseX509(UBYTE *buf,LEN_INFO *tbs_len_info,X509 *fX509)
{

    STATUS status = OK;

    ASN1_ITEM item;
    IENG_ENTRY_DBG(("ParseX509"));
    /* Extracting the info related to certificate */
    status = GetItem(&item, buf );

    if (status == OK)
    {
        tbs_len_info->cert_header_len = item.headerSize;

        /* check if first byte is 0x30  - start sequence of certificate */
        if (item.tag == SEQUENCE)
        {

            fX509->cert_len =  item.length;

            /* Extracting the info related to tbs certificate */
            status = GetItem(&item, buf );

            if ((status == OK) && (item.tag == SEQUENCE))
            {
                /*check for next sequence - this is the tbs certificate - navigate down to subject public key info*/
                tbs_len_info->tbs_cert_len = item.length;
                tbs_len_info->tbs_cert_header_len = item.headerSize;


                status = GetItem(&item, buf);
                /*  3. expect cont (not sure what this is!) */



                f_bytes_processed += item.length;
                /* now get version */
                status = GetItem(&item, buf);
                /* 4. expect INTEGER (this is the version)*/
                if (item.tag == INTEGER)
                {

                    /* skip serial no.*/
                    f_bytes_processed += item.length;
                    status = GetItem(&item, buf);

                    if (item.tag == SEQUENCE)
                        {
                            /*6. expect SEQUENCE(this is the AlgorithmIdentifier) */

                            /* skip algorithm identifier */
                            f_bytes_processed += item.length;
                            status = GetItem(&item, buf);

                            /*expect SEQUENCE (this is the issuer) and SKIP this length (do not interpret!) */
                            if (item.tag == SEQUENCE)
                            {

                                f_bytes_processed += item.length;
                                status = GetItem(&item, buf);
                                /* 10. expect SEQUENCE (this is the validity)
                                11. expect UTCTIME (this si the starttime) and TEST this is < now()
                                12. expect UTCTIME (this is the endtime) and TEST this is > now() */
                                if (item.tag == SEQUENCE)
                                {

                                    f_bytes_processed += item.length;
                                    status = GetItem(&item, buf);
                                    /*13. expect SEQUENCE (this is the subject Name which is type RDNSequence - see RFC3280)
                                      14. expect SET (this is a RelativeDistinguishedName)
                                    15. expect SEQUENCE (this is an AttributeTypeandValue)
                                    16. expect OID (this is the type of object) - TEST if this is commonName OID. If not SKIP length of 15 and loop to 15.
                                    17. if 16 is commonName, expect PRINTABLESTRING - this is the ProviderID; test it is 8 HEX digits.
                                    18. SKIP any remaining length of 13 to reach the end of subject */
                                    if (item.tag == SEQUENCE)
                                    {

                                        f_bytes_processed += item.length;

                                        status = ExtractPublicKey(buf,fX509);
                                        if(status == OK)
                                        {
                                            status = ExtractSignature(buf,fX509);
                                        }

                                    }



                                }


                            }
                        }

                }

            }
        }
        else
        {
            status = ERROR;
        }
    }

 /* get length bytes
    19. expect SEQUENCE (this is subjectPublicKeyInfo)
    20. expect SEQUENCE (this is another AlgorithmIdentifier) 21. expect OID (this is the algorithm for which this public key is used) - TEST this is = rsaEncryption.
    22. expect NULL
    23. expect BITSTRING (this is the subjectPublicKey) - this is the RSA public key to use.
*/
    IENG_DBG(("ParseX509=> returning (%d)\n", status));
    IENG_EXIT_DBG(("ParseX509"));
    return status;
}


/* SKIP any remaining length of item 2 to reach the end of tbsCertificate 25. expect SEQUENCE (this is signatureAlgorithm) 26. expect OID and test this is SAME VALUE AS FOUND IN item 7.
27. expect NULL
28. expect BITSTRING (this is signatureValue) - this is the NDS Fiat-Shamir signature for the whole certificate.*/
static STATUS ExtractSignature(UBYTE *buf,X509 *fX509)
{
    SHORT status = OK;
    ULONG j = 0;
    SHORT i = 0;
    ASN1_ITEM item;
    IENG_ENTRY_DBG(("ExtractSignature"));

    status = GetItem(&item, buf);
    if (item.tag == SEQUENCE)
    {
        f_bytes_processed += item.length;
        status = GetItem(&item, buf);
        if (item.tag == BITSTRING)
        {

            fX509->signature_bytes = (UBYTE *) IENG_MALLOC((size_t)(sizeof(UBYTE) * item.length));
            fX509->sig_len = item.length;
            /* Remove the Null count */
            j = f_bytes_processed +1;
            if (fX509->signature_bytes)
            {
                for (i = 0; i < item.length;i++)
                {
                    fX509->signature_bytes[i] = buf[j];
                    j++;

                }
            }
            else
            {
              status = (SHORT) APPSIGN_OUT_OF_MEM;
            }
        }
    }/******End Extract signature *****/
    IENG_DBG(("ExtractSignature=> returning (%d)\n", status));

    IENG_EXIT_DBG(("ExtractSignature"));
    return status;

}


static STATUS ExtractPublicKey(UBYTE * buf,X509 *fX509)
{
    STATUS status = OK;
    LONG  j = 0;
    SHORT i = 0;
    ASN1_ITEM item;
    IENG_ENTRY_DBG(("ExtractPublicKey"));

    /* Extracting  Public Key data */
    status = GetItem(&item, buf);

    if (item.tag == SEQUENCE)
    {
        /* Extracting sequence */
        status = GetItem(&item, buf);

        f_bytes_processed += item.length;

        status = GetItem(&item, buf);

        /* Extracting bit string */
        if (item.tag == BITSTRING)
        {
            fX509->public_key = (UBYTE *) IENG_MALLOC((size_t)(sizeof(UBYTE) *(item.length )) );
            fX509->pub_key_len = item.length ;
            j = f_bytes_processed ;
            if (fX509->public_key)
            {

                for (i = 0; i < item.length;i++)
                {
                    fX509->public_key[i] = buf[j];
                    j++;

                }

            }
            else
            {
                status = APPSIGN_OUT_OF_MEM;
            }
        }
        f_bytes_processed += item.length;

    }
    IENG_DBG(("ExtractPublicKey=> returning (%d)\n", status));
    IENG_EXIT_DBG(("ExtractPublicKey"));
    return status;

}

#endif /* FEATURE_APPLICATION_SIGNING */

