/*
 * Copyright (c) 2013: NDS Limited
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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashMPD.h"
#include "AbrCommon.h"
#include "DashAdaptationSet.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "PortableObjectsXML.h"
#include "Uri.h"
#include "UriCombine.h"

namespace abr {

namespace dash {

DashMPD::DashMPD(const porting::string &documentLocation, DurationMs livePointGuardMs) :
    m_assetType(ABR_ASSET_TYPE_VOD),
    m_documentLocation(documentLocation) {
}

enum PeriodTypes {
    UnknownPeriodType,
    EarlyAvailablePeriod,
    EarlyTerminatedPeriod,
    RegularPeriod,
};

struct PeriodDetails
{
    PeriodTypes type;
    Primitive<bool> hasStartAttribute;
    Primitive<porting::uint64_t, 0> startNs;
    Primitive<bool> hasDurationAttribute;
    Primitive<porting::uint64_t, 0> durationNs;
    porting::string id;
    porting::XMLNode content;
};

bool DashMPD::parse(const porting::vector<char> &doc, const porting::string& responseTime) {
    // reset validity for new document
    m_valid = false;

    // Do the initial parse of the xml doc
    porting::XMLDocument xmlDoc;
    if (xmlDoc.loadBuffer(&(doc[0]), doc.size())) {

        // Find the MPD node
        porting::XMLNode nodeMPD = xmlDoc.findChild(constants::nodeNameMPD, constants::xmlns, porting::XmlNsCaseInsensitive);
        bool isFreshLiveOrVodMpd = true;
        ABR_ASSET_TYPE assetType = ABR_ASSET_TYPE_VOD;

        // Collect some decisive attribute before updating the bulk of attributes in case
        // we have to discard the new mpd.
        if (!nodeMPD.empty()) {
            UtcTimeInstant publishTimeMs = UtcTimeInstant();

            // Find the MPD@type attribute
            porting::XMLAttribute attr = nodeMPD.findAttribute(constants::attrNameType);
            if (!attr.empty()) {
                if (attr.valueAsString() == constants::attrValueDynamic) {
                    assetType = ABR_ASSET_TYPE_LIVE;
                }
            }

            m_nowMs = UtcTimeInstant();

            // Find MPD@publishTime
            attr = nodeMPD.findAttribute(constants::attrNamePublishTime);
            if (!attr.empty()) {
                publishTimeMs = UtcTimeInstant(attr.valueAsString());

                if (publishTimeMs.isValid()                 // New time is fine.
                    && m_publishTimeMs.isValid()            // Old time is fine (i.e. not indefinite).
                    && (assetType == ABR_ASSET_TYPE_LIVE)   // Pointless for VOD, mostly.
                    && (publishTimeMs < m_publishTimeMs)) { // Older (not just same).

                    isFreshLiveOrVodMpd = false;
                    LOG_WARNING("Publish time (" + publishTimeMs.toString()
                                + ") is earlier than the previous value ("
                                + m_publishTimeMs.toString() + "), marking invalid.");
                } else {
                    // New or same mpd. Old one is considered same for setting values of
                    // m_gapBetweenCurrentAndPublishedTime and m_nowMs.
                    m_publishTimeMs = publishTimeMs;
                }

                // Update the bits that affects protocol layer's out-of-turn refresh using new 'responseTime' (which
                // is our 'current time' till the UtcTiming support is put in).
                m_gapBetweenCurrentAndPublishedTime = m_publishTimeMs.getElapsedTimeToHereMs(responseTime, true);
                m_nowMs = m_publishTimeMs + m_gapBetweenCurrentAndPublishedTime;

                LOG_MESSAGE("Publish time: " + m_publishTimeMs.toString()
                            + ", gap between current and publish time is "
                            + porting::lexical_cast<porting::string>(m_gapBetweenCurrentAndPublishedTime));
                LOG_LOW("Response time: " + responseTime);
            } else {
                // When MPD@publishTime is unavailable set it to current time.
                m_publishTimeMs = publishTimeMs;
                m_gapBetweenCurrentAndPublishedTime = m_publishTimeMs.getElapsedTimeToHereMs(responseTime, true);
                m_nowMs = m_publishTimeMs + m_gapBetweenCurrentAndPublishedTime;
            }
        }

        if (!nodeMPD.empty() && isFreshLiveOrVodMpd) {
            // reset all values
            m_minimumUpdatePeriodMs = 0;
            m_mediaPresentationDurationMs = 0;
            m_availabilityStartTimeMs = UtcTimeInstant();
            m_liveElapsedAvailabilityMs = 0;
            m_timeShiftBufferDepthMs = 0;
            m_minBufferTimeMs = 0;
            m_assetType = assetType;
            m_suggestedPresentationDelayMs = 0;

            // Populate my baseURL
            DashCommon::populateBaseURL(nodeMPD);

            // Find MPD@MinimumUpdatePeriod
            porting::XMLAttribute attr = nodeMPD.findAttribute(constants::attrNameMinimumUpdatePeriod);
            if (!attr.empty()) {
                // Store it in ms
                m_minimumUpdatePeriodMs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
            }

            // Find MPD@mediaPresentationDuration
            attr = nodeMPD.findAttribute(constants::attrNameMediaPresentationDuration);
            if (!attr.empty()) {
                // Store it in ms
                m_mediaPresentationDurationMs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
            }

            // Find MPD@availabilityStartTime
            attr = nodeMPD.findAttribute(constants::attrNameAvailabilityStartTime);
            if (!attr.empty()) {
                UtcTimeInstant epocTime(attr.valueAsString());
                if (epocTime.isValid()) {
                    m_availabilityStartTimeMs = epocTime;
                    m_liveElapsedAvailabilityMs = m_availabilityStartTimeMs.getElapsedTimeToHereMs(responseTime);
                    LOG_LOW("AvailabilityStartTime: " + m_availabilityStartTimeMs.toString()
                            + ", elapsed Availability: " + porting::lexical_cast<porting::string>(m_liveElapsedAvailabilityMs));
                }
            }

            // Find MPD@timeShiftBufferDepth
            attr = nodeMPD.findAttribute(constants::attrNameTimeShiftBufferDepth);
            if (!attr.empty()) {
                // Store it in ms
                m_timeShiftBufferDepthMs =
                    porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
            }

            // Find MPD@minBufferTime
            attr = nodeMPD.findAttribute(constants::attrNameMinBufferTime);
            if (!attr.empty()) {
                // Store it in ms
                m_minBufferTimeMs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
            }

            // Find the MPD@SuggestedPresentationDelay attribute
            attr = nodeMPD.findAttribute(constants::attrNameSuggestedPresentationDelay);
            if (!attr.empty()) {
                m_suggestedPresentationDelayMs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
            }

            // Find the MPD@profiles attribute
            m_profiles.clear();
            attr = nodeMPD.findAttribute(constants::attrNameProfiles);
            if (!attr.empty()) {
                const porting::string profiles = attr.valueAsString();
                porting::string::size_type start = 0;
                porting::string::size_type end = profiles.find(',', start);
                while(start != porting::string::npos) {
                    m_profiles.push_back(profiles.substr(start,end));
                    start = end;
                    if(start != porting::string::npos) {
                        end = profiles.find(',', ++start);
                    }
                }
            }

            for (porting::XMLNode nodeLocation = nodeMPD.findChild(constants::nodeNameLocation, constants::xmlns, porting::XmlNsCaseInsensitive);
                !nodeLocation.empty();
                nodeLocation = nodeLocation.nextSibling(constants::nodeNameLocation, constants::xmlns, porting::XmlNsCaseInsensitive)) {
                m_mpdReloadUrls.push_back(nodeLocation.getChildValue());
            }

            // All previously alive periods are potentially dead now, any not found in the new MPD will stay dead
            porting::vector<porting::shared_ptr<DashPeriod> > deadPeriods = m_periods;
            m_periods.clear();

            porting::vector<PeriodDetails> periodDetails;
            Primitive<porting::uint64_t, 0> lastPeriodStartMs;

            // Walk through all the period elements - to calculate period start times, durations and ids
            for (porting::XMLNode nodePeriod = nodeMPD.findChild(constants::nodeNamePeriod, constants::xmlns, porting::XmlNsCaseInsensitive);
                !nodePeriod.empty();
                nodePeriod = nodePeriod.nextSibling(constants::nodeNamePeriod, constants::xmlns, porting::XmlNsCaseInsensitive)) {

                PeriodDetails thisPeriod;
                thisPeriod.type = UnknownPeriodType;
                thisPeriod.content = nodePeriod;

                // Find the start attribute
                attr = nodePeriod.findAttribute(constants::attrNameStart);
                if (!attr.empty()) {
                    thisPeriod.hasStartAttribute = true;
                    thisPeriod.startNs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
                    lastPeriodStartMs = DurationHelpers::nanosToMillis((DurationNanos)thisPeriod.startNs);
                }

                // Find the duration attribute
                attr = nodePeriod.findAttribute(constants::attrNameDuration);
                if (!attr.empty()) {
                    thisPeriod.hasDurationAttribute = true;
                    thisPeriod.durationNs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
                }

                // Find the id attribute
                attr = nodePeriod.findAttribute(constants::attrNameId);
                if (!attr.empty()) {
                    thisPeriod.id = attr.valueAsString();
                }

                periodDetails.push_back(thisPeriod);
            }

            const bool minimumUpdatePeriodIsPresent = !nodeMPD.findAttribute(constants::attrNameMinimumUpdatePeriod).empty();
            porting::vector<PeriodDetails>::iterator previousPeriod = periodDetails.end();
            porting::vector<PeriodDetails>::iterator nextPeriod = periodDetails.begin();
            if (nextPeriod != periodDetails.end()) {
                ++nextPeriod;
            }
            // apply rules from 5.3.2.1
            for (porting::vector<PeriodDetails>::iterator period = periodDetails.begin(); period != periodDetails.end(); ++period) {
                if (period->hasStartAttribute) {
                    // If the attribute @start is present in the Period,
                    // then the Period is a regular Period or an early terminated Period
                    // and the PeriodStart is equal to the value of this attribute
                    period->type = RegularPeriod;
                } else {
                    if (previousPeriod != periodDetails.end()) {
                        if (previousPeriod->hasDurationAttribute) {
                            // If the @start attribute is absent, but the previous Period element contains a @duration attribute
                            // then this new Period is also a regular Period or an early terminated Period.
                            // The start time of the new Period PeriodStart is the sum of the start time of
                            // the previous Period PeriodStartand the value of the attribute @duration of the previous Period.
                            period->startNs = previousPeriod->startNs + previousPeriod->durationNs;
                            period->type = RegularPeriod;
                            lastPeriodStartMs = DurationHelpers::nanosToMillis((DurationNanos)period->startNs);
                        } else {
                            if (m_assetType == ABR_ASSET_TYPE_LIVE) {
                                // If (i) @start attribute is absent, and (ii) the previous Period element does not contain a
                                // @duration attribute, and (iii)the MPD@type is 'dynamic',
                                // then this Period is an Early Available Period.
                                period->type = EarlyAvailablePeriod;
                            } else {
                                //For VOD treating it as regular period to avoid test case failings.
                                //DASH spec is kind of silent on what we should do in these cases.
                                period->type = RegularPeriod;
                            }
                        }
                    } else {
                        // first period
                        if (m_assetType != ABR_ASSET_TYPE_LIVE) {
                            // If (i) @start attribute is absent, and (ii) the Period element is the first in the MPD,
                            // and (iii) the MPD@type is 'static', then the PeriodStart time shall be set to zero.
                            period->startNs = 0;
                            period->type = RegularPeriod;
                        } else {
                            // If (i) @start attribute is absent, and (ii) the Period element is the first in the MPD,
                            // and (iii)the MPD@type is 'dynamic', then this Period is an Early Available Period
                            period->type = EarlyAvailablePeriod;
                        }
                    }
                }
                const bool nextPeriodHasStartAttribute = (nextPeriod != periodDetails.end() && nextPeriod->hasStartAttribute);
                if (period->hasDurationAttribute && period->type == RegularPeriod) {
                    if (nextPeriodHasStartAttribute || minimumUpdatePeriodIsPresent) {
                        period->type = EarlyTerminatedPeriod;
                    }
                }
                if (period->id.empty()) {
                    // generate internal id from start time if no id is present - this should produce fixed ids as start times should not change
                    // Shaka player does the same thing with a different prefix
                    porting::string customId = "__abr_client_";
                    customId += porting::uint64ToXsdDuration(period->startNs, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
                    period->id = customId;
                }
                if (nextPeriod != periodDetails.end()) {
                    ++nextPeriod;
                }
                previousPeriod = period;
            }

            nextPeriod = periodDetails.begin();
            if (nextPeriod != periodDetails.end()) {
                ++nextPeriod;
            }
            // walk through again to update durations - todo fold into previous loop
            for (porting::vector<PeriodDetails>::iterator period = periodDetails.begin(); period != periodDetails.end(); ++period) {
                if (period->type == RegularPeriod || period->type == EarlyTerminatedPeriod) {
                    const bool nextPeriodExists = (nextPeriod != periodDetails.end());
                    if (!period->hasDurationAttribute) {
                        if (nextPeriodExists) {
                            period->durationNs = nextPeriod->startNs - period->startNs;
                        } else {
                            //We will come here only for only manifest in single period MPD
                            //or for last period of multiple period MPD.
                            if (m_assetType == ABR_ASSET_TYPE_LIVE) {
                                period->durationNs = (m_liveElapsedAvailabilityMs * NANOSECONDS_IN_MILLISECOND) - period->startNs;
                                uint64_t durationMs = static_cast<porting::uint64_t>(DurationHelpers::nanosToMillis((DurationNanos)period->durationNs));
                                //Ideally here we should check if the duration is greater than timeshiftbufferdepth, because the period duration for a live MPD shouldnt
                                //be higher than timeshift buffer depth, but there is no way we can alter period duration here, especially in case of multi period case.
                                if( m_timeShiftBufferDepthMs > 0 && m_timeShiftBufferDepthMs < durationMs) {
                                    LOG_ERROR("Calculated period duration: period='" + period->id + "' "
                                              + " start = " + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis((DurationNanos)period->startNs))
                                              + " duration = " + porting::lexical_cast<porting::string>(durationMs)
                                              + " is higher than time shift buffer depth " + porting::lexical_cast<porting::string>(m_timeShiftBufferDepthMs));
                                }
                            } else {
                                period->durationNs = m_mediaPresentationDurationMs * NANOSECONDS_IN_MILLISECOND - (period->startNs - periodDetails.begin()->startNs);
                            }
                        }
                    }
                }
                if (nextPeriod != periodDetails.end()) {
                    ++nextPeriod;
                }
            }

            // Acts as the 'progressing' map for the following loop.
            DashStreamIdMap l_mapper;
            // Walk through all the period elements.
            for(porting::vector<PeriodDetails>::iterator periodDetail = periodDetails.begin(); periodDetail != periodDetails.end(); ++periodDetail) {
                if (periodDetail->type == UnknownPeriodType) {
                    LOG_ERROR("Unable to determine period type for period id: " + periodDetail->id);
                    m_valid = false;
                    break;
                } /*else if (periodDetail->type == EarlyAvailablePeriod) {
                    LOG_MESSAGE("Ignoring Early Availability Period for period id: " + periodDetail->id);
                }*/
                else {
                    if (periodDetail->type == EarlyTerminatedPeriod) {
                        LOG_MESSAGE("Processing Early Terminated Period for period id: " + periodDetail->id);
                    } else if (periodDetail->type == EarlyAvailablePeriod) {
                        LOG_MESSAGE("Processing early available period for period id: " + periodDetail->id);
                    } else {
                        LOG_MESSAGE("Processing Regular Period for period id: " + periodDetail->id);
                    }
                    LOG_MESSAGE("[" + periodDetail->id + "] start: " + porting::uint64ToXsdDuration(periodDetail->startNs, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND)
                                + " startNs = " +  porting::lexical_cast<porting::string>(periodDetail->startNs)
                                + " duration: " + porting::uint64ToXsdDuration(periodDetail->durationNs, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND)
                                + " durationNs = " + porting::lexical_cast<porting::string>(periodDetail->durationNs)
                                );

                    // Add a representation of this period
                    porting::shared_ptr<DashPeriod> period(new DashPeriod(*this, periodDetail->content, periodDetail->id, periodDetail->startNs, periodDetail->durationNs));
                    if (!period->isValid()) {
                        LOG_LOW("Invalid Period (id=" + period->getId());
                    }
                    else if (!period->checkStreamData())
                    {
                        LOG_ERROR("Manifest is technically valid, but contains no video stream, so we do not support it. Flagging as invalid");
                    }
                    else
                    {
                        /* See if this is a reload of an already-existing period.  If
                         * so, than obliterate the old version before we add it's
                         * replacement
                         */
                        for (porting::vector<porting::shared_ptr<DashPeriod> >::iterator it = deadPeriods.begin(); it != deadPeriods.end(); ++it) {
                            if ((*it)->getId() == period->getId()) {
                                // this is the old version of the same period. See if there is any information we want to maintain
                                period->align(*it);
                                // Copy the existing map over. Nothing to do.
                                period->setStreamIdMap((*it)->getStreamIdMapper());
                                LOG_LOW("StreamIdMap: Using map from resurrected period id='" + period->getId() + "'");
                                // resurrect the dead period, it's alive...
                                deadPeriods.erase(it);
                                break;
                            }
                        }
                        // If nothing copied from resurrected periods
                        if (period->getStreamIdMapper().m_keyToId.empty())
                        {
                            LOG_LOW("StreamIdMap: Setting up new map for id='" + period->getId() + "'");
                            // Setup stream ID based on the 'virtual current map' (l_mapper).
                            period->updateStreamIdMap(l_mapper);
                        }
                        // Update the 'current' one to this period.
                        l_mapper = period->getStreamIdMapper();
                        m_periods.push_back(period);

                        // If we got this far then the basic structure appears to be correct
                        m_valid = true;
                    }
                }
            }

            // Starting MPD level mapper 'default' set to the form that resulted from reconciling all the periods.
            // Might not be suitable in case there was drastic variation in adaptation set geometry. Any way
            // the positioning (VOD) or period transition (in case this parse() is from reload) should cause an updated to this.
            m_streamIdMapper = l_mapper;

            LOG_LOW("After reload: live periods: " + porting::lexical_cast<porting::string>(m_periods.size())
                + ", dead periods: " + porting::lexical_cast<porting::string>(deadPeriods.size()));

            // If the MPD does not talk about moving window (via
            // timeshift buffer depth, ghost periods are not of value.
            if (!deadPeriods.empty()) {
                if (m_timeShiftBufferDepthMs > 0) {
                    if(!m_ghostPeriod) {
                        m_ghostPeriod.reset(new GhostPeriod);
                    }

                    for(porting::vector<porting::shared_ptr<DashPeriod> >::iterator it = deadPeriods.begin(); it != deadPeriods.end(); ++it) {
                        m_ghostPeriod->copyDetailsFromPeriod(**it);
                    }
                }
                else
                {
                    LOG_MESSAGE("Ignoring dead periods (since timeShiftBufferDepth is unspecified (or 0).");
                }
            }
            m_liveElapsedAvailabilityMs = (m_liveElapsedAvailabilityMs - lastPeriodStartMs);

            // build mapping table
            // map representation 1 in adaptation set 1 in period 1 to "same representation in period 2, period 3, etc
            // detect disjoint representations, ones that are not present in every period
            // use mapping index for labels, instead of representation ids
            // map audio to audio, video to video, subtitle to subtitle

            // for each period
            //   for each AS
            //     for each representation
            //       do we already have a mapping entry for this representation?
            //       if not, generate new mapping id and create mapping entry
            // check for p/a/r with no mapping
            // check for contiguous mappings across periods

            // when doing refresh streams/subchannels, use mapping entries as labels
            // when decoding labels, look up representation against mapping entry

            // todo fuzzy matching of bandwidth/resolution, what is close enough?
            // todo live case, start with ghost period? perform before dead periods removed?
            int nextId = 1000;
            typedef porting::map<abr_uint64_t, int> bandwidth_to_id_map;
            typedef porting::map<abr_uint64_t, bandwidth_to_id_map> resolution_to_bandwidth_to_id_map;
            typedef porting::map<porting::string, resolution_to_bandwidth_to_id_map> lang_to_resolution_to_bandwidth_to_id_map;
            typedef porting::map<porting::string, lang_to_resolution_to_bandwidth_to_id_map> codec_to_lang_to_resolution_to_bandwidth_to_id_map;
            typedef porting::map<porting::string, codec_to_lang_to_resolution_to_bandwidth_to_id_map> contentType_to_codec_to_lang_to_resolution_to_bandwidth_to_id_map;
            contentType_to_codec_to_lang_to_resolution_to_bandwidth_to_id_map internalIdMap;
            for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {

                porting::vector<DashRoutingInfo> representations = (*iter)->getAdaptationSetList(true);
                for (porting::vector<DashRoutingInfo>::const_iterator rep = representations.begin(); rep != representations.end(); ++rep) {
                    const porting::string& contentType = rep->getAdapId().m_contentType;
                    porting::string intermediateCodec;
                    if( !rep->getAdapId().m_codec.empty()) {
                        intermediateCodec = rep->getAdapId().m_codec;
                    } else {
                        intermediateCodec = rep->getRepId().m_codecs;
                    }
                    const porting::string& codec = intermediateCodec;
                    const porting::string& lang = rep->getAdapId().m_lang;
                    const abr_uint64_t resolution = rep->getRepId().m_pixelCount;
                    const abr_uint64_t bandwidth = rep->getRepId().m_bandwidth;
                    int representation_internal_id = 0;
                    contentType_to_codec_to_lang_to_resolution_to_bandwidth_to_id_map::iterator it1 = internalIdMap.find(contentType);
                    if (it1 != internalIdMap.end()) {
                        // seen this content type before
                        codec_to_lang_to_resolution_to_bandwidth_to_id_map::iterator it2 = it1->second.find(codec);
                        if (it2 != it1->second.end()) {
                            // seen this codec before
                            lang_to_resolution_to_bandwidth_to_id_map::iterator it3 = it2->second.find(lang);
                            if (it3 != it2->second.end()) {
                                // seen this lang before
                                resolution_to_bandwidth_to_id_map::iterator it4 = it3->second.find(resolution);
                                if (it4 != it3->second.end()) {
                                    // seen this resolution before
                                    bandwidth_to_id_map::iterator it5 = it4->second.find(bandwidth);
                                    if (it5 != it4->second.end()) {
                                        // seen this bandwidth before
                                        representation_internal_id = it5->second;
                                    } else {
                                        // new bandwidth
                                        it4->second[bandwidth] = nextId;
                                        representation_internal_id = nextId;
                                        ++nextId;
                                    }
                                } else {
                                    // new resolution
                                    it3->second[resolution][bandwidth] = nextId;
                                    representation_internal_id = nextId;
                                    ++nextId;
                                }
                            } else {
                                // new lang
                                it2->second[lang][resolution][bandwidth] = nextId;
                                representation_internal_id = nextId;
                                ++nextId;
                            }
                        } else {
                            // new codec
                            it1->second[codec][lang][resolution][bandwidth] = nextId;
                            representation_internal_id = nextId;
                            ++nextId;
                        }
                    } else {
                        // new content type
                        internalIdMap[contentType] = codec_to_lang_to_resolution_to_bandwidth_to_id_map();
                        internalIdMap[contentType][codec][lang][resolution][bandwidth] = nextId;
                        representation_internal_id = nextId;
                        ++nextId;
                    }
                    (*iter)->assignInternalId(*rep, representation_internal_id);
                }
            }
            LOG_MESSAGE("Found " + porting::lexical_cast<porting::string>(nextId - 1000) + " unique representations");
            porting::map<int, int> countPeriods;
            for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
                porting::set<int> idsInThisPeriod;
                porting::vector<DashRoutingInfo> representations = (*iter)->getAdaptationSetList(true);
                for (porting::vector<DashRoutingInfo>::const_iterator rep = representations.begin(); rep != representations.end(); ++rep) {
                    int id = rep->getRepId().m_internalId;
                   /* LOG_MESSAGE("Period: " + (*iter)->getId()
                        + " AdaptationSet: " + rep->getAdapId().m_id
                        + " Representation: " + rep->getRepId().m_id
                        + " Internal Id: " + porting::lexical_cast<porting::string>(id));*/

                    if (id == 0) {
                        LOG_ERROR("Unexpected unassigned internal id");
                    }

                    if (idsInThisPeriod.count(id) != 0) {
                        LOG_ERROR("Reused internal id");
                    } else {
                        idsInThisPeriod.insert(id);
                    }

                    porting::map<int, int>::iterator idCounter = countPeriods.find(id);
                    if (idCounter == countPeriods.end()) {
                        countPeriods[id] = 1;
                    } else {
                        countPeriods[id] += 1;
                    }
                }
            }
            for (porting::map<int, int>::const_iterator idCount = countPeriods.begin(); idCount != countPeriods.end(); ++idCount) {
                LOG_MESSAGE("Internal ID: " + porting::lexical_cast<porting::string>(idCount->first)
                    + " used in " + porting::lexical_cast<porting::string>(idCount->second) + " periods, "
                    + porting::lexical_cast<porting::string>((idCount->second * 100) / (double)m_periods.size())  + "%");
            }
            /*if (!m_periods.empty()) {
                porting::vector<DashRoutingInfo> firstPeriodRepresentations = m_periods[0]->getAdaptationSetList(true);

                for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
                    for (porting::vector<DashRoutingInfo>::const_iterator rep = firstPeriodRepresentations.begin(); rep != firstPeriodRepresentations.end(); ++rep) {
                        DashRoutingInfo info = findMatchingRepresentation(*rep, m_periods[0].get(), (*iter).get());
                        if (info.getAdapId().m_id.empty()) {
                            LOG_WARNING("No match between period " + m_periods[0]->getId() + " adaptationSet " + rep->getAdapId().m_id + " rep " + rep->getRepId().m_id + " and period " + (*iter)->getId());
                        } else {
                            if (info.getRepId().m_internalId != rep->getRepId().m_internalId) {
                                LOG_WARNING("Match but different internal Ids assigned!: " + porting::lexical_cast<porting::string>(info.getRepId().m_internalId) + " != " + porting::lexical_cast<porting::string>(rep->getRepId().m_internalId));
                            } else {
                                LOG_MESSAGE("Match between period " + m_periods[0]->getId() + " adaptationSet " + rep->getAdapId().m_id + " rep " + rep->getRepId().m_id + " and period " + (*iter)->getId());
                            }
                        }
                    }
                }
            }*/
        } else {
            LOG_ERROR("No MPD node found or MPD being ignored since its old.");
        }
    } else {
        LOG_ERROR("Unable to parse XML structure");
    }

    // Log an error if the MPD structure is ... lacking in some way
    if (!m_valid) {
        LOG_ERROR("DASH - MPD structure is invalid");
    }
    return m_valid;
}

