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

namespace abr {

namespace dash {

namespace constants {

/// Standard xml header data
const porting::string xmlHeader = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
const porting::string xmlnsXsi = "http://www.w3.org/2001/XMLSchema-instance";
const porting::string xmlns = "urn:mpeg:dash:schema:mpd:2011";
const porting::string xsiSchemaLocation = "urn:mpeg:dash:schema:mpd:2011";
const porting::string xmlnsCenc = "urn:mpeg:cenc:2013";
const porting::string xmlnsMSPR = "urn:microsoft:playready";
const porting::string xmlnsScte35 = "http://www.scte.org/schemas/35/2016";
const porting::string xmlnsDai= "http://www.synamedia.com/ivp/dai";

/// Mime types
const porting::string xmlMimeType = "mimeType";
const porting::string xmlMimeTypeMP2T = "video/mp2t";
const porting::string xmlMimeTypeTTML = "ttml+xml";
const porting::string xmlMimeTypeApplicationMp4 = "application/mp4";

/// DASH xml node names
const porting::string nodeNameAdaptationSet = "AdaptationSet";
const porting::string nodeNameContentComponent = "ContentComponent";
const porting::string nodeNameBaseURL = "BaseURL";
const porting::string nodeNameMPD = "MPD";
const porting::string nodeNamePeriod = "Period";
const porting::string nodeNameLocation = "Location";
const porting::string nodeNameRepresentation = "Representation";
const porting::string nodeNameRole = "Role";
const porting::string nodeNameAccessibility = "Accessibility";
const porting::string nodeNameSegmentBase = "SegmentBase";
const porting::string nodeNameSegmentList = "SegmentList";
const porting::string nodeNameSegmentURL = "SegmentURL";
const porting::string nodeNameSegmentTemplate = "SegmentTemplate";
const porting::string nodeNameSegmentTimeline = "SegmentTimeline";
const porting::string nodeNameSegmentTimelineS = "S";
const porting::string nodeNameInitialization = "Initialization";
const porting::string nodeNameRepresentationIndex = "RepresentationIndex";
const porting::string nodeNameContentProtection = "ContentProtection";
const porting::string nodeNameEssentialProperty = "EssentialProperty";
const porting::string nodeNameSupplementalProperty = "SupplementalProperty";
const porting::string nodeNameEventStream = "EventStream";
const porting::string nodeNameEvent = "Event";

/// DASH xml node values
const porting::string nodeValueMain = "main";

/// DASH xml attribute names
const porting::string attrNameAccurateTimeline = "accurateTimeline";
const porting::string attrNameBandwidth = "bandwidth";
const porting::string attrNameBitstreamSwitching = "bitstreamSwitching";
const porting::string attrNameDuration = "duration";
const porting::string attrNameStart = "start";
const porting::string attrNameContentType = "contentType";
const porting::string attrNameMimeType = "mimeType";
const porting::string attrNameGroup = "group";
const porting::string attrNameCodecs = "codecs";
const porting::string attrNameHeight = "height";
const porting::string attrNameId = "id";
const porting::string attrNameLang = "lang";
const porting::string attrNameMedia = "media";
const porting::string attrNameMediaPresentationDuration = "mediaPresentationDuration";
const porting::string attrNameAvailabilityStartTime = "availabilityStartTime";
const porting::string attrNamePublishTime = "publishTime";
const porting::string attrNameTimeShiftBufferDepth = "timeShiftBufferDepth";
const porting::string attrNameMinBufferTime = "minBufferTime";
const porting::string attrNameMinimumUpdatePeriod = "minimumUpdatePeriod";
const porting::string attrNameProfiles = "profiles";
const porting::string attrNameSegmentAlignment = "segmentAlignment";
const porting::string attrNameStartNumber = "startNumber";
const porting::string attrNameSubsegmentAlignment = "subsegmentAlignment";
const porting::string attrNameTimelineDuration = "d";
const porting::string attrNameTimelineRepeat = "r";
const porting::string attrNameTimelineTime = "t";
const porting::string attrNameTimescale = "timescale";
const porting::string attrNameType = "type";
const porting::string attrNameWidth = "width";
const porting::string attrNameInitialization = "initialization";
const porting::string attrNameSourceURL = "sourceURL";
const porting::string attrNamePresentationTimeOffset = "presentationTimeOffset";
const porting::string attrNameRange = "range";
const porting::string attrNameIndexRange = "indexRange";
const porting::string attrNameIndexRangeExact = "indexRangeExact";
const porting::string attrNameAvailabilityTimeOffset = "availabilityTimeOffset";
const porting::string attrNameAvailabilityTimeComplete = "availabilityTimeComplete";
const porting::string attrNameDescriptorSchemeIdUri = "schemeIdUri";
const porting::string attrNameDescriptorValue = "value";
const porting::string attrNameSuggestedPresentationDelay = "suggestedPresentationDelay";
const porting::string attrNameCencPssh = "pssh";
const porting::string attrNamePlayReadyHeaderObject = "pro";
const porting::string attrNameCencDefaultKID = "default_KID";
const porting::string attrNamePresentationTime = "presentationTime";
const porting::string attrNameEventMsgData = "messageData";
const porting::string attrNameEventXmlData = "Binary";
const porting::string attrNameEventStreamValue = "value";

/// DASH xml attribute values
const porting::string attrValueAccurateTimeline = "true";
const porting::string attrValueDynamic = "dynamic";
const porting::string attrValueStatic = "static";
const porting::string attrRoleMain = "main";
const porting::string attrRoleSupplementary = "supplementary";
const porting::string attrRoleCommentary = "commentary";
const porting::string attrRoleAlternate = "alternate";
const porting::string attrRoleDub = "dub";
const porting::string attrRoleCaption = "caption";
const porting::string attrRoleSubtitle = "subtitle";

const porting::string attrAccessibilityHardOfHearing = "2";

const porting::string attrValueCenc = "cenc";
const porting::string attrValueMsPr = "MSPR 2.0";
const porting::string attrSchemeMp4Protection2011 = "urn:mpeg:dash:mp4protection:2011";
const porting::string attrSchemeMsPrUuid = "urn:uuid:9a04f079-9840-4286-ab92-e65be0885f95";
const porting::string uuidString = "urn:uuid:";

const porting::string attrValueTrickmode = "http://dashif.org/guidelines/trickmode";
const porting::string eventPayloadTypeMessageData = "msgData";
const porting::string eventPayloadTypeXmlData = "XmlData";

/// DASH xml attribute values for profiles
/// Profiles defined in ISO/IEC 23009-1 Section 8
const porting::string attrValueFullProfile = "urn:mpeg:dash:profile:full:2011";
const porting::string attrValueIsoffOnDemandProfile = "urn:mpeg:dash:profile:isoff-on-demand:2011";
const porting::string attrValueIsoffLiveProfile = "urn:mpeg:dash:profile:isoff-live:2011";
const porting::string attrValueIsoffLiveExtProfile = "urn:dvb:dash:profile:dvb-dash:isoff-ext-live:2014";
const porting::string attrValueIsoffMainProfile = "urn:mpeg:dash:profile:isoff-main:2011";
const porting::string attrValueMp2tMainProfile = "urn:mpeg:dash:profile:mp2t-main:2011";
const porting::string attrValueMp2tSimpleProfile = "urn:mpeg:dash:profile:mp2t-simple:2011";
/// @todo add support for more profiles, like DVB-DASH

//DRM content protection systrem Ids as per https://dashif.org/identifiers/content_protection/
const porting::string PlayReadyScheme = "9a04f079-9840-4286-ab92-e65be0885f95";
const porting::string WideVineScheme = "edef8ba9-79d6-4ace-a3c8-27dcd51d21ed";
const porting::string MarlinScheme = "5e629af5-38da-4063-8977-97ffbd9902d4";
const porting::string VerimatrixScheme = "9a27dd82-fde2-4725-8cbc-4234aa06ec09";
const porting::string VgDRMScheme = "a68129d3-575b-4f1a-9cba-3223846cf7c3";
const porting::string NagraScheme = "adb41c24-2dbf-4a6d-958b-4457c0d27b95";
const porting::string IrdetoScheme = "80a6be7e-1448-4c37-9e70-d5aebe04c8d2";
const porting::string ClearKeyScheme = "e2719d58-a985-b3c9-781a-b030af78d30e";
const porting::string FairplayScheme = "e2719d58-a985-b3c9-781a-b030af78d30e";
const porting::string ChinaDrmScheme = "3d5e6d35-9b9a-41e8-b843-dd3c6e72c42c";

const unsigned char msprUUID[16] = { 0x9a, 0x04, 0xf0, 0x79, 0x98, 0x40, 0x42, 0x86, 0xab, 0x92, 0xe6, 0x5b, 0xe0, 0x88, 0x5f, 0x95 };
static const porting::vector<porting::vector<unsigned char> > emptyDefaultKeyIds;
static const porting::vector<porting::vector<char> > emptyPsshBoxes;
static const porting::vector<porting::string> emptyDrmSystemIds;
static const porting::vector<ABR_DATE_RANGE_INFO>  emptyEventStream;

}   // namespace constants

}   // namespace dash

}   // namespace abr

#endif
