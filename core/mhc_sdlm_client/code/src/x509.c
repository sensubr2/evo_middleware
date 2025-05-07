/*****************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Application Signature Verification
*  Task/Module Name    :    MHC_SDLM_CLIENT
*  File Name           :    X509.h
*  Author              :    Shrinivas Kamath
*  Originated          :    iEngine/x509
*
*  Description         :    X509 pubic key extraction from certificate
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "apisdlm.h"
#include "sdlm_log.h"
#include "x509.h"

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

#define LEN_XTND                0x80      /* Indefinite or long form */
#define LEN_MASK                0x7F      /* Bits 7 - 1 */
#define MAX_LENGTH_BYTES        4         /* ASN1 max extented lenth bytes */
#define INVALID_PUBKEY_START    0x00      /* invalid public key start byte */
#define PUBKEY_HEADER_LENGTH    5

/* Not using SDLM Malloc (Memory pool alloted for MHC_SDLM_CLIENT is only 100 KB)
   Further this is make it X509 certificate parsing independent of MHC_SDLM_CLIENT module
*/
#define X509_MALLOC malloc
#define X509_FREE free
#define X509_NO_MEM -2

/* Structure to hold info on an ASN.1 item */
typedef struct
{
    int16_t     id;                   /* Tag class + primitive/constructed */
    int16_t     tag;                  /* Tag */
    int32_t     length;               /* Data length */
    bool        indefinite;           /* Item has indefinite length */
    int16_t     headerSize;           /* Size of tag+length */
    uint8_t     header[ 8 ];          /* Tag+length data */
} ASN1_ITEM;


static uint32_t f_bytes_processed = 0;

static STATUS GetItem(ASN1_ITEM *item, uint8_t *buf);
static STATUS ExtractPublicKey(uint8_t *buf,X509 *x509);
static STATUS ParseX509(uint8_t *buf, X509 *x509);
static STATUS CreatePublicKeyInVerifierFormat(X509 *x509);

#ifdef _DEBUG
/*------------------------- VERBOSE / DEBUG MODE CODE -----------------------------*/
typedef struct {
    uint8_t     type;
    char       *type_str;
} ANS1_TYPE_t;

ANS1_TYPE_t asn1_type[] = {
        {0x02, "INTEGER"},
        {0x03, "BIT STRING"},
        {0x04, "OCTET STRING"},
        {0x05, "NULL"},
        {0x06, "OBJECT IDENTIFIER"},
        {0x10, "SEQUENCE & SEQUENCE OF"},
        {0x11, "SET & SET OF"},
        {0x13, "PrintableString"},
        {0x14, "T61String"},
        {0x16, "IA5String"},
        {0x17, "UTCTime"}
};

static void dump_asn1(ASN1_ITEM *item, uint32_t start);
static char *asn1_type_str(int16_t type);
static void hex_dump(uint8_t *buff, int sz)

static char *asn1_type_str(int16_t type)
{
    char *type_str = NULL;
    int i = 0;

    for (i = 0; i < sizeof(asn1_type)/sizeof(asn1_type[0]); i++)
    {
        if (type == asn1_type[i].type)
        {
            type_str = asn1_type[i].type_str;
            break;
        }
    }

    return type_str;
}

static void dump_asn1(ASN1_ITEM *item, uint32_t start)
{
    int i = 0;

    SDLM_LOG_INFO(("%05d=================================================================", start));

    SDLM_LOG_INFO (("TAG = %02x (%s)", item->tag, asn1_type_str(item->tag)));
    SDLM_LOG_INFO (("ID = %02x (%s)", item->id, asn1_type_str(item->id)));
    SDLM_LOG_INFO (("INDEF = %d", item->indefinite));
    SDLM_LOG_INFO (("DATA SZ = %d", item->length));
    SDLM_LOG_INFO (("HEADER SZ = %d", item->headerSize));

    for (i = 0; i< item->headerSize; i++)
    {
        printf ("%02x ", item->header[i]);
    }
    SDLM_LOG_INFO ((""));
    SDLM_LOG_INFO (("======================================================================="));
}