bool DashMPD::isValid() const {
    return m_valid;
}

/// Template class mainly for use by the DashMPD::findMatchingRepresentation()
template<typename T> class SpecificityRatchet {
    int m_curDepth;
    int m_depth;
    T&  m_ratchetedRef;
public:
    /// Pass a references to the object to be 'maintained'.
    SpecificityRatchet(T& r) : m_curDepth(1), m_depth(0), m_ratchetedRef(r) {};

    /// Resets for another excursion into the attribute comparisons.
    void reset() { m_curDepth = 1; };

    /// When condition is met and the stored 'depth' (read - a crude indicator
    // of specificity is lesser than the current depth (i.e. have a match which
    // is more specific than what we have earlier), update the stored value and
    // note down the 'depth'. Effectively the value is updated only if more
    // specfic attribute set matches.
    void operator()(bool condition, const T& updated) {
        if (condition && (m_curDepth > m_depth)) {
            m_ratchetedRef = updated;
            m_depth = m_curDepth;
        }
        m_curDepth ++;
    };
};

DashRoutingInfo DashMPD::findMatchingRepresentation(const DashRoutingInfo& info, const DashPeriod* period2) const {
    if (period2 == NULL) {
        // error
    }

    DashRoutingInfo fuzzyPixelCount;
    DashRoutingInfo fuzzyBandwidth;
    DashRoutingInfo nextBestRep;
    SpecificityRatchet<DashRoutingInfo> ratchet(nextBestRep);
    int64_t fuzzyPC_distance = porting::numeric_limits<int64_t>::max();
    int64_t fuzzyB_distance = porting::numeric_limits<int64_t>::max();

    porting::vector<DashRoutingInfo> representations;
    if (info.getIframeAdaptationsOnly()) {
        representations = period2->getAdaptationSetList(true, true);
        /////////////////// To make use of only lowest bandwidth representation//////////////////
        // This is only a temporary addition for representation selection.
        if (!representations.empty()) {
            porting::vector<DashRoutingInfo>::iterator lowestBandwidthRep = representations.begin();
            porting::uint64_t lowestBandwidth = lowestBandwidthRep->getRepId().m_bandwidth;
            for (porting::vector<DashRoutingInfo>::iterator rep = representations.begin(); rep != representations.end(); ++rep) {
               if (rep->getRepId().m_bandwidth < lowestBandwidth) {
                   lowestBandwidthRep = rep;
                   lowestBandwidth = rep->getRepId().m_bandwidth;
               }
            }
            DashRoutingInfo finalRep = *lowestBandwidthRep;
            representations.clear();
            representations.push_back(finalRep);
        }
        /////////////////// To make use of only lowest bandwidth representation//////////////////
    } else {
        representations = period2->getAdaptationSetList(true);
    }

    for (porting::vector<DashRoutingInfo>::const_iterator rep = representations.begin(); rep != representations.end(); ++rep) {
        ratchet.reset();
        if ((rep->getAdapId().m_dashTrickModeType == getDashTrickModeType()) || (info.getIframeAdaptationsOnly())) {
            if ((info.getAdapId().m_contentType.empty() || rep->getAdapId().m_contentType == info.getAdapId().m_contentType)) {

                ratchet(!info.getAdapId().m_contentType.empty(), *rep);
                if (info.getAdapId().m_codec.empty() ||
                    (rep->getAdapId().m_codec == info.getAdapId().m_codec) ||
                    (info.getAdapId().m_codec == rep->getRepId().m_codecs)) {
                    ratchet(!info.getAdapId().m_codec.empty(), *rep);
                    if(info.getAdapId().m_lang.empty() || rep->getAdapId().m_lang == info.getAdapId().m_lang) {

                        ratchet(!info.getAdapId().m_lang.empty(), *rep);
                        if ( info.getAdapId().m_flags  == 0 || (info.getAdapId().m_flags  == rep->getAdapId().m_flags)) {

                            ratchet(info.getAdapId().m_flags != 0, *rep);
                            if (info.getRepId().m_pixelCount == 0 || rep->getRepId().m_pixelCount == info.getRepId().m_pixelCount) {
                                if (info.getRepId().m_bandwidth == 0 || rep->getRepId().m_bandwidth == info.getRepId().m_bandwidth) {
                                    // If everything else matches and we're looking for a subtitle track with a specific ID we'll
                                    // do a double check here of the ID just in case we have multiple subtitle tracks with the same
                                    // lang, flags etc.
                                    if (info.getAdapId().m_contentType != "text" || info.getAdapId().m_id.empty() || rep->getAdapId().m_id == info.getAdapId().m_id) {
                                        return *rep;
                                    }
                                }
                                // If we're after a specific bandwidth and we don't have an exact match we do a fuzzy one
                                if (info.getRepId().m_bandwidth != 0 && rep->getRepId().m_bandwidth != 0) {
                                    int64_t distance = info.getRepId().m_bandwidth - rep->getRepId().m_bandwidth;
                                    if (distance < 0) {
                                        distance = -distance;
                                    }
                                    if (distance < fuzzyB_distance) {
                                        fuzzyB_distance = distance;
                                        fuzzyBandwidth = *rep;
                                    }
                                    // Check the pixel count here as well if we were after a specific value.
                                    if (info.getRepId().m_pixelCount != 0) {
                                        // Distance for pixel count will always be zero if we're in this branch of code.
                                        fuzzyPC_distance = 0;
                                        fuzzyPixelCount = *rep;
                                    }
                                }
                            }
                            // If we're after a specific pixel count and we don't have an exact match we do a fuzzy one
                            if (info.getRepId().m_pixelCount != 0 && rep->getRepId().m_pixelCount != 0) {
                                int64_t distance = info.getRepId().m_pixelCount - rep->getRepId().m_pixelCount;
                                if (distance < 0) {
                                    distance = -distance;
                                }
                                if (distance < fuzzyPC_distance) {
                                    fuzzyPC_distance = distance;
                                    fuzzyPixelCount = *rep;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (fuzzyBandwidth.getRepId().m_internalId != 0 && fuzzyPixelCount.getRepId().m_internalId != 0) {
        if (fuzzyB_distance < fuzzyPC_distance) {
            return fuzzyBandwidth;
        } else {
            return fuzzyPixelCount;
        }
    }
    if (fuzzyBandwidth.getRepId().m_internalId != 0) {
        return fuzzyBandwidth;
    }
    if (fuzzyPixelCount.getRepId().m_internalId != 0) {
        return fuzzyPixelCount;
    }
    return nextBestRep;
}

DashRoutingInfo DashMPD::findRoutingInfoById(const DashRoutingInfo& routingInfo) const {
    DashRoutingInfo info = routingInfo;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        if (info.getPeriodId().m_id.empty() || (*iter)->getMatchingId().m_id == info.getPeriodId().m_id) {
            porting::vector<DashRoutingInfo> representations = (*iter)->getAdaptationSetList(true, routingInfo.getIframeAdaptationsOnly());
            for (porting::vector<DashRoutingInfo>::const_iterator rep = representations.begin(); rep != representations.end(); ++rep) {
                if (info.getAdapId().m_id.empty() || rep->getAdapId().m_id == info.getAdapId().m_id) {
                    if (info.getRepId().m_id.empty() || rep->getRepId().m_id == info.getRepId().m_id) {
                        return *rep;
                    }
                }
            }
        }
    }
    return info;
}

DashRoutingInfo DashMPD::findRoutingInfoByIndex(const DashRoutingInfo& routingInfo, const unsigned long referenceIndex, const unsigned long targetIndex) const {
    // We need to find the Period that contains the specified segment index so - walk through all my periods
    unsigned int segmentStart = 0;
    unsigned int segmentCount = 0;

    DashAdaptationSetID asId;
    asId.m_contentType = routingInfo.getAdapId().m_contentType;
    asId.m_codec = routingInfo.getAdapId().m_codec;
    asId.m_lang = routingInfo.getAdapId().m_lang;
    asId.m_flags = routingInfo.getAdapId().m_flags;
    if(routingInfo.getIframeAdaptationsOnly()) {
        asId.m_dashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    } else {
        asId.m_dashTrickModeType = routingInfo.getAdapId().m_dashTrickModeType;
    }

    RepresentationID repId;
    repId.m_bandwidth = routingInfo.getRepId().m_bandwidth;
    repId.m_pixelCount = routingInfo.getRepId().m_pixelCount;
    repId.m_internalId = routingInfo.getRepId().m_internalId;

    DashRoutingInfo genericInfo(PeriodID(), asId, repId, routingInfo.getIframeAdaptationsOnly());
    if (m_ghostPeriod) {
        segmentCount = m_ghostPeriod->getSegmentCount(genericInfo);
        // while we could include the ghost duration here, the FileParserBase classes assume that segment time offsets reset to 0 whenever the playlist is reloaded
        // arguably, this is design flaw in the M3u8FileParser and we should behave better.
        // @TODO_TechDebt might be worth adding an extra parameter to request duration relative to start of first playlist ever seen?
        //segmentRequestInfo.seekPosition = m_ghostPeriod->getDuration();
        segmentStart = segmentCount;
    }
    PeriodIter referencePeriod = m_periods.end();
    if (!routingInfo.getPeriodId().m_id.empty()) {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            if (routingInfo.getPeriodId().m_id == (*iter)->getId()) {
                referencePeriod = iter;
                break;
            }
        }
    } else {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && referencePeriod == m_periods.end(); ++iter) {
            DashRoutingInfo periodRoutingInfo = findMatchingRepresentation(genericInfo, iter->get());
            if (periodRoutingInfo.getRepId().m_id.empty()) {
                DashRoutingInfo genericRep(genericInfo.getPeriodId(), genericInfo.getAdapId(), RepresentationID());
                periodRoutingInfo = findMatchingRepresentation(genericRep, iter->get());
            }
            // Segment index begins at zero - therefore once the segment count exceeds the
            // required segment index then we know we have the right period
            segmentCount += (*iter)->getSegmentCount(periodRoutingInfo);
            if (segmentCount > referenceIndex) {
                referencePeriod = iter;
            }
        }
    }
    segmentCount = segmentStart;
    PeriodIter targetPeriod = m_periods.end();
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && targetPeriod == m_periods.end(); ++iter) {
        DashRoutingInfo periodRoutingInfo = findMatchingRepresentation(routingInfo, iter->get());
        if (periodRoutingInfo.getRepId().m_id.empty()) {
            // no match
            DashRoutingInfo genericRep(routingInfo.getPeriodId(), routingInfo.getAdapId(), RepresentationID());
            periodRoutingInfo = findMatchingRepresentation(genericRep, iter->get());
        }
        // Segment index begins at zero - therefore once the segment count exceeds the
        // required segment index then we know we have the right period
        segmentCount += (*iter)->getSegmentCount(periodRoutingInfo);
        if (segmentCount > targetIndex) {
            targetPeriod = iter;
        }
    }
    if (referencePeriod != m_periods.end() && targetPeriod != m_periods.end()) {
        return findMatchingRepresentation(routingInfo, targetPeriod->get());
    } else {
        return DashRoutingInfo();
    }
}



porting::uint64_t DashMPD::getMinimumUpdatePeriodMs() const {
    return m_minimumUpdatePeriodMs;
}

porting::uint64_t DashMPD::getMediaPresentationDuration() const {
    return m_mediaPresentationDurationMs;
}

porting::uint64_t DashMPD::getLiveElapsedAvailabilityMs() const {
    return m_liveElapsedAvailabilityMs;
}

porting::uint64_t DashMPD::getEpochTimeElapsedSinceMpdPublishTime() const {
    return m_gapBetweenCurrentAndPublishedTime;
}

porting::uint64_t DashMPD::getAvailabilityStartTime() const {
    return m_availabilityStartTimeMs.isValid() ? m_availabilityStartTimeMs() : 0;
}

porting::uint64_t DashMPD::getPublishTime() const {
    return m_publishTimeMs.isValid() ? m_publishTimeMs() : 0;
}

const UtcTimeInstant& DashMPD::getNow() const {
    return m_nowMs;
}

porting::uint64_t DashMPD::getTimeShiftBufferDepthMs() const {
    return m_timeShiftBufferDepthMs;
}

ABR_ASSET_TYPE DashMPD::getAssetType() const {
    return m_assetType;
}

porting::uint64_t DashMPD::getDuration(bool onlyCountTimeInMPD) const {

    // Initialise the return value
    porting::uint64_t durationMs = 0;

    if(m_ghostPeriod && !onlyCountTimeInMPD) {
        durationMs += m_ghostPeriod->getDuration();
    }

    // If we have the MPD@mediaPresentationDuration attribute then use it
    if (m_mediaPresentationDurationMs) {
        durationMs += m_mediaPresentationDurationMs;
    } else {
        // Otherwise add up the duration of all the periods
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            //Add the segments found in this period
            durationMs += (*iter)->getDuration();
        }
    }

    return durationMs;
}


unsigned int DashMPD::getSegmentCount(const DashRoutingInfo &routingInfo) const {

    // Initialise the segment count
    unsigned int segmentCount = 0;

    if(m_ghostPeriod) {
        segmentCount += m_ghostPeriod->getSegmentCount(routingInfo);
    }

    PeriodIter refPeriod = m_periods.begin();
    if (!routingInfo.getPeriodId().m_id.empty()) {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            if ((*iter)->getId() == routingInfo.getPeriodId().m_id) {
                refPeriod = iter;
                break;
            }
        }
    }

    // Walk through all periods
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        DashRoutingInfo periodRoutingInfo = findMatchingRepresentation(routingInfo, iter->get());
        if (periodRoutingInfo.getRepId().m_id.empty()) {
            // no match
            DashRoutingInfo genericRep(routingInfo.getPeriodId(), routingInfo.getAdapId(), RepresentationID());
            periodRoutingInfo = findMatchingRepresentation(genericRep, iter->get());
        }

        //Add the segments found in this period
        segmentCount += (*iter)->getSegmentCount(periodRoutingInfo);
    }

    return segmentCount;
}

int DashMPD::getChunkLengthMs(const DashRoutingInfo& routingInfo) const {

    //Initialise the return value
    porting::uint64_t result = 0;

    SegmentRequestInfo segmentRequestInfo;
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);
    if (segmentInfo.get()) {
        result =
             DashCommon::convertTimescaleToMs(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION),
                                              segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE));
    }
    if( result == 0 ) {
        // Get the duration of the active MPD in ms
        porting::uint64_t durationMs = getDuration();

        // Get the active segment count across the MPD
        unsigned int segmentCount = (getAssetType() == ABR_ASSET_TYPE_LIVE) ? getSegmentsHeldByServer(routingInfo) : getSegmentCount(routingInfo);
        // unsigned int segmentCount = getSegmentCount(routingInfo);
        //Work out the average
        if (segmentCount) {
            result = static_cast<porting::uint64_t>(static_cast<double>(durationMs) / static_cast<double>(segmentCount));
        }
    }

    return static_cast<int>(result);
}

