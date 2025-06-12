/*
 * Copyright (c) 2012: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef DASHADAPTATIONSETID_H
#define DASHADAPTATIONSETID_H

#include "PortableObjects.h"

namespace legacy_abr {

namespace dash {

/**
 * A structure to identify an AdaptationSet
 */
struct DashAdaptationSetID : Allocatable {

    /// This is the role (if any) of the adaptation set (eg. "main") as specified in the MPD
    porting::string m_role;

    /// This is the id (if any) of the adaptation set as specified in the MPD
    porting::string m_id;

    /// This is the contentType of the adaptation set, as specified in the MPD
    porting::string m_contentType;

    /// This is the associated language (if any) as specified in the MPD
    porting::string m_lang;
};
    

} // namespace dash

} // namespace abr

#endif
