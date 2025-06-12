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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashAdaptationSet.h"
#include "AbrCommon.h"
#include "DashConstants.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "DashRoutingInfo.h"
#include "PortableObjectsXML.h"
#include "Uri.h"
#include "UriCombine.h"
#include "Base64String.h"

#include <sstream>

namespace abr {

namespace dash {

// Helper function simply converting mimeType to contentType format
static porting::string getContentTypeFromMimeType(const porting::string& mimeType, porting::string& specificType) {
    porting::string type;
    if(!mimeType.empty()) {
        size_t slash = mimeType.find_last_of("/");
        if(slash != porting::string::npos) {
            // extract the string
            type = mimeType.substr(0,slash);
            specificType = mimeType.substr(slash + 1);
            if (specificType == constants::xmlMimeTypeTTML) {
                type = "ttml";
            } else if (mimeType == constants::xmlMimeTypeApplicationMp4) {
                type = "text";
            }
        } else {
            type = mimeType;
        }
    }
    return type;
}

DashAdaptationSet::DashAdaptationSet(DashPeriod *const dashPeriod, const porting::XMLNode &nodeAdaptationSet) :
    DashCommon(nodeAdaptationSet),
    m_dashPeriod(dashPeriod),
    m_hasSegmentInfo(false) {

    // Populate attributes of this AdaptatioSet
    populateAttributes(nodeAdaptationSet);

    //Check if segment template/segment base/segment list child is available under period
    if(!(nodeAdaptationSet.findChild(constants::nodeNameSegmentTemplate, constants::xmlns, porting::XmlNsCaseInsensitive).empty())
    ||!(nodeAdaptationSet.findChild(constants::nodeNameSegmentList, constants::xmlns, porting::XmlNsCaseInsensitive).empty())
    ||!(nodeAdaptationSet.findChild(constants::nodeNameSegmentBase, constants::xmlns, porting::XmlNsCaseInsensitive).empty())) {
        m_hasSegmentInfo = true;
    }

    // Build any segment info defined at this level.
    // Only pass the status of segment list/template/base availability of parent level (which is period here), for this level, factory
    // function would any way parse ad figure out the status.
    m_dashSegmentInfo = DashSegmentInfo::factory(m_dashPeriod, nodeAdaptationSet, m_dashPeriod->getSegmentInfo(), m_dashPeriod->checkIfSegmentDetailsAvailableAtPeriodLevel());

    bool anyInvalidRepresentations = false;
    // Walk through all the Representation elements
    for (porting::XMLNode nodeRepresentation = nodeAdaptationSet.findChild(constants::nodeNameRepresentation, constants::xmlns, porting::XmlNsCaseInsensitive);
        !nodeRepresentation.empty();
        nodeRepresentation = nodeRepresentation.nextSibling(constants::nodeNameRepresentation, constants::xmlns, porting::XmlNsCaseInsensitive)) {

        // Add a representation of this Representation
        porting::shared_ptr<DashRepresentation> representation(new DashRepresentation(this, nodeRepresentation));
        if (representation->isValid()) {
            m_representations.push_back(representation);
        }
        else {
            LOG_ERROR("DASH - Invalid Representation");
            anyInvalidRepresentations = true;
        }
    }

    // if m_contentType is empty, try to generate it from the other attribute or child elements
    if (m_contentType.empty()) {
        porting::string extraType;
        /* According to DASH spec, contentType options are defined in RFC1521
         * and cam be one of eight main types:
         *
         *   1) application  2) audio     3) image     4) message
         *   5) model        6) multipart 7) text      8) video
         *
         * Instead of leaving it empty, we can try to extract those values from mimeType.
         */
        if (!m_mimeType.empty()) {
            /* mimeType is similar to contentType, but the strings can be longer. By
             * convention video types begin with "video" and audio types begin with
             * "audio" (how convenient).
             */
            m_contentType = getContentTypeFromMimeType(m_mimeType, extraType);
            if (m_contentType == "ttml") {
                m_contentType = "text";
            }
        }
        if (m_contentType.empty()) {
            /* Some manifests bury the mimeType in the representationSet
             * definitions. It should be illegal to mix content-types inside an
             * adaptation set so we'll look for the first representationSet that has
             * a non-empty typeString.
             */
            for (RepresentationIter iter = m_representations.begin(); iter!=m_representations.end(); ++iter) {
                const porting::string& mimeType = (*iter)->getMimeType();
                if (!mimeType.empty()) {
                    m_contentType =  getContentTypeFromMimeType(mimeType, extraType);
                    if (m_contentType == "ttml") {
                        m_contentType = "text";
                    }
                    break;
                }
            }
        }
    }

    // If not available, set codec from first representation element.
    if (m_codec.empty() && (m_representations.size() > 0)) {
        m_codec = m_representations.front()->getCodec();
    }
    m_codec4cc = codecFourCCFromRfc6381(m_codec);

    // If there are some bad representations, the whole adaptation set is suspect, make sure we are not valid
    if(anyInvalidRepresentations) {
        m_representations.clear();
    }
}

DashAdaptationSet::DashAdaptationSet(const porting::XMLNode &nodeAdaptationSet) :
    m_dashPeriod(0) {
    populateAttributes(nodeAdaptationSet);
}

void DashAdaptationSet::align(porting::shared_ptr<DashAdaptationSet> tbdAdaptationSet) {
    // see if there is anything in the ToBeDeleted adaptationSet that we should keep

    // DashSegmentInfo
    if (m_dashSegmentInfo.get()) {
        m_dashSegmentInfo->align(tbdAdaptationSet->m_dashSegmentInfo);
    }

    // align representaitons
    if (m_representations.size() == tbdAdaptationSet->m_representations.size()) {
        typedef porting::vector<porting::shared_ptr<DashRepresentation> >::iterator RepIter;
        RepIter tbdIter = tbdAdaptationSet->m_representations.begin();
        for (RepIter iter = m_representations.begin(); iter != m_representations.end(); ++iter, ++tbdIter) {
            (*iter)->align(*tbdIter);
        }
    } else {
        LOG_ERROR("Same period has different adaptation sets!");
    }


}

bool DashAdaptationSet::operator==(const DashAdaptationSetID &adaptationSetID) const {

    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    // The idea is that the supplied DashAdaptationSetID is populated with only those values that are of interest.
    if (adaptationSetID.m_contentType.empty()
        || adaptationSetID.m_contentType == m_contentType) {
        if (adaptationSetID.m_lang.empty() || adaptationSetID.m_lang == m_lang) {
            // codec can be at the representation level as well as adaptation level, meaning if present it will be part
            // of the Id, but the the actual adaptation set
            if (adaptationSetID.m_codec.empty() || m_codec.empty() || adaptationSetID.m_codec == m_codec) {
                if (adaptationSetID.m_flags == getMediaFlags()) {
                    if (adaptationSetID.m_dashTrickModeType == m_dashTrickModeType) {
                        match = true;
                    }
                }
            }
        }
    }
    return match;
}

unsigned int DashAdaptationSet::proximity(const DashAdaptationSetID &adaptationSetID) const {
    // Initialise the return value
    unsigned int current_proximity = 0; // Picked the moment this is called - match 'anything'.

    // Check if we match the criteria (ignoring empty values)
    // The idea is that the supplied DashAdaptationSetID is populated with only those values that are of interest.
    if (adaptationSetID.m_contentType.empty()
        || adaptationSetID.m_contentType == m_contentType) {
        current_proximity ++;
        if ((adaptationSetID.m_contentType != "video")
            || ((adaptationSetID.m_contentType == "video") && (adaptationSetID.m_dashTrickModeType == m_dashTrickModeType))) {
            current_proximity++;
            if (adaptationSetID.m_lang.empty() || m_lang.empty() || adaptationSetID.m_lang == m_lang) {
                // Friends if both are equal (empty or otherwise) one set
                // but ther other one unset is not of value but we'll
                // check the rest.
                if (adaptationSetID.m_lang == m_lang) {
                    current_proximity++;
                }
                // codec can be at the representation level as well as adaptation level, meaning if present it will be
                // part of the Id, but the the actual adaptation set
                if (adaptationSetID.m_codec.empty() || m_codec.empty() || adaptationSetID.m_codec == m_codec) {
                    current_proximity++;
                    if (adaptationSetID.m_flags == getMediaFlags()) {
                        current_proximity++;
                        if (adaptationSetID.m_id == m_id) {
                            current_proximity++;
                        }
                    }
                }
            }
        }
    }
    return current_proximity;
}

DashAdaptationSetID DashAdaptationSet::getMatchingId() const {
    DashAdaptationSetID adaptationSetID;
    adaptationSetID.m_id = getId();
    adaptationSetID.m_contentType = m_contentType;
    adaptationSetID.m_lang = m_lang;
    adaptationSetID.m_dashTrickModeType = m_dashTrickModeType;
    adaptationSetID.m_codec = m_codec;
    adaptationSetID.m_flags = getMediaFlags();
    return adaptationSetID;
}

porting::vector<porting::shared_ptr<DashDescriptor> > &DashAdaptationSet::getRoleDescriptor() {
    return m_roleDescriptor;
}

porting::vector<porting::shared_ptr<DashDescriptor> > &DashAdaptationSet::getAccessibilityDescriptor() {
    return m_accessibilityDescriptor;
}

const porting::string &DashAdaptationSet::getContentType() const {
    return m_contentType;
}

ABR_DASH_TRICKMODE_TYPE DashAdaptationSet::getTrickModeType() const {
    return m_dashTrickModeType;
}

ABR_STREAM_TYPE DashAdaptationSet::contentTypeToStreamType(const porting::string &contentType) {

    ABR_STREAM_TYPE retType = ABR_STREAM_TYPE_MAX;

    if (contentType.find("audio") != porting::string::npos) {
        retType = ABR_STREAM_AUDIO;
    } else if (contentType.find("video") != porting::string::npos) {
        retType = ABR_STREAM_VIDEO;
    } else if (contentType.find("text") != porting::string::npos) {
        retType = ABR_STREAM_SUBTITLE;
    } else if (contentType.find("ttml") != porting::string::npos) {
        retType = ABR_STREAM_SUBTITLE;
    } else {
        // Feed MISRA :(
    }

    return retType;
}

ABR_STREAM_TYPE DashAdaptationSet::getStreamType() const {
    return contentTypeToStreamType(getContentType());
}

DashPeriod *const DashAdaptationSet::getPeriod() const {
    return m_dashPeriod;
}

const porting::string DashAdaptationSet::getId() const {
    if (!m_id.empty()) {
        return m_id;
    } else {
        return getContentType() + (m_lang.empty() ? m_lang : ("_" + m_lang)) +
            // Since codecs can be held either in Representation or AdaptationSet nodes,
            // if we don't have a codec from the AdaptationSet node let's see if we can
            // find one from the Representation.
            // This is to try and ensure we have a unique ID for audio components of the
            // same language with different codecs.
            // Only makes sense to do this if there is a single Representation, as otherwise
            // how would you know which one to pick to ensure uniqueness?
            (m_codec.empty() ?
             ((m_representations.size() == 1) ?
              ("_" + m_representations.front()->getCodec()) :
              m_codec) :
             ("_" + m_codec)) +
            // At the moment we only support hard of hearing so this is an acceptable check.  In the future, if we decide to support other forms
            // of accessability, this will need to change regardless (to track the new type) so they can remove this assumption
            (m_accessibilityDescriptor.empty() ? "" : "_HoH");
    }
}

void DashAdaptationSet::getFullSubChannelDetails(porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    // Walk through all representations
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) {

        //Fill in the subchannel details
        ABR_SUBCHANNEL_DETAIL theChannel;
        (*iter)->getSubChannelDetails(theChannel);

        // Add the channel
        if (theChannel._canBeSelected == USE_SUBCHANNEL) {
            bool inserted = false;
            porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator iter2;
            for (iter2=subChanCollection.begin(); iter2!=subChanCollection.end(); ++iter2) {
                if (theChannel._bitrateBps < iter2->_bitrateBps) {
                    subChanCollection.insert(iter2, theChannel);
                    inserted = true;
                    break;
                }
            }

            if (false == inserted) {
                subChanCollection.push_back(theChannel);
            }
        }
    }
}

porting::shared_ptr<DashSegmentInfo> DashAdaptationSet::getSegmentInfo() const {

    // If there is segment info at this level then return it - otherwise ask my parent period for it
    return (m_dashSegmentInfo.get() != 0) ? m_dashSegmentInfo : m_dashPeriod->getSegmentInfo();
}

porting::shared_ptr<DashSegmentInfo> DashAdaptationSet::getSegmentInfo(const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const {

    //Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    RepresentationID repId = reconciledRepresentation(representationID, m_representations);

    //Find a matching representation
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end() && segmentInfo.get() == 0; ++iter) {
        if (**iter == repId) {

            //Ask the Representation for the SegmentInfo
            segmentInfo = (*iter)->getSegmentInfo(segmentRequestInfo);
        }
    }

    return segmentInfo;
}

porting::string DashAdaptationSet::getFullBaseURL() const {
    return m_dashPeriod->getFullBaseURL() + m_baseURL;
}

bool DashAdaptationSet::isValid() const {
    return !m_representations.empty();
}

porting::uint32_t DashAdaptationSet::getMediaFlags() const
{
    porting::uint32_t mediaFlags=0;
    /* Set Media Selection Flags */
    for (size_t i = 0; i < m_roleDescriptor.size(); i++) {
        mediaFlags |= m_roleDescriptor[i]->getMediaSelectionFlag();
    }

    for (size_t i = 0; i < m_accessibilityDescriptor.size(); i++) {
        mediaFlags |= m_accessibilityDescriptor[i]->getMediaSelectionFlag();
    }
    return mediaFlags;
}

ExtMediaStreamData DashAdaptationSet::convertToExtStreamData(SegmentRequestInfo &segmentRequestInfo)
{
    ABR_STREAM_TYPE streamType = getStreamType();
    const porting::string &contentType = getContentType();

    porting::string name;
    porting::string groupId;
    porting::string codecs;
    if (streamType < ABR_STREAM_TYPE_MAX) {
        RepresentationID representationID;
        porting::shared_ptr<DashSegmentInfo> segmentInfo =
            getSegmentInfo(representationID, segmentRequestInfo);

        if (segmentInfo.get() != 0) {
            codecs = segmentRequestInfo.codecs;
            groupId = m_group;

            switch(streamType) {
            case ABR_STREAM_VIDEO:
                name = "video ";
                break;
            case ABR_STREAM_SUBTITLE:
                name = "sub-title ";
                break;
            case ABR_STREAM_AUDIO:
            default:
                name = "audio ";
                break;
            }
            name += " ";
            name += getId();
            if (!groupId.size()) {
                groupId = name;
            }
        } else if (contentType.find("ttml") != porting::string::npos) {
            codecs = "ttml";
        }
    }

    /* Take the accumulated data and craft an ExtMediaStreamData entry */
    ExtMediaStreamData newEMS(streamType, name, groupId);
    newEMS.setLang(m_lang);
    newEMS.setCodec(codecs);
    newEMS.setUri(make_pair(Uri(), Uri()));

    /* Set Media Selection Flags */
    newEMS.setMediaSelectionFlags(getMediaFlags());

    return newEMS;
}

// Helper function to convert a PlayReady Header Object into a PSSH box
static porting::vector<char> createMsPrPsshBox(const porting::vector<char>& pro) {

    // generate PRO pssh box
    porting::vector<char> pssh;
    // box header
    // 4 bytes size
    const unsigned int size = static_cast<unsigned int>(32 + pro.size());
    pssh.reserve(size);
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((size >> 24) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((size >> 16) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((size >> 8) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((size >> 0) & 0xFF)));
    // 4 bytes type = 'pssh'
    pssh.push_back('p');
    pssh.push_back('s');
    pssh.push_back('s');
    pssh.push_back('h');
    // 1 bytes version
    pssh.push_back(0);
    // 3 bytes flags
    pssh.push_back(0);
    pssh.push_back(0);
    pssh.push_back(0);
    // pssh box details
    // 16 bytes SystemId
    // MS PR UUID = 9a04f079-9840-4286-ab92-e65be0885f95
    for (unsigned int i = 0; i < 16; ++i) {
        pssh.push_back(static_cast<char>(constants::msprUUID[i]));
    }
    // 4 bytes data size
    const unsigned int dataSize = static_cast<unsigned int>(pro.size());
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((dataSize >> 24) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((dataSize >> 16) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((dataSize >> 8) & 0xFF)));
    pssh.push_back(static_cast<char>(static_cast<unsigned char>((dataSize >> 0) & 0xFF)));
    // Data
    for (unsigned int i = 0; i < dataSize; ++i) {
        pssh.push_back(pro[i]);
    }
    return pssh;
}

void DashAdaptationSet::populateAttributes(const porting::XMLNode &nodeAdaptationSet) {
    porting::XMLNode nodeComponent;

    // Walk through all Role elements
    for (porting::XMLNode nodeDashRoleDescriptor = nodeAdaptationSet.findChild(constants::nodeNameRole, constants::xmlns, porting::XmlNsCaseInsensitive);
         !nodeDashRoleDescriptor.empty();
         nodeDashRoleDescriptor = nodeDashRoleDescriptor.nextSibling(constants::nodeNameRole, constants::xmlns, porting::XmlNsCaseInsensitive))
    {
        porting::shared_ptr<DashDescriptor> roleDescriptor(new DashDescriptor(this, nodeDashRoleDescriptor));
        if (roleDescriptor->isValid()) {
            m_roleDescriptor.push_back(roleDescriptor);
        } else {
            LOG_ERROR("DASH - Invalid Role Descriptor");
        }
    }

    // Walk through all Accessibility elements
    for (porting::XMLNode nodeDashAccessibilityDescriptor = nodeAdaptationSet.findChild(constants::nodeNameAccessibility, constants::xmlns, porting::XmlNsCaseInsensitive);
         !nodeDashAccessibilityDescriptor.empty();
         nodeDashAccessibilityDescriptor = nodeDashAccessibilityDescriptor.nextSibling(constants::nodeNameAccessibility, constants::xmlns, porting::XmlNsCaseInsensitive))
    {
        porting::shared_ptr<DashDescriptor> accessibilityDescriptor(new DashDescriptor(this, nodeDashAccessibilityDescriptor));
        if (accessibilityDescriptor->isValid()) {
            m_accessibilityDescriptor.push_back(accessibilityDescriptor);
        } else {
            LOG_ERROR("DASH - Invalid Accessibility Descriptor");
        }
    }

    /* If the "ContentComponent" field is present, look in there for
     * first-order tags:
     *
     *     Find id
     *     Find contentType
     *     Find mimeType
     *     Find lang
     *
     * These fields can be found at the top level, or they can be derived from
     * the data in the ContentComponent sub-level.
     *
     * NOTE that there may be mui
     * NOTE that contentType and mimeType are treated as mutually exclusive.
     */
    nodeComponent = nodeAdaptationSet.findChild(constants::nodeNameContentComponent, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeComponent.empty()) {
        /* ContentComponent.id is not relevant at the scope of the AdaptationSet
        id = nodeComponent.findAttribute(constants::attrNameId).valueAsString();
         */
        m_contentType = nodeComponent.findAttribute(constants::attrNameContentType).valueAsString();
        m_mimeType = nodeComponent.findAttribute(constants::attrNameMimeType).valueAsString();
        m_lang = nodeComponent.findAttribute(constants::attrNameLang).valueAsString();
        m_codec = nodeComponent.findAttribute(constants::attrNameCodecs).valueAsString();
    }

    m_id = nodeAdaptationSet.findAttribute(constants::attrNameId).valueAsString();

    m_group = nodeAdaptationSet.findAttribute(constants::attrNameGroup).valueAsString();

    if (m_contentType.empty()) {
        m_contentType = nodeAdaptationSet.findAttribute(constants::attrNameContentType).valueAsString();
    }
    if (m_mimeType.empty()) {
        m_mimeType = nodeAdaptationSet.findAttribute(constants::attrNameMimeType).valueAsString();
    }
    if (m_lang.empty()) {
        m_lang = nodeAdaptationSet.findAttribute(constants::attrNameLang).valueAsString();
    }
    if (m_codec.empty()) {
        m_codec = nodeAdaptationSet.findAttribute(constants::attrNameCodecs).valueAsString();
    }

    // Walk through all ContentProtection elements
    for (porting::XMLNode nodeContentProtection = nodeAdaptationSet.findChild(constants::nodeNameContentProtection, constants::xmlns, porting::XmlNsCaseInsensitive);
         !nodeContentProtection.empty();
         nodeContentProtection = nodeContentProtection.nextSibling(constants::nodeNameContentProtection, constants::xmlns, porting::XmlNsCaseInsensitive))
    {
        porting::string schemeIdUriString = nodeContentProtection.findAttribute(constants::attrNameDescriptorSchemeIdUri).valueAsString();
        porting::vector<unsigned char> schemeIdUri;
        //uuid will start after "urn:uuid:", or 9 characters
        if (schemeIdUriString.find(constants::uuidString) != porting::string::npos) {
            schemeIdUri = porting::parseUUID(schemeIdUriString.c_str() + constants::uuidString.size(), schemeIdUriString.size() - constants::uuidString.size());
            addDrmSystemId(schemeIdUri);
        }
        porting::string value = nodeContentProtection.findAttribute(constants::attrNameDescriptorValue).valueAsString();
        if (schemeIdUriString == constants::attrSchemeMp4Protection2011) {
            if (value != constants::attrValueCenc) {
                LOG_WARNING("DASH - Unexpected ContentProtection value: " + value);
            }
            porting::string defaultKids = nodeContentProtection.findAttribute(constants::attrNameCencDefaultKID, constants::xmlnsCenc, porting::XmlNsCaseInsensitive).valueAsString();
            porting::string::size_type pos = 0;
            do {
                // assume pos is the start of a UUID, try parsing it
                const porting::vector<unsigned char> keyid = porting::parseUUID(defaultKids.c_str() + pos, defaultKids.size() - pos);
                if (!keyid.empty()) {
                    m_keyIds.push_back(keyid);
                }
                // move to the next space char
                pos = defaultKids.find(' ', pos);
                // then move to the next non-space char, should be the start of another UUID
                if (pos != porting::string::npos) {
                    pos = defaultKids.find_first_not_of(' ', pos);
                }
            } while (pos != porting::string::npos);

        }

        porting::string psshBase64 = nodeContentProtection.findChild(constants::attrNameCencPssh, constants::xmlnsCenc, porting::XmlNsCaseInsensitive).getChildValue();

        if (psshBase64.empty() && !schemeIdUri.empty() && memcmp(constants::msprUUID, &schemeIdUri.front(), schemeIdUri.size()) == 0) {
            // We have a Playready Header Object without a pssh box
            porting::string proBase64 = nodeContentProtection.findChild(constants::attrNamePlayReadyHeaderObject, constants::xmlnsMSPR, porting::XmlNsCaseInsensitive).getChildValue();
            // base64 decode, wrap in Pssh
            m_psshBoxes.push_back(createMsPrPsshBox(Base64Decoder::fromString(proBase64)));
        }

        if (!psshBase64.empty()) {
            // base64 decode
            m_psshBoxes.push_back(Base64Decoder::fromString(psshBase64));
        }
    }

    porting::XMLNode nodeEssentialProperty = nodeAdaptationSet.findChild(constants::nodeNameEssentialProperty, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeEssentialProperty.empty()) {
        if (nodeEssentialProperty.findAttribute(constants::attrNameDescriptorSchemeIdUri).valueAsString() == constants::attrValueTrickmode) {
            m_dashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
        }
    }

    porting::XMLNode nodeSupplementalProperty = nodeAdaptationSet.findChild(constants::nodeNameSupplementalProperty, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeSupplementalProperty.empty()) {
        if (nodeSupplementalProperty.findAttribute(constants::attrNameDescriptorSchemeIdUri).valueAsString() == constants::attrValueTrickmode) {
            m_dashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
        }
    }

}

const porting::vector<porting::vector<unsigned char> >& DashAdaptationSet::getContentProtectionKeyIds() const {
    return m_keyIds;
}

const porting::vector<porting::vector<char> >& DashAdaptationSet::getContentProtectionPsshBoxes() const {
    return m_psshBoxes;
}

bool DashAdaptationSet::checkIfSegmentInfoAvailable() const {
    return (m_hasSegmentInfo || getPeriod()->checkIfSegmentDetailsAvailableAtPeriodLevel());
}

porting::vector<DashRoutingInfo> DashAdaptationSet::getRepresentationList(bool iframeOnly) const {
    porting::vector< DashRoutingInfo > results;
    for (size_t i = 0; i < m_representations.size(); ++i) {
        results.push_back(DashRoutingInfo(getPeriod()->getMatchingId(), getMatchingId(), m_representations[i]->getMatchingId(), iframeOnly));
    }
    return results;
}

void DashAdaptationSet::assignInternalId(const RepresentationID& representationID, int id) {
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) {
        if (**iter == representationID) {
            (*iter)->assignInternalId(id);
        }
    }
}

int DashAdaptationSet::getInternalId(const RepresentationID& representationID) const {
    int id = -1;
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) {
        if (**iter == representationID) {
            id = (*iter)->getInternalId();
        }
    }
    return id;
}