bool DashMPD::isSubsegmentVOD(const DashRoutingInfo& routingInfo) const{
    bool isSubSegment = false;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        //Add the segments found in this period
        SegmentRequestInfo segmentRequestInfo;
        porting::shared_ptr<DashSegmentInfo> info = (*iter)->getSegmentInfo(routingInfo, segmentRequestInfo);
        if(info) {
            if(info->getType() == DashSegmentInfo::SEGMENT_INFO_BASE) {
                isSubSegment = true;
                break;
            }
        }
    }
    return isSubSegment;
}


uint32_t DashMPD::getSegmentsHeldByServer(const DashRoutingInfo& routingInfo) const {
    uint32_t retVal = porting::numeric_limits<uint32_t>::max(); // ... infinite

    if (m_assetType == ABR_ASSET_TYPE_LIVE) {
        if (m_timeShiftBufferDepthMs > 0) {
            SegmentRequestInfo segmentRequestInfo;
            porting::shared_ptr<DashSegmentInfo> segmentInfo =
                getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);

            if (segmentInfo.get()) {
                uint64_t avgSegmentDurationMs =
                    DashCommon::convertTimescaleToMs(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION),
                                                     segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE));
                // Makes sense only on single period MPDs.
                if ((m_periods.size() == 1) && (!segmentInfo->isTimelineAvailable()) && (avgSegmentDurationMs > 0)) {
                    retVal = static_cast<uint32_t>(m_timeShiftBufferDepthMs/avgSegmentDurationMs);
                }
                else
                {
                    uint32_t segmentCount = 0;
                    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
                        segmentCount += static_cast<uint32_t>((*iter)->getSegmentCountUnaligned(routingInfo));
                    }

                    if(segmentCount > 0) {
                        retVal = segmentCount;
                    }
                }
            }
        } else {
            // This is technically not allowed by the DASH spec, but is what our VOD-to-Live script generates
            uint32_t segmentCount = 0;
            for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
                segmentCount += (*iter)->getSegmentCount(routingInfo);
            }
            retVal = segmentCount;
        }
    } else {
        retVal = getSegmentCount(routingInfo);
    }

    return retVal;
}