static void hex_dump(uint8_t *buff, int sz)
{
    int i = 0, j = 0;
    for (i = 0; i < sz;)
    {
        for (j = 0; j < 15 && i < sz; j++)
        {
            printf ("%02x ", buff[i]);
            i++;
        }
        printf ("\n");
    }
}
#endif /* _DEBUG */

/****************************************************************************
 *
 *  Function Name : X509_GetX509
 *  Description   : This routine parses the ASN.1 DER encoded data into an X509 struct,
 *                  which consists of the certificate public key and the certificate
 *                  signature
 *  Arguments     : uint8_t *buf - buffer containing ASN.1 DER encoded certificate bytes.
 *  Modifies      : Nothing.
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS X509_GetX509(uint8_t * buf, X509 *x509)
{
    STATUS status = ERROR;
    SDLM_DECLARE_FUNCTION("X509_GetX509");
    SDLM_LOG_FN_ENTRY();

    do {
        f_bytes_processed = 0;
        status = ParseX509(buf,x509);
        SDLM_LOG_INFO(("ParseX509=> return code (%d)", status));

        if (OK != status)
        {
            SDLM_LOG_INFO(("ParseX509 Failed"));
            break;
        }

#ifdef _DEBUG
        hex_dump(x509->public_key, x509->pub_key_len);
#endif
        status = CreatePublicKeyInVerifierFormat(x509);

#ifdef _DEBUG
        hex_dump(x509->public_key, x509->pub_key_len);
#endif
        SDLM_LOG_INFO(("CreatePublicKeyInVerifierFormat=> return code (%d)\n", status));
    } while (false);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

/* function to get header and length of ANs.1 item*/
static STATUS GetItem(ASN1_ITEM *item, uint8_t *buf )
{
    uint32_t asn1_start = 0;
    /* Get Item Tag */
    int16_t tag =0;
    int16_t length = 0;
    int16_t index = 0;

    SDLM_DECLARE_FUNCTION("GetItem");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("X509_GetX509=> item = %p => buf = %p\n", item, buf));

    asn1_start = f_bytes_processed;

    if (buf == NULL)
    {
        return ERROR;
    }

    item->indefinite = false;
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
        int16_t i = 0;

        length &= LEN_MASK;
        if( length > MAX_LENGTH_BYTES )
            /* Impossible length value, probably because we've run into
               the weeds */
            return( ERROR );
        item->headerSize += length;
        item->length = 0;
        if( !length )
            item->indefinite = true;
        for( i = 0; i < length; i++ )
        {
            uint16_t ch = buf[(f_bytes_processed)++];
            item->length = ( item->length << 8 ) | ch;
            item->header[ i + index ] = (uint8_t) ch;
        }

    }
    else
    {
        item->length = length;
    }

#ifdef _DEBUG
    dump_asn1(item, asn1_start);
#endif

    SDLM_LOG_FN_EXIT(OK);
    return OK;
}