bool DashAdaptationSet::getContentFormat(ContentFormat &contentFormat) const {
    bool foundType = false;
    porting::string extraType;
    if (!m_mimeType.empty()) {
        if (getContentTypeFromMimeType(m_mimeType, extraType) == "ttml") {
            contentFormat = CF_TTML;
            foundType = true;
        } else {
            if (extraType == "mp4") {
                contentFormat = CF_ISOBMFF;
                foundType = true;
            }
        }
    } else {
        // look for mime type on first representation
        for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) {
            const porting::string& mimeType = (*iter)->getMimeType();
            if (!mimeType.empty()) {
                if (getContentTypeFromMimeType(mimeType, extraType) == "ttml") {
                    contentFormat = CF_TTML;
                    foundType = true;
                } else {
                    if (extraType == "mp4") {
                        contentFormat = CF_ISOBMFF;
                        foundType = true;
                    }
                }
                break;
            }
        }
    }
    return foundType;
}

void DashAdaptationSet::addDrmSystemId(porting::vector<unsigned char> scheme) {
    porting::string drmSystemId = ABR_DRM_UNKNOWN_SYSTEM_ID;
    porting::string schemeId = porting::formatUUID(scheme.data(), scheme.size());
    if( schemeId == constants::WideVineScheme) {
        drmSystemId = ABR_DRM_WIDEVINE_SYSTEM_ID;
    } else if ( schemeId == constants::PlayReadyScheme) {
        drmSystemId = ABR_DRM_PLAYREADY_SYSTEM_ID;
    } else if ( schemeId == constants::MarlinScheme) {
        drmSystemId = ABR_DRM_MARLIN_SYSTEM_ID;
    } else if ( schemeId == constants::VerimatrixScheme) {
        drmSystemId = ABR_DRM_VERIMATRIX_SYSTEM_ID;
    } else if ( schemeId == constants::VgDRMScheme) {
        drmSystemId = ABR_DRM_VGDRM_SYSTEM_ID;
    } else if ( schemeId == constants::NagraScheme) {
        drmSystemId = ABR_DRM_NAGRA_SYSTEM_ID;
    } else if ( schemeId == constants::IrdetoScheme) {
        drmSystemId = ABR_DRM_IRDETO_SYSTEM_ID;
    } else if ( schemeId == constants::ClearKeyScheme) {
        drmSystemId = ABR_DRM_CLEARKEY_SYSTEM_ID;
    } else if ( schemeId == constants::FairplayScheme) {
        drmSystemId = ABR_DRM_FAIRPLAY_SYSTEM_ID;
    } else if ( schemeId == constants::ChinaDrmScheme) {
        drmSystemId = ABR_DRM_CHINADRM_SYSTEM_ID;
    } else {
        //Do nothing
    }
    //Treating constants::attrSchemeMp4Protection2011 also unknown
    //as, it doesnt have Pssh box.
    if( drmSystemId != ABR_DRM_UNKNOWN_SYSTEM_ID ) {
        m_drmSystemIds.push_back(drmSystemId);
    }
}

