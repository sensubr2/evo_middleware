#############################################################################
 #  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################
COMPONENT_LINT_C_FILES := stam.c

COMPONENT_C_FILES := asn_SEQUENCE_OF.c asn_SET_OF.c asn_codecs_prim.c ber_decoder.c 
COMPONENT_C_FILES += ber_tlv_length.c ber_tlv_tag.c constr_SEQUENCE_OF.c constr_TYPE.c 
COMPONENT_C_FILES += constraints.c der_encoder.c xer_decoder.c xer_encoder.c xer_support.c 
COMPONENT_C_FILES += per_opentype.c UTF8String.c per_support.c per_encoder.c BIT_STRING.c
COMPONENT_C_FILES += per_decoder.c OCTET_STRING.c NativeInteger.c NativeEnumerated.c
COMPONENT_C_FILES += INTEGER.c constr_SET_OF.c constr_SEQUENCE.c constr_CHOICE.c

COMPONENT_C_FILES += DeviceId.c EncryptionInfo.c InternalTmsMessage.c
COMPONENT_C_FILES += KeyManagerMessage.c LargeDeviceBitmap.c Message.c MJD.c Uint16.c
COMPONENT_C_FILES += PollMessage.c ProfileId.c SchemaId.c ServiceId.c SetKeyMessage.c
COMPONENT_C_FILES += SgwMode.c SignedMessage.c SigningInfo.c SmallDeviceBitmap.c
COMPONENT_C_FILES += TmsMessage.c UrlDownloadMessage.c Addressing.c Attribute.c
COMPONENT_C_FILES += ENUMERATED.c UInt32.c

###################
# End of Makefile #
###################
