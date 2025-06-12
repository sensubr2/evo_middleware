#!/usr/bin/python
#
# Copyright (c) 2014: Cisco Systems Limited
#
# P R O P R I E T A R Y  &  C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with any
# other associated intellectual property rights are vested in NDS Limited and
# may not be used except in accordance with the terms of the licence that you
# have entered into with NDS Limited. Use of this material without an express
# licence from NDS Limited shall be an infringement of copyright and any other
# intellectual property rights that may be incorporated with this material.
#
# $Id: $
#
import abr


####################################################################
#
# A simple abr configuration, there can be as many as necessary. 
#
###################################################################  

useHttpAsyncType = True
        
def getConfig():
    conf = abr.ABR_SESSION_CONFIG()
    conf._sessionType = abr.ABR_SESSION_TYPE_PLAYBACK
    conf._protocolType = abr.ABR_PROTOCOL_TYPE_NDS

    # Set other session parameters
    conf._afterChangeTuneTimeMs = 0
    conf._ptsBurstAdaptationMs = 0
    conf._delayStartMs = 400
    conf._reviewBufferExpirationNoticeMs = 15000
    conf._maximumMemoryPoolSize = 6016000L * 2
    conf._maxDeliveryPerHandleData = 500000

    # Set decrytion parameters - these are the setting used by MS
    # The value _blockSizeMin == 1 is meaningless since it can never be smaller than _blockSizeStep.
    #
    conf._decrypt._blockSizeMax = 16777215
    conf._decrypt._blockSizeMin = 1            # Use 0xFFFFFFFF to preprocess only once a full segment is received
    conf._decrypt._blockSizeStep = 16          # divisisble by 16 for decryption;
    conf._decrypt._blockAddressAlignment = 0
    conf._decrypt._destBuff =  abr.String()
    conf._decrypt._destBuffLength = 0
    conf._decrypt._inPlace = 1
    conf._enableVirtualLivePoint = 1
    conf._afterChangeTuneTimeMs = 3500
    return conf