const porting::vector<porting::string>& DashAdaptationSet::getDrmSystemIds() const {
    return m_drmSystemIds;
}

GhostAdaptationSet::GhostAdaptationSet(const DashAdaptationSet& adaptationSet) {

    m_id = adaptationSet.getId();
    m_contentType = adaptationSet.m_contentType;
    m_lang = adaptationSet.m_lang;
    m_codec = adaptationSet.m_codec;
    m_codec4cc = adaptationSet.m_codec4cc;
    m_dashTrickModeType = adaptationSet.m_dashTrickModeType;

    for(porting::vector<porting::shared_ptr<DashRepresentation> >::const_iterator it = adaptationSet.m_representations.begin(); it != adaptationSet.m_representations.end(); ++it) {
        porting::shared_ptr<GhostRepresentation> ghost(new GhostRepresentation(**it));
        m_representations.push_back(ghost);
    }
}

bool GhostAdaptationSet::operator==(const DashAdaptationSetID &adaptationSetID) const {

    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    // The idea is that the supplied DashAdaptationSetID is populated with only those values that are of interest.
    if (adaptationSetID.m_contentType.empty()
        || (adaptationSetID.m_contentType == m_contentType)) {

        if ((!adaptationSetID.m_contentType.empty())
            && (((adaptationSetID.m_contentType == "video") && (adaptationSetID.m_dashTrickModeType == m_dashTrickModeType))
                || (adaptationSetID.m_contentType != "video")))
        {
            if (adaptationSetID.m_lang.empty() || adaptationSetID.m_lang == m_lang) {
                // codec can be at the representation level as well as adaptation level, meaning if present it will be part of the Id, but the the actual adaptation set
                if (adaptationSetID.m_codec.empty() || m_codec.empty() || adaptationSetID.m_codec == m_codec) {
                    match = true;
                }
            }
        }
    }
    return match;
}