void DashMPD::getSegmentRange(const DashRoutingInfo &routingInfo, unsigned long &startChunk, unsigned long &endChunk) const {

    // Set the start number
    startChunk = 0;

    // Work out the end chunk number
    endChunk = getSegmentCount(routingInfo) - 1;
    uint32_t persistentSegmentsOnServer = getSegmentsHeldByServer(routingInfo);
    if ((endChunk + 1 - startChunk) > persistentSegmentsOnServer) {
        startChunk = (endChunk + 1 - persistentSegmentsOnServer);
    }

    LOG_LOW("DashMPD::getSegmentRange("+ routingInfo.getAdapId().m_contentType + "): [" +
            porting::lexical_cast<porting::string>(startChunk) + ", " +
            porting::lexical_cast<porting::string>(endChunk) + "], persist = " +
            porting::lexical_cast<porting::string>(persistentSegmentsOnServer));
}

void DashMPD::getIframeSegmentRange(porting::vector<ABR_SEGMENT_INIT_INFO>& rangeInfo) {
    unsigned long startChunk = 0, endChunk = 0, prevEndChunk = 0;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        porting::vector< DashRoutingInfo > incomingAdaptationList = (*iter)->getAdaptationSetList(false, true);
        /// @TODOD Currently fetching only Adaptation sets, if we have multiple representations within the adaptation then we need to accomodate that and
        /// choose the appropriate one. Also using only the first Iframe adaptation set for the period. Probability of having multiple Iframe adaptations
        /// looks bleak.
        if(incomingAdaptationList.size() != 0) {
            unsigned long segmentCount = (*iter)->getSegmentCount(incomingAdaptationList.front());
            if (segmentCount != 0) {
                endChunk = prevEndChunk + segmentCount;
                prevEndChunk = endChunk;
                ABR_SEGMENT_INIT_INFO range = {startChunk, (endChunk - 1), static_cast<unsigned long>((*iter)->getDuration())};
                rangeInfo.push_back(range);
                startChunk = endChunk;
            }
        } else {
            unsigned long segmentCount = (*iter)->getSegmentCount((*iter)->getAdaptationSetList(false).front());
            if (segmentCount != 0) {
                endChunk = prevEndChunk + segmentCount;
                prevEndChunk = endChunk;
                ABR_SEGMENT_INIT_INFO range = {0, 0, static_cast<unsigned long>((*iter)->getDuration())};
                rangeInfo.push_back(range);
                startChunk = endChunk;
            }
        }
    }
}