/*----------------START OF X509 CERTIFICATE -------------------------

   Certificate  ::=  SEQUENCE  {                                                    ASN1_ITEM_01
        tbsCertificate       TBSCertificate,
        signatureAlgorithm   AlgorithmIdentifier,
        signatureValue       BIT STRING  }

   TBSCertificate  ::=  SEQUENCE  {                                                 ASN1_ITEM_02
        version         [0]  EXPLICIT Version DEFAULT v1,                           ASN1_ITEM_03
        serialNumber         CertificateSerialNumber,                               ASN1_ITEM_04
        signature            AlgorithmIdentifier,                                   ASN1_ITEM_05      Do not extract this seq 
        issuer               Name,                                                  ASN1_ITEM_06      Do not extract this seq
        validity             Validity,                                              ASN1_ITEM_07
        subject              Name,                                                  ASN1_ITEM_08
        subjectPublicKeyInfo SubjectPublicKeyInfo,
        issuerUniqueID  [1]  IMPLICIT UniqueIdentifier OPTIONAL,
                             -- If present, version MUST be v2 or v3
        subjectUniqueID [2]  IMPLICIT UniqueIdentifier OPTIONAL,
                             -- If present, version MUST be v2 or v3
        extensions      [3]  EXPLICIT Extensions OPTIONAL
                             -- If present, version MUST be v3
        }

   Version  ::=  INTEGER  {  v1(0), v2(1), v3(2)  }

   CertificateSerialNumber  ::=  INTEGER

   Validity ::= SEQUENCE {
        notBefore      Time,
        notAfter       Time }

   Time ::= CHOICE {
        utcTime        UTCTime,
        generalTime    GeneralizedTime }

   UniqueIdentifier  ::=  BIT STRING

   SubjectPublicKeyInfo  ::=  SEQUENCE  {                                           ASN1_ITEM_09
        algorithm            AlgorithmIdentifier,                                   ASN1_ITEM_10        Do not extract this seq
        subjectPublicKey     BIT STRING  }                                          ASN1_ITEM_11

   Extensions  ::=  SEQUENCE SIZE (1..MAX) OF Extension

   Extension  ::=  SEQUENCE  {
        extnID      OBJECT IDENTIFIER,
        critical    BOOLEAN DEFAULT FALSE,
        extnValue   OCTET STRING
                    -- contains the DER encoding of an ASN.1 value
                    -- corresponding to the extension type identified
                    -- by extnID
        }
* ---------------------------- END OF X509 CERT FORMAT -------------------- */

/* function to parse the certificate */
/* Extracting sequence is tbs certificate, public key then signature */
static STATUS ParseX509(uint8_t *buf, X509 *x509)
{

    STATUS status = OK;
    ASN1_ITEM item;
    SDLM_DECLARE_FUNCTION("ParseX509");
    SDLM_LOG_FN_ENTRY();

    do {
        /* Extracting the info related to certificate */
        status = GetItem(&item, buf);

        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_01 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, SEQUENCE Certificate"));
            break;
        }

        /* Extracting the info related to TBSCertificate */
        status = GetItem(&item, buf);
        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_02 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, SEQUENCE TBSCertificate"));
            break;
        }

        /* Version field has default value as per x509 spec */
        status = GetItem(&item, buf);
        if (OK != status)
        {
            /* Failed to extract ASN1_ITEM_03 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, version"));
            break;
        }
        f_bytes_processed += item.length;

        /* CertificateSerialNumber INTEGER */
        status = GetItem(&item, buf);
        if (OK != status || item.tag != INTEGER)
        {
            /* Failed to extract ASN1_ITEM_04 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, CertificateSerialNumber"));
            break;
        }
        f_bytes_processed += item.length;

        /* AlgorithmIdentifier OBJECT */
        status = GetItem(&item, buf);
        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_04 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, AlgorithmIdentifier"));
            break;
        }
        f_bytes_processed += item.length;

        /* issuer Name */
        status = GetItem(&item, buf);
        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_06 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, issuer"));
            break;
        }
        f_bytes_processed += item.length;

        /* validity SEQUENCE */
        status = GetItem(&item, buf);
        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_07 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, validity"));
            break;
        }
        f_bytes_processed += item.length;

        /* subject Name (SEQUENCE)*/
        status = GetItem(&item, buf);
        if (OK != status || item.tag != SEQUENCE)
        {
            /* Failed to extract ASN1_ITEM_08 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to extract, subject"));
            break;
        }
        f_bytes_processed += item.length;

        /* subjectPublicKey OBJECT */
        status = ExtractPublicKey(buf,x509);
        if (OK != status)
        {
            /* Failed to parse ASN1_ITEM_11 (see spec in comments) */
            SDLM_LOG_INFO(("Failed to parse, subjectPublicKey"));
            break;
        }
    } while (false);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