unsigned int GhostAdaptationSet::proximity(const DashAdaptationSetID &adaptationSetID) const {
    unsigned int current_proximity = 0;

    // Check if we match the criteria (ignoring empty values)
    // The idea is that the supplied DashAdaptationSetID is populated with only those values that are of interest.
    if (adaptationSetID.m_contentType.empty()
        || (adaptationSetID.m_contentType == m_contentType)) {
        current_proximity ++;
        if ((adaptationSetID.m_contentType != "video")
            || ((adaptationSetID.m_contentType == "video") && (adaptationSetID.m_dashTrickModeType == m_dashTrickModeType))) {
            current_proximity ++;
            if (adaptationSetID.m_lang.empty() || adaptationSetID.m_lang == m_lang) {
                current_proximity++;
                // codec can be at the representation level as well as adaptation level, meaning if present it will be
                // part of the Id, but the the actual adaptation set
                if ((!adaptationSetID.m_codec.empty()) && (!m_codec4cc.empty())) {
                    if (codecFourCCFromRfc6381(adaptationSetID.m_codec) == m_codec4cc) {
                        current_proximity++;
                        if (adaptationSetID.m_codec == m_codec) {
                            current_proximity++;
                        }
                    }
                }
            }
        }
    }
    return current_proximity;
}

