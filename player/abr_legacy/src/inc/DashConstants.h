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
#ifndef DASHCONSTANTS_H
#define DASHCONSTANTS_H

#include "PortableObjects.h"

namespace legacy_abr {

namespace dash {

namespace constants {

/// Standard xml header data
const char *const m_xmlHeader = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
const char *const m_xmlnsXsi = "http://www.w3.org/2001/XMLSchema-instance";
const char *const m_xmlns = "urn:mpeg:DASH:schema:MPD:2011";
const char *const m_xsiSchemaLocation = "urn:mpeg:DASH:schema:MPD:2011";

/// Mime types
const char *const m_xmlMimeType = "mimeType";
const char *const m_xmlMimeTypeMP2T = "video/mp2t";

/// DASH xml node names
const char *const m_nodeNameAdaptationSet = "AdaptationSet";
const char *const m_nodeNameBaseURL = "BaseURL";
const char *const m_nodeNameMPD = "MPD";
const char *const m_nodeNamePeriod = "Period";
const char *const m_nodeNameRepresentation = "Representation";
const char *const m_nodeNameRole = "Role";
const char *const m_nodeNameSegmentBase = "SegmentBase";
const char *const m_nodeNameSegmentList = "SegmentList";
const char *const m_nodeNameSegmentURL = "SegmentURL";
const char *const m_nodeNameSegmentTemplate = "SegmentTemplate";
const char *const m_nodeNameSegmentTimeline = "SegmentTimeline";
const char *const m_nodeNameSegmentTimelineS = "S";
const char *const m_nodeNameInitialization = "Initialization";

/// DASH xml node values
const char *const m_nodeValueMain = "main";

/// DASH xml attribute names
const char *const m_attrNameAccurateTimeline = "accurateTimeline";
const char *const m_attrNameBandwidth = "bandwidth";
const char *const m_attrNameBitstreamSwitching = "bitstreamSwitching";
const char *const m_attrNameDuration = "duration";
const char *const m_attrNameContentType = "contentType";
const char *const m_attrNameHeight = "height";
const char *const m_attrNameId = "id";
const char *const m_attrNameLang = "lang";
const char *const m_attrNameMedia = "media";
const char *const m_attrNameMediaPresentationDuration = "mediaPresentationDuration";
const char *const m_attrNameMinBufferTime = "minBufferTime";
const char *const m_attrNameMinimumUpdatePeriod = "minimumUpdatePeriod";
const char *const m_attrNameProfiles = "profiles";
const char *const m_attrNameSegmentAlignment = "segmentAlignment";
const char *const m_attrNameStartNumber = "startNumber";
const char *const m_attrNameSubsegmentAlignment = "subsegmentAlignment";
const char *const m_attrNameTimelineDuration = "d";
const char *const m_attrNameTimelineRepeat = "r";
const char *const m_attrNameTimelineTime = "t";
const char *const m_attrNameTimescale = "timescale";
const char *const m_attrNameType = "type";
const char *const m_attrNameWidth = "width";
const char *const m_attrNameInitialization = "initialization";
const char *const m_attrNameSourceURL = "sourceURL";

/// DASH xml attribute values
const char *const m_attrValueAccurateTimeline = "true";
const char *const m_attrValueDynamic = "dynamic";
const char *const m_attrValueStatic = "static";
const char *const m_attrValuePtrFileProfile = "urn:mpeg:profile:dash:m2ts-simple";
const char *const m_attrValuePtrFileMinBufferTime = "PT2S";

/// DASH xml attribute values for profiles
const char *const m_attrValueFullProfile = "urn:mpeg:dash:profile:full:2011";
const char *const m_attrValueIsoffOnDemandProfile = "urn:mpeg:dash:profile:isoff-on-demand:2011";
const char *const m_attrValueIsoffLiveProfile = "urn:mpeg:dash:profile:isoff-live:2011";
const char *const m_attrValueIsoffMainProfile = "urn:mpeg:dash:profile:isoff-main:2011";
const char *const m_attrValueMp2tMainProfile = "urn:mpeg:dash:profile:mp2t-main:2011";
const char *const m_attrValueMp2tSimpleProfile = "urn:mpeg:dash:profile:mp2t-simple:2011";


/// Some internal constants
const porting::uint64_t m_durationTimescale = 1000;
const porting::uint64_t m_millisecondsInOneSecond = 1000;

}   // namespace constants

}   // namespace dash

}   // namespace abr

#endif