static STATUS ExtractPublicKey(uint8_t * buf, X509 *x509)
{
    STATUS status = OK;
    int32_t  j = 0;
    int16_t i = 0;
    ASN1_ITEM item;

    SDLM_DECLARE_FUNCTION("ExtractPublicKey");
    SDLM_LOG_FN_ENTRY();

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
            x509->public_key = (uint8_t *) X509_MALLOC((size_t)(sizeof(uint8_t) *(item.length )) );
            x509->pub_key_len = item.length ;
            j = f_bytes_processed ;
            if (x509->public_key)
            {
                for (i = 0; i < item.length;i++)
                {
                    x509->public_key[i] = buf[j];
                    j++;
                }
            }
            else
            {
                status = X509_NO_MEM;
            }
        }
        f_bytes_processed += item.length;
    }

    SDLM_LOG_FN_EXIT(status);
    return status;
}

/*This calculation is based on stuart mail & verifier expect the public key in this format only*/
static STATUS CreatePublicKeyInVerifierFormat(X509 *x509)
{
    STATUS status = ERROR;

    uint16_t offset = 0;
    uint16_t sz = 0;
    uint16_t indx =0;
    uint16_t mod_len = 0; /*modulus length of public key*/
    uint16_t exp_len = 0; /*exponent length of public key*/
    uint16_t  mod_start_byte =0;
    uint16_t  exp_start_byte = 0;
    uint8_t *key =  NULL;

    SDLM_DECLARE_FUNCTION("CreatePublicKeyInVerifierFormat");
    SDLM_LOG_FN_ENTRY();

    if((x509 != NULL) && (x509->public_key != NULL))
    {
        sz = (size_t)(sizeof(uint8_t)*(x509->pub_key_len));
        key =(uint8_t *) X509_MALLOC(sz);
        if(key == NULL)
        {
            return ERROR;
        }

        for(indx =0; indx< x509->pub_key_len ; indx++)
        {
            key[indx] =  x509->public_key[indx];
        }

        indx=0;
        while(indx < x509->pub_key_len)
        {
            /*search for modulous tag 02 is mod_tag in public key*/
            if(key[indx] == 0x02 )
            {
              indx++;
              /*calculating modulous length*/
              if(key[indx] == 0x81)
              {
                  mod_len = (uint16_t)key[indx+1];
                  indx+=2;
              }
              else
              {
                  mod_len = (uint16_t)((key[indx +1]<<8) | key[indx +2]);
                  indx+=3;
              }
              break;
            }
            indx++;
        }

        if(mod_len != 0)
        {
            if( key[indx] == INVALID_PUBKEY_START)
            {
                mod_start_byte = indx+1;
            }
            else
            {
                mod_start_byte = indx;
            }

            exp_len = key[mod_len + mod_start_byte];
            exp_start_byte = mod_len + mod_start_byte + 1;

            /*version of public key & fixed */
            x509->public_key[0] = (uint8_t)0x10;

            if(mod_len >0x80)
            {
                mod_len--;
            }
            // don't understand this condition
            if(mod_len < 0x80)
            {
                status = ERROR;
            }
            else
            {
                status = OK;
            }
            x509->public_key[1] = (uint8_t)(mod_len>>8); /* modulus lenght MSByte */
            x509->public_key[2] = (uint8_t)mod_len;
            x509->public_key[3] = (uint8_t)(exp_len >> 8); /* exponent length MSByte */
            x509->public_key[4] = (uint8_t)exp_len;

#ifdef _DEBUG
            hex_dump(x509->public_key, PUBKEY_HEADER_LENGTH);
#endif
            /*copying modulus */
            for (indx =0; indx < mod_len; indx++)
            {
                offset = mod_start_byte + indx;
                x509->public_key[ PUBKEY_HEADER_LENGTH + indx] = key[offset];
            }
            /*copying exponenet*/
            for (indx = 0; indx < exp_len; indx++)
            {
                offset = exp_start_byte + indx;
                x509->public_key[ PUBKEY_HEADER_LENGTH + mod_len + indx]= key[offset];
            }

            x509->pub_key_len = PUBKEY_HEADER_LENGTH + mod_len + exp_len;
        }
   }

   if(key != NULL)
   {
        X509_FREE(key);
   }

   SDLM_LOG_FN_EXIT(status);
   return status;
}