template<typename T> porting::string logRepresentationBandwidth(const porting::string& prefix, const porting::vector<porting::shared_ptr<T> >& reps) {
    porting::string repLog;
#ifdef ABR_ENABLE_LOGGING
    std::ostringstream ss;
    int idx = 0;
    ss << " [ ";
    for (typename porting::vector<porting::shared_ptr<T> >::const_iterator i = reps.begin(); i != reps.end(); i++, idx++)
    {
        ss << (*i)->getBitrate() << ", ";
    }
    ss << " ]";
    repLog = prefix + ss.str();
#endif
    return repLog;
}

void GhostAdaptationSet::copyDetailsFromAdaptationSet(const DashAdaptationSet& adaptationSet) {
    // for all representations...
    // if representation exists in ghost period, add duration and segment count
    // else create new representation and adaptation set
    LOG_LOW(logRepresentationBandwidth("Before (" + adaptationSet.m_contentType + "/" + adaptationSet.m_codec + "/" + adaptationSet.m_lang
                                       + ") -> (" + m_contentType  + "/" + m_lang + "/" + m_codec + "): " , m_representations));
    porting::vector<porting::shared_ptr<GhostRepresentation> > l_ghostReps(m_representations);
    m_representations.clear();

    for(RepresentationIter iter = adaptationSet.m_representations.begin(); iter != adaptationSet.m_representations.end(); ++iter) {
        RepresentationID id = reconciledRepresentation((*iter)->getMatchingId(), l_ghostReps);
        porting::shared_ptr<GhostRepresentation> ghost;
        for (porting::vector<porting::shared_ptr<GhostRepresentation> >::const_iterator grIter = l_ghostReps.begin(); grIter != l_ghostReps.end(); ++grIter) {
            if (**grIter == id) ghost = *grIter;
        }
        if (ghost.get()) {
            porting::shared_ptr<GhostRepresentation> newGhost(new GhostRepresentation(**iter));
            newGhost->copyDetailsFromRepresentation(*ghost);
            m_representations.push_back(newGhost);
        }
    }
    LOG_LOW(logRepresentationBandwidth("After: ", m_representations));
}