void DashMPD::getFullSubChannelDetails(const DashRoutingInfo& routingInfo, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    if (routingInfo.getPeriodId().m_id.empty()) {
        // Assume at this point that all periods will have the same set of representations.
        if (!m_periods.empty()) {
            m_periods[0]->getFullSubChannelDetails(routingInfo.getAdapId(), subChanCollection);
        }
    } else {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            if ((*iter)->getId() == routingInfo.getPeriodId().m_id) {
                (*iter)->getFullSubChannelDetails(routingInfo.getAdapId(), subChanCollection);
                break;
            }
        }
    }
}

ByteRangeUri DashMPD::generateURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo, bool &valid) const {
    // Initialise the return string
    ByteRangeUri uri;
    valid = false;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    //segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    segmentRequestInfo.baseUrl = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Find the segmentInfo object that relates to this segment index
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);

    if (segmentInfo.get()) {
        // Generate the URI according to the segment info
        uri = segmentInfo->generateURI(segmentRequestInfo, valid);
    }

    return uri;
}

ByteRangeUri DashMPD::generateInitURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    ByteRangeUri uri;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    //segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    segmentRequestInfo.baseUrl = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Find the segmentInfo object that relates to this segment index
    porting::shared_ptr<DashSegmentInfo> segmentInfo =
        getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);

    if (segmentInfo.get()) {
        // Generate the URI according to the segment info
        uri = segmentInfo->generateInitURI(segmentRequestInfo);
    }

    return uri;
}

ByteRangeUri DashMPD::generateIndexURI(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    ByteRangeUri uri;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    //segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    segmentRequestInfo.baseUrl = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Find the segmentInfo object that relates to this segment index
    porting::shared_ptr<DashSegmentInfo> segmentInfo =
        getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);

    if (segmentInfo.get()) {
        // Generate the URI according to the segment info
        uri = segmentInfo->generateIndexURI(segmentRequestInfo);
    }

    return uri;
}

bool DashMPD::setIndexSegment(const DashRoutingInfo& routingInfo, porting::shared_ptr<porting::vector<char> > indexSegment) {
    bool result = false;
    // Create dummy segmentRequestInfo
    SegmentRequestInfo segmentRequestInfo;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        porting::shared_ptr<DashSegmentInfo> segmentInfo = (*iter)->getSegmentInfo(routingInfo, segmentRequestInfo);
        if(segmentInfo) {
            result = segmentInfo->setIndexSegment(indexSegment);
            break;
        }
    }
    return result;
}

bool DashMPD::isIndexSegmentReady(const DashRoutingInfo& routingInfo) const {
    bool result = false;
    // Create dummy segmentRequestInfo
    SegmentRequestInfo segmentRequestInfo;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        porting::shared_ptr<DashSegmentInfo> segmentInfo = (*iter)->getSegmentInfo(routingInfo, segmentRequestInfo);
        if(segmentInfo) {
            result = segmentInfo->isIndexSegmentReady();
            break;
        }
    }
    return result;
}

unsigned long DashMPD::getSegmentIndexForSeekPosition(const DashRoutingInfo& routingInfo, const porting::uint64_t seekPosMs) const {

    //Initialise the return value
    unsigned long segmentIndex = 0;

    // We need to find the Period that contains the seekPosMs so - walk through all my periods
    porting::uint64_t duration = 0;
    porting::uint64_t durationStart = 0;

    if(m_ghostPeriod) {
        segmentIndex = m_ghostPeriod->getSegmentCount(routingInfo);
    }

    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {

        // Once the duration exceeds the seekPosMs we are looking for then we know we have the right period
        duration += (*iter)->getDuration();

        if (duration >= seekPosMs) {
            // Get the period to work out the segment index where the seekPosMs occurs (index starts at zero)
            segmentIndex += (*iter)->getSegmentIndexForSeekPosition(routingInfo, seekPosMs - durationStart);
            break;
        }

        //Keep the duration start and segment count updated
        else {
            durationStart = duration;
            unsigned int segmentCount = (*iter)->getSegmentCount(routingInfo);
            // Non-exact match.
            if ((segmentCount == 0) && ((*iter).get())) {
                const DashRoutingInfo routingInfoFuzzy = findMatchingRepresentation(routingInfo, iter->get());
                segmentCount = (*iter)->getSegmentCount(routingInfoFuzzy);
            }
            segmentIndex += segmentCount;
        }
    }

    //rebase the segment index
    return segmentIndex;
}

void DashMPD::getSegmentIndexSkippingPeriods(const DashRoutingInfo& routingInfo,
                                             const unsigned long fromIndex,
                                             const int periodSkipCount,
                                             bool forward,
                                             unsigned long &toIndex,
                                             porting::string &toPeriod) const {
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(fromIndex);

    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);
    if (!segmentInfo.get()) {
        LOG_WARNING("getSegmentIndexSkippingPeriods: No segment Info for segment number " + porting::lexical_cast<porting::string>(fromIndex) + ". Unusable routing info ? Bailing out.");
        return;
    }

    const DashPeriod *fromPeriod = segmentInfo->getPeriod();

    // TODO: Live and dynamic PLs will be broken, consider ghost periods as well.
    porting::uint64_t periodStartPos = 0 , periodEndPos = 0;
    unsigned long start, end;
    getSegmentRange(routingInfo, start, end);

    if (periodSkipCount == 0) {
        // Current use involves an already advanced-by-1 value being given in fromIndex.
        // We return the same value.
        toIndex = fromIndex;
    }
    else if (forward)
    {
        PeriodIter iter = m_periods.begin();
        // Get to the current period
        for (; (iter != m_periods.end()) && ((*iter)->getId() != fromPeriod->getId()); ++iter) {
            DurationMs periodDuration = (*iter)->getDuration();
            periodStartPos += periodDuration;
        }
        // Skip over number mentioned.
        int countDown = periodSkipCount;
        for (; (iter != m_periods.end()) && (countDown > 0); ++iter, --countDown) {
            DurationMs periodDuration = (*iter)->getDuration();
            periodStartPos += periodDuration;
        }
        if (iter == m_periods.end()) {
            toIndex = end+1; // Forward 'sentinel' value is the segment outside
            toPeriod = "";
        } else {
            // The +1 is to push the 'selection' off the edge of the computed point in time.
            toIndex = getSegmentIndexForSeekPosition(routingInfo, periodStartPos+1);
            toPeriod = (toIndex > end) ? "" : (*iter)->getId();
        }
    }
    else
    {
        PeriodList::const_reverse_iterator iter = m_periods.rbegin(), fullIter = m_periods.rbegin();
        // need periodStartPos to start with total asset duration but, getDuration() takes MPD@mediaPresentationDuration
        // which might not help us with the margins in the following logic if its not exact.
        // [ .. <- .. <- .. <- .. <- .. <- .. ] fullIter
        // [                 Stop <- .. <- .. ] iter
        for (; fullIter != m_periods.rend(); ++fullIter) {
            DurationMs periodDuration = (*fullIter)->getDuration();
            periodEndPos += periodDuration;
            if ((iter != m_periods.rend()) && ((*iter)->getId() != fromPeriod->getId())) {
                periodEndPos -= periodDuration;
                iter ++;
            }
        }
        // subtract duration of period to get relative start offset from begin.
        periodStartPos = periodEndPos - (*iter)->getDuration();

        // Skip over number mentioned.
        int countDown = periodSkipCount;
        for (; (iter != m_periods.rend()) && (countDown > 0); ++iter, --countDown) {
            DurationMs periodDuration = (*iter)->getDuration();
            periodStartPos -= periodDuration;
        }

        if (iter == m_periods.rend() || (periodStartPos == 0)) {
            toIndex = start - 1; // reverse 'sentinel' value is the segment outside
            toPeriod = "";
        } else {
            toIndex = getSegmentIndexForSeekPosition(routingInfo, periodStartPos);
            toPeriod = (*iter)->getId();
            if (toIndex < start) {
                toPeriod = "";
            }
        }
    }

    LOG_LOW("getSegmentIndexSkippingPeriods: " + (forward ? "FORWARD" : "REVERSE") + " From segment "
            + porting::lexical_cast<porting::string>(fromIndex) + " (PeriodId='" + (fromPeriod ? fromPeriod->getId() : "-Unknown-") + "') Skipping "
            + porting::lexical_cast<porting::string>(periodSkipCount) + " periods, to segment "
            + porting::lexical_cast<porting::string>(toIndex) + ((toIndex == (end+1)) ? " END" : "")
            + " (PeriodId='" + toPeriod + "')");
}