const porting::string &GhostAdaptationSet::getId() const { return m_id; }
const porting::string &GhostAdaptationSet::getContentType() const { return m_contentType; }

porting::shared_ptr<GhostSegmentInfo> GhostAdaptationSet::getSegmentInfo(const RepresentationID &representationID) const {
    porting::shared_ptr<GhostSegmentInfo> segmentInfo;
    RepresentationID repId = reconciledRepresentation(representationID, m_representations);
    for(porting::vector<porting::shared_ptr<GhostRepresentation> >::const_iterator ghostIter = m_representations.begin(); ghostIter != m_representations.end(); ++ghostIter) {
        if(**ghostIter == repId) {
            segmentInfo = (*ghostIter)->getSegmentInfo();
            break;
        }
    }
    return segmentInfo;
}

// Snap to rung (when the RoutingInfo we started off does
// not have exact match on current period.
template<typename T> RepresentationID reconciledRepresentation(const RepresentationID& inRepID, const porting::vector<porting::shared_ptr<T> >& reps)
{
    RepresentationID repID = inRepID;
    if ((inRepID.m_bandwidth != 0) && (reps.size() > 0)){
        RepresentationID repWithMinBandwidth = (*reps.begin())->getMatchingId();
        repID.m_bandwidth = 0;
        for (typename porting::vector<porting::shared_ptr<T> >::const_iterator iter = reps.begin();
             iter != reps.end(); ++iter) {
            uint64_t i_bandwidth = (*iter)->getBitrate();
            if (i_bandwidth <= inRepID.m_bandwidth) {
                if (repID.m_bandwidth <= i_bandwidth) {
                    repID = (*iter)->getMatchingId();
                }
            }
            if (repWithMinBandwidth.m_bandwidth < i_bandwidth) {
                repWithMinBandwidth = (*iter)->getMatchingId();
            }
        }
        if (repID.m_bandwidth == 0) {
            repID = repWithMinBandwidth;
        }
    }
    return repID;
}

porting::string codecFourCCFromRfc6381(porting::string codec6381) {
    size_t v = codec6381.find(".");
    if (v != porting::string::npos) {
        return codec6381.substr(0,v);
    }
    return codec6381;
}

DashAdaptationSetKey::DashAdaptationSetKey(const DashAdaptationSetID &id) {
    m_streamType = DashAdaptationSet::contentTypeToStreamType(id.m_contentType);
    m_codecFourCC = codecFourCCFromRfc6381(id.m_codec);
    m_lang = id.m_lang;
    m_flags = id.m_flags;
    m_id = id.m_id;
}

bool DashAdaptationSetKey::operator<(const DashAdaptationSetKey &o) const {
    if (m_streamType < o.m_streamType)
        return true;
    if ((m_streamType == o.m_streamType) && (m_codecFourCC < o.m_codecFourCC))
        return true;
    if ((m_streamType == o.m_streamType) && (m_codecFourCC == o.m_codecFourCC) && (m_lang < o.m_lang))
        return true;
    // Note: The attributes that go into this comparison is driven by
    // the kind of pigeon-hole-ing that can is needed/tolerated by a
    // particular project. Most of it wont impact the regular
    // operations of the refreshStreams / stream selection layer -
    // just the sameness of the stream-id assigned to the adaptation sets.
    //
    // The initial version included flags as another primary attribute
    // but often there is only one sub-track (with same value for
    // remaining attribs) which might be tagged as caption in one
    // period and subtitle in another but intended to be considered simlar
    // presented seamlessly. This lead to removing flags from the primary key.
    return false;
}

porting::string DashAdaptationSetKey::toString(bool primaryOnly) const {
    if (primaryOnly) {
        return to_string(m_streamType) + "/" + m_codecFourCC + "/" + m_lang + "/-/-";
    }
    return to_string(m_streamType) + "/" + m_codecFourCC + "/" + m_lang + "/" + porting::lexical_cast<porting::string>(m_flags) + "/" + m_id;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