bool DashMPD::getSeekPositionForSegmentIndex(const DashRoutingInfo& routingInfo, const unsigned int segmentIndex, porting::uint64_t& duration) const {

    // Initialise the return value
    duration = 0;

    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = segmentIndex;

    // Find the SegmentInfo that relates to this segment
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo, false, true);
    if (segmentInfo.get()) {
        duration = segmentRequestInfo.seekPosition;
        return true;
    } else {
        LOG_ERROR("Unable to retrieve segment information for segment index " +
                  porting::lexical_cast<porting::string>(segmentIndex));
        return false;
    }
}

porting::string DashMPD::getFullBaseURL() const {
    //return Uri::concatenateURIs(m_documentLocation, m_baseURL);
    return UriCombine::concatenateURIs(m_documentLocation, m_baseURL);
}

bool DashMPD::getSegmentIndex(const DashRoutingInfo& routingInfo,
                              const porting::string &segmentURL,
                              unsigned long &segmentIndex) const {

    // Initialise the return flag
    bool found = false;
    SegmentRequestInfo segmentRequestInfo;
    /* For efficiencies sake we're going to search backwards from the
     * *end*. This will avoid a protracted iteration for live sessions that have
     * been rolling for a long time.
     */
    unsigned int segmentCount = getSegmentCount(routingInfo);

    // Find the segment URL in question
    for (segmentCount = getSegmentCount(routingInfo); segmentCount >= 0; --segmentCount) {
        bool valid; // Not used.
        segmentRequestInfo.segmentIndex = segmentCount;
        ByteRangeUri generatedURI = generateURI(routingInfo, segmentRequestInfo, valid);
        if(!generatedURI.getRelativeUri().empty()) {
            // set Absolute path
            //generatedURI.setAbsoluteUri(Uri(Uri::concatenateURIs(getFullBaseURL(), generatedURI.getRelativeUri())));
            generatedURI.setAbsoluteUri(Uri(UriCombine::concatenateURIs(getFullBaseURL(), generatedURI.getRelativeUri())));
        }
        if (generatedURI.getAbsoluteUri().toString() == segmentURL) {
            segmentIndex = segmentRequestInfo.segmentIndex;
            found = true;
            break;
        }
    }

    return found;
}

porting::shared_ptr<DashSegmentInfo> DashMPD::getSegmentInfoBySegmentIndex(const DashRoutingInfo& routingInfo,
                                                                           SegmentRequestInfo &segmentRequestInfo,
                                                                           bool fromFirstPlaylistEverSeen,
                                                                           bool includeExpiredSegments) const {
    // TODO: move to using DashCommon::ControlFlags
    // Illustration for making sense of the bits below:
    //
    //     0                  ->|               |<-- Valid segments (Usually TSBD wraps this region exactly).
    //     |                |   P1  |  P2 | P3  |
    //     |. . . . . . . . |:::####|#####|#####|
    //     |                |:::####|#####|#####|
    //     |<-- Ghost ----->| ->|   |<-- Valid segments in dying period
    //     |    period    ->|   |<--- expired segments in dying period.
    //    (a)              (b) (c) (d)
    //
    // 'fromFirstPlaylistEverSeen' controls the time we put in segmentRequestInfo.seekPosition as a outward
    // communication. WARNING: This flag has not been used in any use case yet and defaults to false.
    //
    // 'includeExpiredSegmeents' controls how we interpret segmentRequestInfo.segmentIndex, when true, we
    // consider it to have included the segments from (a) to (b) and (b) to (c) as well. When false, the
    // index 0 will correspond to segment at (c).
    //
    // In case of single period live, the 'expiry' happens entirely using the region (b) to (c), i.e.
    // no ghost period will be there and the stretch between (b) to (c) wont vanish at all (the way it does in
    // multiperiod as the dead period becomes ghost) and it will keep growing continuously.
    //
    // Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Initialise the seek position of the segmentrequestinfo structure - we will work it out on the way
    segmentRequestInfo.seekPosition = 0;

    // We need to find the Period that contains the specified segment index so - walk through all my periods
    unsigned int segmentStart = 0;
    unsigned int segmentCount = 0;

    if (includeExpiredSegments && m_ghostPeriod) {
        segmentCount = m_ghostPeriod->getSegmentCount(routingInfo);
        segmentStart = segmentCount;
        // while we could include the ghost duration here, the FileParserBase classes assume that segment time
        // offsets reset to 0 whenever the playlist is reloaded arguably, this is design flaw in the
        // M3u8FileParser and we should behave better.
        //
        // The 'side-effect' of filling segmentRequestInfo.seekPosition is affected by the flag
        // `fromFirstPlaylistEverSeen`. Setting it to true starts off the seek position at the end of ghost
        // period and 0 otherwise.
        if (fromFirstPlaylistEverSeen) {
            // Send a made-up position assuming an average for 'sane-ish' in case the index belongs
            // to ghost period and it (index) is supposed to be 'absolute' (includeExpiredSegments=true).
            if (segmentCount > segmentRequestInfo.segmentIndex) {
                if (segmentCount > 0) {
                    segmentRequestInfo.seekPosition =
                        (m_ghostPeriod->getDuration() * segmentRequestInfo.segmentIndex) / segmentCount;
                }
                return segmentInfo; // GhostPeriods are not Periods, so 'NULL' segmentInfo.
            } else {
                segmentRequestInfo.seekPosition = m_ghostPeriod->getDuration();
            }
        }
    }

    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && segmentInfo.get() == 0; ++iter) {
        DashRoutingInfo periodRoutingInfo = findMatchingRepresentation(routingInfo, iter->get());
        if (periodRoutingInfo.getRepId().m_id.empty()) {
            // no match
            DashRoutingInfo genericRep(routingInfo.getPeriodId(), routingInfo.getAdapId(), RepresentationID());
            periodRoutingInfo = findMatchingRepresentation(genericRep, iter->get());
        }
        // Segment index begins at zero - therefore once the segment count exceeds the
        // required segment index then we know we have the right period
        unsigned int segCount = (*iter)->getSegmentCount(periodRoutingInfo);
        unsigned int segCountUnaligned = (*iter)->getSegmentCountUnaligned(periodRoutingInfo);

        // In case of 'relative' index passed, we've to add the expired segments in dying
        // or only period in live.
        unsigned int expSegCount = segCount - segCountUnaligned;

        if (includeExpiredSegments) {
            segmentCount += segCount;
            // DashSegmentInfo::getDurationUntilSegmentIndex counts segment timeline which
            // includes the expired segments (incase of dying period or single period live).
            // So we dont have to offset the index by the expired segment count while querying
            // in case the index belongs to dying period or the only period in live.
            expSegCount = 0;
        } else {
            segmentCount += segCountUnaligned;
        }

        if (segmentCount > segmentRequestInfo.segmentIndex) {
            // Found it - Update the segmentIndex so that it represents the index within this period
            if(segmentRequestInfo.segmentIndex > 0){
                segmentRequestInfo.segmentIndex = segmentRequestInfo.segmentIndex - segmentStart + expSegCount;
            }

            // Finalise the seek position to the segment
            segmentRequestInfo.seekPosition += (*iter)->getDurationUntilSegmentIndex(periodRoutingInfo, segmentRequestInfo.segmentIndex);
            //we've to subtract distance of expired segment to get offset within active segments range.
            if ((segCount != segCountUnaligned) && (iter == m_periods.begin()) && (segmentRequestInfo.seekPosition > 0)) {
                segmentRequestInfo.seekPosition -= (*iter)->getDurationUntilSegmentIndex(periodRoutingInfo, segCount - segCountUnaligned);
            }

            // Get the period to find the SegmentInfo
            segmentInfo = (*iter)->getSegmentInfo(periodRoutingInfo, segmentRequestInfo);
            /// @TODO Currently this call will only return segmentInfo if a blank representationID is used
            //RepresentationID blankRepresentationID;
            //segmentInfo = (*iter)->getSegmentInfo(adaptationSetID, blankRepresentationID, segmentRequestInfo);
        } else {
            // Keep the segment start index updated
            segmentStart = segmentCount;

            // Keep the seek position updated
            segmentRequestInfo.seekPosition += (*iter)->getDuration(DashPeriod::CalculatedDurationForStream, routingInfo);

        }
    }

    return segmentInfo;
}

unsigned int DashMPD::getSegmentInfoForSegmentIndexRange(
    const DashRoutingInfo &routingInfo, const unsigned long start, const unsigned long end,
    IndexToSegmentInfoMap &segmentInfoMap, const size_t limit) const
{
    segmentInfoMap.clear();
    // The 'range' is invalid nothing to give back.
    if (end < start) {
        return 0;
    }

    unsigned long countToDispatch = end - start + 1;
    unsigned long dispatchedIndex = start;

    // If the range indicates too many to 'allocate' details for limit it to the 'limit'
    // segments towards the 'end'.
    if (countToDispatch > limit) {
        dispatchedIndex += (countToDispatch - limit);
        countToDispatch = limit;
    }
    unsigned int foundCount = 0;

    unsigned long segmentStart = 0; // Set to the period's start segment number.
    unsigned long segmentCount = 0;

    if(m_ghostPeriod) {
        segmentCount = m_ghostPeriod->getSegmentCount(routingInfo);
        segmentStart = segmentCount;
    }

    PeriodIter refPeriod = m_periods.begin();
    if (!routingInfo.getPeriodId().m_id.empty()) {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            if ((*iter)->getId() == routingInfo.getPeriodId().m_id) {
                refPeriod = iter;
                break;
            }
        }
    }
    porting::uint64_t seekPosition = 0;

    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && (foundCount < countToDispatch); ++iter) {
        DashRoutingInfo periodRoutingInfo = findMatchingRepresentation(routingInfo, iter->get());
        if (periodRoutingInfo.getRepId().m_id.empty()) {
            // no match
            DashRoutingInfo genericRep(routingInfo.getPeriodId(), routingInfo.getAdapId(), RepresentationID());
            periodRoutingInfo = findMatchingRepresentation(genericRep, iter->get());
        }

        porting::string suffix;
        unsigned long p_segmentCount = (*iter)->getSegmentCount(periodRoutingInfo);
        segmentCount += p_segmentCount;

        porting::vector<DurationMs> durations;

        if ((p_segmentCount > 0) && (dispatchedIndex >= segmentStart) && (dispatchedIndex < (segmentStart + p_segmentCount))) {
            // Durations of the following range inside period
            // [(dispatchedIndex - segmentStart), (dispatchedIndex - segmentStart) + min(period seg count, (countToDispatch-foundCount))]
            if ((countToDispatch - foundCount) < p_segmentCount) {
                p_segmentCount = (countToDispatch - foundCount); // Clip to the range if the period has too many.
            }

            unsigned long p_start = dispatchedIndex - segmentStart; // Period local index.
            unsigned long p_end = p_start + p_segmentCount - 1;
            SegmentRequestInfo reqInfo;
            porting::shared_ptr<DashSegmentInfo> segmentInfo = (*iter)->getSegmentInfo(periodRoutingInfo, reqInfo);

            durations.reserve(p_segmentCount);
            segmentInfo->getDurationOfSegmentRange(p_start, p_end, durations);
        }

        size_t count = 0;
        while ((foundCount < countToDispatch) && (segmentCount > dispatchedIndex)) {
            SegmentRequestInfo reqInfo;
            reqInfo.segmentIndex = (unsigned int)(dispatchedIndex - segmentStart);
            reqInfo.seekPosition =
                seekPosition + (*iter)->getDurationUntilSegmentIndex(periodRoutingInfo, reqInfo.segmentIndex);

            porting::shared_ptr<DashSegmentInfo> segmentInfo = (*iter)->getSegmentInfo(periodRoutingInfo, reqInfo);

            // Get the period to find the SegmentInfo
            struct AssociatedDashSegmentInfo associatedSegmentInfo =
                { reqInfo.segmentIndex,
                  (reqInfo.segmentIndex < durations.size()) ? durations[reqInfo.segmentIndex] : 0,
                  segmentInfo };

            segmentInfoMap.insert(porting::make_pair(dispatchedIndex, associatedSegmentInfo));

            dispatchedIndex++;
            foundCount++;
            count ++;
        }

        // Keep the segment start index updated
        segmentStart = segmentCount;
        // Keep the seek position updated
        seekPosition += (*iter)->getDuration();
    }

    return foundCount;
}

void DashMPD::getAllStreamData(SegmentRequestInfo &segmentRequestInfo,
                               porting::vector<ExtMediaStreamData> &extMediaData,
                               const DashRoutingInfo& routingInfo,
                               bool skipIframeStream)
{
    /* We need to find the Period that contains the specified segment index so -
     * walk through all the periods.
     */
    unsigned int segmentCount = 0;

    if(m_ghostPeriod) {
        segmentCount = m_ghostPeriod->getSegmentCount(routingInfo);
    }

    for (PeriodIter iter=m_periods.begin(); iter!=m_periods.end(); ++iter) {
        /* Segment index begins at zero - therefore once the segment count
         * exceeds the required segment index then we know we have the right
         * period
         */
        segmentCount += (*iter)->getSegmentCount(routingInfo);


        if (segmentCount > segmentRequestInfo.segmentIndex) {
            /* Found it - generate the ExtMediaStream data for this period and
             * break out of the loop
             */
            (*iter)->getAllStreamData(segmentRequestInfo, extMediaData, skipIframeStream);

            /* Load the 'sharper' map from the 'current' period to MPD level.
             * This is used by clueless DashFileParser::setAdaptationsetid()
             *
             * TODO: Have to update the bulk of use of getRoutingInfo() and getSegmentLabel()
             * vertical to honor the period somehow. */
            m_streamIdMapper = (*iter)->getStreamIdMapper();
            break;
        }
    }
}


bool DashMPD::checkStreamData() const
{
    for (PeriodIter iter=m_periods.begin(); iter!=m_periods.end(); ++iter) {
        /* Segment index begins at zero - therefore once the segment count
         * exceeds the required segment index then we know we have the right
         * period
         */
        if ((*iter)->getSegmentCount() > 0) {
            /* Found it - ask the period object to validate if all needed stream
             * details are available for the HOST negotiation via
             * refreshStreamsCallback()
             */
            return (*iter)->checkStreamData();
        }
    }

    return false;
}

porting::uint64_t DashMPD::getAccurateSegmentDurationMs(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const {

    // Initialise the return value
    porting::uint64_t durationMs = 0;
    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(segmentIndex);

    // Find the SegmentInfo that relates to this segment
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);
    if (segmentInfo.get()) {
        durationMs = segmentInfo->getDurationOfSegmentIndex(segmentRequestInfo.segmentIndex);
    } else {
        LOG_ERROR("Unable to retrieve segment information for segment index " +
                  porting::lexical_cast<porting::string>(segmentIndex));
    }

    return durationMs;
}


porting::uint64_t DashMPD::getSegmentStartTime(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const {

    // Initialise the return value
    porting::uint64_t segmentStartTime = 0;
    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(segmentIndex);

    // Find the SegmentInfo that relates to this segment
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);
    if (segmentInfo.get()) {
        // TODO: Here be dragons: DashSegmentInfo::getTimeOfSegmentIndex() This does a walk through the DashSegmentInfo::TimelineS
        // possibly including expired segments. So to properly support 'includeExpiredSegments = false' it would have
        // to discriminate between the expired and valid ones in the timeline members.
        segmentStartTime =
            DashCommon::convertTimescaleToMs(segmentInfo->getTimeOfSegmentIndex(segmentRequestInfo.segmentIndex),
                                             segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE));
    } else {
        LOG_ERROR("Unable to retrieve segment information for segment index (" + routingInfo.getAdapId().m_contentType + ") " +
                  porting::lexical_cast<porting::string>(segmentIndex));
    }

    return segmentStartTime;
}

DashAdaptationSetID DashMPD::matchContentType(const porting::string& contentType, size_t& matchingPeriodCount, const porting::string* nextPeriodId, const uint32_t& mediaFlags) {
    DashAdaptationSetID matchedAdaptation;
    matchingPeriodCount = 0;

    if(nextPeriodId && (!(nextPeriodId->empty()))) {
        PeriodIter i_period = m_periods.begin();
        for (PeriodIter iter = i_period; iter != m_periods.end(); ++iter) {
            if((*nextPeriodId == (*iter)->getMatchingId().m_id)) {
                i_period = iter;
                break;
            }
        }
        DashAdaptationSetID asID = (*i_period)->matchContentType(contentType, mediaFlags);
        if (asID.m_contentType == contentType) {
            if (matchingPeriodCount < 1)
                matchedAdaptation = asID;
            matchingPeriodCount++;
        }
    } else {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            DashAdaptationSetID asID = (*iter)->matchContentType(contentType, mediaFlags);
            if (asID.m_contentType == contentType) {
                if (matchingPeriodCount < 1)
                    matchedAdaptation = asID; // Hold on to the first one.
                matchingPeriodCount++;
            }
        }
    }
    return matchedAdaptation;
}

bool DashMPD::isSegmentFirstAfterDiscontinuity(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex) const {
    /* We need to find the Period that contains the specified segment index so -
     * walk through all the periods.
     */
    bool isFirstSegment = false;
    unsigned int segmentCount = 0;

    if(m_ghostPeriod) {
        segmentCount = m_ghostPeriod->getSegmentCount(routingInfo);
    }

    for (PeriodIter iter=m_periods.begin(); iter!=m_periods.end(); ++iter) {
        unsigned int periodStartIndex = segmentCount;
        /* Segment index begins at zero - therefore once the segment count
         * exceeds the required segment index then we know we have the right
         * period
         */
        segmentCount += (*iter)->getSegmentCount(routingInfo);

        if (segmentCount > segmentIndex) {
            // found right period
            if(segmentIndex == periodStartIndex) {
                isFirstSegment = true;
            }
        }
    }
    return isFirstSegment;
}

porting::uint64_t DashMPD::getSuggestedPresentationDelayMs() const {
    return m_suggestedPresentationDelayMs;
}

porting::uint64_t DashMPD::getMinBufferTimeMs() const {
    return m_minBufferTimeMs;
}

porting::vector<porting::vector<unsigned char> > DashMPD::getContentProtectionKeyIds(const DashRoutingInfo& routingInfo) const {

    if (!m_periods.empty()) {
        porting::vector<porting::vector<unsigned char> > keyIds;
        for(size_t i = 0; i < m_periods.size(); ++i) {
            porting::vector<porting::vector<unsigned char> > keyIdsPerPeriod = m_periods[i]->getContentProtectionKeyIds(routingInfo);
            keyIds.insert(keyIds.end(), keyIdsPerPeriod.begin(), keyIdsPerPeriod.end());
        }
        return keyIds;
    }
    return constants::emptyDefaultKeyIds;
}

porting::vector<porting::vector<char> > DashMPD::getContentProtectionPsshBoxes(const DashRoutingInfo& routingInfo) const {

    if (!m_periods.empty()) {
        porting::vector<porting::vector<char> > psshBoxes;
        for(size_t i = 0; i < m_periods.size(); ++i) {
            porting::vector<porting::vector<char> > psshBoxesPerPeriod = m_periods[i]->getContentProtectionPsshBoxes(routingInfo);
            psshBoxes.insert(psshBoxes.end(), psshBoxesPerPeriod.begin(), psshBoxesPerPeriod.end());
        }
        return psshBoxes;
    }
    return constants::emptyPsshBoxes;
}

porting::vector<porting::string> DashMPD::getContentProtectionDrmSystemIds(const DashRoutingInfo& routingInfo) const {
    if (!m_periods.empty()) {
        porting::vector<porting::string> drmSystemIds;
        for(size_t i = 0; i < m_periods.size(); ++i) {
            porting::vector<porting::string> periodDrmSystemIds = m_periods[i]->getContentProtectionDrmSystemIds(routingInfo);
            drmSystemIds.insert(drmSystemIds.end(), periodDrmSystemIds.begin(), periodDrmSystemIds.end());
        }
        return drmSystemIds;
    }
    return constants::emptyDrmSystemIds;
}

void DashMPD::getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo, DurationMs additionalOffset) {
    LOG_LOW("getEventStreamList(): basing it on offset = " + porting::lexical_cast<porting::string>(additionalOffset));
    if (!m_periods.empty()) {
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            (*iter)->getEventStreamList(dateRangeInfo, (*iter)->getPeriodStartTime() + additionalOffset);
        }
        LOG_MESSAGE("Total number events= " + porting::lexical_cast<porting::string>(dateRangeInfo.size()));
    }
}

ContentFormat DashMPD::getContentFormat(const DashRoutingInfo& routingInfo) const {
    ContentFormat contentFormat = CF_UNKNOWN;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        if ((*iter)->getContentFormat(routingInfo, contentFormat)) {
            break;
        }
    }
    return contentFormat;
}

unsigned long DashMPD::findSegmentIndexByTime(const porting::uint64_t seekPosMs,
                                              const DashRoutingInfo& startingRoutingInfo,
                                              porting::uint64_t& timeUntilSegment,
                                              const int leadDirection,
                                              const DurationMs extraFirstPeriodOffset,
                                              const ControlFlags flags) const {
    porting::uint64_t extraFirstPeriodOffsetNonNeg = extraFirstPeriodOffset > 0 ? static_cast<porting::uint64_t>(extraFirstPeriodOffset) : 0;
    porting::uint64_t m_seekPosMsNoGhost = seekPosMs;
    porting::uint64_t periodDuration = 0;
    PeriodID periodId;
    DashAdaptationSetID asId = startingRoutingInfo.getAdapId();
    asId.m_dashTrickModeType = getDashTrickModeType();
    RepresentationID repId;
    unsigned long segmentIndex = 0;
    uint64_t errorMs = m_periods.size(); // 1ms error for each period.

    porting::string ct = startingRoutingInfo.getAdapId().m_contentType;

    if (m_ghostPeriod) {
        if (flags & CF_TIME_REL_FIRST_PLAYLIST) {
            m_seekPosMsNoGhost -= m_ghostPeriod->getDuration();
        }
        if (flags & CF_INDICES_REL_FIRST_PLAYLIST) {
            segmentIndex = m_ghostPeriod->getSegmentCount();
        }
    }

    // Start off using the RepresentationID passed in with the routing information since we assume we
    // will have already parsed sidx for that representation.
    // If we have to  go to a new period that doesn't contain that representation then we will generate
    // a new RepresentationID that will be used to fetch segment info, and we will have to hope that
    // we have enough information for that representation to identify the correct segment.
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        periodId.m_id = (*iter)->getId();
        if(m_dashTrickModeType == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS) {
            asId = (*iter)->getIframeAdaptation(m_dashTrickModeType);
        }
        DashRoutingInfo info = DashRoutingInfo(periodId, asId, startingRoutingInfo.getRepId());
        porting::vector<DashRoutingInfo> representations = (*iter)->getAdaptationSetList(true);
        porting::vector<DashRoutingInfo>::const_iterator rep = representations.begin();
        for (; rep != representations.end(); ++rep) {
            if ((rep->getAdapId().m_contentType == info.getAdapId().m_contentType) &&
                    (rep->getRepId().m_bandwidth == info.getRepId().m_bandwidth)) {
                // We have a near enough matching routing info for the original representation in this period.
                // We're only concerned with the content type and whether the bandwidth representation of the
                // original routing info is present in this periond - the full operator==() compares more
                // fields (that will not be necessarily set) so is not useful to use here.
                break;
            }
        }
        // If we didn't find a match for the original representation in this period we will
        // generate a new routingInfo with a blank RepresentationId - hopefully there will be
        // enough timeline or duration information to determine a segment position from this.
        if (rep == representations.end())
        {
            info = DashRoutingInfo(periodId, asId, repId);
        }
        unsigned int segCount = (*iter)->getSegmentCount(info);
        unsigned int segCountUnaligned = (*iter)->getSegmentCountUnaligned(info);
        unsigned int segCountExpired = (segCount - segCountUnaligned);
        porting::uint64_t firstPeriodExpiredTimespan = 0;
        // Note: This is including expired semgents of first period.
        if ((segCount != segCountUnaligned) && (iter == m_periods.begin())) {
            firstPeriodExpiredTimespan = (*iter)->getDurationUntilSegmentIndex(info, segCount - segCountUnaligned);
        }

        // TODO: WARNING: Here be dragons: More 'intentional' way of getting the correct kind of duration
        // (calculated/declared/?) needed.  right now for live DashPeriod::getDuration() gets the 'sum of segment
        // durations' (a.k.a calculated duration for live).
        porting::uint64_t baseDuration = (*iter)->getDuration(DashPeriod::CalculatedDurationForStream, info);
        if ((flags & (DashCommon::CF_TIME_REL_PLAYLIST | DashCommon::CF_TIME_REL_FIRST_PLAYLIST)) != 0) {
            baseDuration += firstPeriodExpiredTimespan;
        }
        periodDuration += baseDuration;

        if (periodDuration > m_seekPosMsNoGhost) {
            periodDuration -= baseDuration;
            // Offset within period.
            porting::uint64_t localOffset = m_seekPosMsNoGhost - periodDuration;
            if (flags & DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY) {
                localOffset += firstPeriodExpiredTimespan;
            }
            if ((iter == m_periods.begin()) && (localOffset >= extraFirstPeriodOffsetNonNeg) && (m_seekPosMsNoGhost > 0)) {
                localOffset -= extraFirstPeriodOffsetNonNeg;
            }
            unsigned long localIndex = 0;
            if ((localOffset > errorMs) && (leadDirection != 0)) {
                unsigned long pre = (*iter)->getSegmentIndexForSeekPosition(info, localOffset - errorMs);
                unsigned long post = (*iter)->getSegmentIndexForSeekPosition(info, localOffset + errorMs);
                localIndex = (leadDirection > 0) ? porting::max(pre, post) : porting::min(pre, post);
            } else {
                localIndex = (*iter)->getSegmentIndexForSeekPosition(info, localOffset);
            }

            // DashPeriod::getDurationUntilSegmentIndex needs expired segments as well.
            timeUntilSegment = (periodDuration + (*iter)->getDurationUntilSegmentIndex(info, (unsigned int) localIndex));
            segmentIndex += localIndex;

            // For singler period assets (or when the seek pos is in the half-dead period).
            if ((flags & CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY) && (localIndex >= segCountExpired)) {
                segmentIndex -= segCountExpired;
                timeUntilSegment -= (*iter)->getDurationUntilSegmentIndex(info, (unsigned int) segCountExpired);
            }

            break;
        } else {
            if (flags & CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY) {
                segmentIndex += segCountUnaligned;
            } else {
                segmentIndex += segCount;
            }
        }
    }
    return segmentIndex;
}

porting::uint64_t DashMPD::getSegmentPresentationTimeline(const DashRoutingInfo& routingInfo, const unsigned long segmentIndex, bool addAST) const {

    // Initialise the return value
    porting::uint64_t segmentPresentationTime = 0;
    porting::uint64_t timelineBase = 0;
    SegmentRequestInfo segmentRequestInfo;
    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(segmentIndex);
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo, true);
    if (segmentInfo.get()) {
        porting::uint64_t timeScale = segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE);
        DashRoutingInfo routingData = findRoutingInfoByIndex(routingInfo, segmentIndex, segmentIndex);
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
            if (routingData.getPeriodId().m_id == (*iter)->getId()) {
                timelineBase = (*iter)->getPeriodStartTime();
                break;
            }
        }

        // AST added only if explicitly asked for - needed for 'sane' handling
        // in case of content with 'growing' manifest.
        if ((m_assetType == ABR_ASSET_TYPE_LIVE) && addAST && m_availabilityStartTimeMs.isValid()) {
            segmentPresentationTime += m_availabilityStartTimeMs();
            timelineBase += m_availabilityStartTimeMs();
        }

        timelineBase = DashCommon::convertMsToTimescale(timelineBase, timeScale);
        segmentPresentationTime = DashCommon
            ::convertTimescaleToMs(segmentInfo->
                                   getPresentationTimeOfSegmentIndex(segmentRequestInfo.segmentIndex, static_cast<porting::int64_t>(timelineBase), true),
                                   timeScale);
    } else {
        LOG_ERROR("Unable to retrieve segment information while fetching presentation timeline for segment index (" +
                  routingInfo.getAdapId().m_contentType + ") " +
                  porting::lexical_cast<porting::string>(segmentIndex));
    }
    return segmentPresentationTime;
}

porting::uint64_t DashMPD::getAverageSegmentDuration(const DashRoutingInfo& routingInfo) {

    uint64_t avgSegmentDurationMs= 0;
    SegmentRequestInfo segmentRequestInfo;
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(routingInfo, segmentRequestInfo);
    if (segmentInfo.get()) {
        avgSegmentDurationMs =
             DashCommon::convertTimescaleToMs(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION),
                                              segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE));

        if ((avgSegmentDurationMs == 0) && (m_assetType == ABR_ASSET_TYPE_LIVE)) {
            // Why the long winded computation.
            // - Astro live mpds have tsb that includes segments past publish time so its unreliable.
            // - Not counting the segment durations (to reduce scans wherever possible).
            long segmentcount = 0; // Signed count to be informed of roll-over due to any reason.
            unsigned long start = 0, end = 0;
            AbsoluteTimeValue t_start = 0, t_end = 0;

            getSegmentRange(routingInfo, start, end);
            segmentcount = static_cast<long>(end)-static_cast<long>(start)+1;

            t_start = getSegmentPresentationTimeline(routingInfo, start, false);
            t_end = getSegmentPresentationTimeline(routingInfo, end, false) + getAccurateSegmentDurationMs(routingInfo, end);
            LOG_LOW("Time range: " + porting::lexical_cast<porting::string>(t_start)+" - "+porting::lexical_cast<porting::string>(t_end));
            DurationMs periodDurationCalc = static_cast<DurationMs>(t_end) - static_cast<DurationMs>(t_start);
            if (segmentcount > 0) {
                    avgSegmentDurationMs = (periodDurationCalc > 0)
                        ? static_cast<uint64_t>(periodDurationCalc/segmentcount)
                        : static_cast<uint64_t>(m_timeShiftBufferDepthMs/static_cast<unsigned long>(segmentcount));
            }
        }
    }
    return avgSegmentDurationMs;
}

porting::uint64_t DashMPD::getMedianSegmentDuration(const DashRoutingInfo& routingInfo, size_t limit) {
    IndexToSegmentInfoMap segmentDetails;
    long startChunk = 0;
    long endChunk = 0;
    getSegmentRange(routingInfo, (unsigned long &)startChunk, (unsigned long &)endChunk);
    unsigned int count = getSegmentInfoForSegmentIndexRange(routingInfo, (unsigned long) startChunk, (unsigned long) endChunk, segmentDetails, limit);
    if (count <= 0) {
        LOG_WARNING("Not enough segment info for range.");
    } else {
        porting::vector<DurationMs> durations;
        durations.reserve(segmentDetails.size());
        for (IndexToSegmentInfoMap::iterator segInfo = segmentDetails.begin(); segInfo != segmentDetails.end(); segInfo++) {
            durations.push_back(segInfo->second.duration);
        }
        if (durations.size()) {
            size_t mif = static_cast<size_t>(durations.size()/2); // but upper half for even.
            porting::sort(durations.begin(), durations.end());
            if (durations[mif] >= 0) {
                LOG_LOW("Median = " + porting::lexical_cast<porting::string>(durations[mif])
                        + ", mif = " + porting::lexical_cast<porting::string>(mif));
                return static_cast<porting::uint64_t>(durations[mif]);
            }
        }
    }
    return 0;
}

size_t DashMPD::getNumberOfPeriods() const {
    return m_periods.size();
}

porting::uint64_t DashMPD::getAbsoluteTimeFromPeriod(porting::string& period, porting::uint64_t timeInMilliseconds){
    porting::uint64_t absoluteTimeFromPeriod = 0;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter){
        if((*iter)->getId() ==period){
            absoluteTimeFromPeriod = timeInMilliseconds + (*iter)->getPeriodStartTime();
        }
    }
    return absoluteTimeFromPeriod;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
