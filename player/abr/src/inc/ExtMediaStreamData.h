/*
 * Copyright (c) 2014: NDS Limited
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

#ifndef EXTMEDIASTREAMDATA_H
#define EXTMEDIASTREAMDATA_H


#include "AbrCommon.h"
#include "Primitive.h"
#include "StringOverlay.h"
#include "Uri.h"
#include "ABR.h"

namespace abr {
/**
* hold the additional media data for subtitle and audio
*/
class ExtMediaStreamData
{
public:
    /**
     * Default constructor.
     */
    ExtMediaStreamData() : m_streamType(ABR_STREAM_AUDIO) {};
    /**
     *  constructor.
     * @param streamType Type of ext media stream (currently subtitles and audio are supported)
     * @param streamType Name The name of the stream
     * @param streamType GroupId the group of the ext media
     */
    ExtMediaStreamData(const ABR_STREAM_TYPE streamType, const porting::string &name, const porting::string &groupID);

   /**
     * Return the stream unique label for representing this stream.
     * @return stream unique label.
     */
    const porting::string &getLabel() const;
    /**
     * Return the stream type.
     * @return stream type.
     */
    ABR_STREAM_TYPE getStreamType() const;
    /**
     * Return the media's title.
     * @return media name.
     */
    const porting::string &getName() const;
    /**
     * Return the media's group.
     * @return media group.
     */
    const porting::string &getGroupId() const;
    /**
     * Return the media's langauge.
     * @return media langauge.
     */
    const porting::string &getLang() const;
    /**
     * Return the stream playlist uri pair (absolute and relative uri's).
     * @return playlist uri.
     */
    const UriPair &getUri() const;
    /**
     * Return a bitmask or the media selection flags. The flags are of type ABR_MEDIA_SELECTION_FLAGS
     * @return The selection flags.
     */
    int getMediaSelectionFlags() const;
    /**
     * Return a true is the stream is selected for download
     * @return true if the stream is selected.
     */
    bool isSelected() const;
    /**
     * Return unique integer identifier for the stream
     * @return unique identifier for the stream
     */
    int getId() const;
    /**
     * Return the media's codec.
     * @return media codec.
     */
    const porting::string &getCodec() const;
    /**
     * Set the unique identifier of the stream, user must make sure that this Id is realy unique
     * @param id The unique identifier of the stream
     */
    void setId(const int id);
    /**
     * Set the selected flag of the stream, true means that the stream is selected for download
     * @param val boolean value for selecting/deselection the stream
     */
    void setSelected(const bool val);
    /**
     * Set the language of the media
     * @param lang langauge string
     */
    void setLang(const porting::string &lang);
    /**
     * Set the uri of the media's playlist
     * @param uri uri pair for the media playlist
     */
    void setUri(const UriPair &uri);
    /**
     * Set the media selection flags
     * @param value A bitmask for the media selection flags (the flags are of ABR_MEDIA_SELECTION_FLAGS)
     */
    void setMediaSelectionFlags(const int value);

    /**
     * Set the codec of the media
     * @param codec codec string
     */
    void setCodec(const porting::string &lang);

    operator ABR_STREAM_DETAIL() {
        ABR_STREAM_DETAIL retVal = {};
        retVal._friendlyName = getName().c_str();
        retVal._id = static_cast<abr_uint16_t>(getId());
        retVal._isSelected = isSelected();
        enum {charArraySize = 3};
        if (getLang().size() <= charArraySize) {
            strcpy(&retVal._lang[0], getLang().c_str());
        } else {
            retVal._extendedLang = getLang().c_str();
            retVal._lang[0] = '\0';
        }
        retVal._parentGroup = getGroupId().c_str();
        retVal._selectionProperties = getMediaSelectionFlags();
        retVal._type = getStreamType();
        retVal._fullCodecName = getCodec().c_str();
        return retVal;
    }

    /** Comparison operator - specifically only checks fields that are extracted
     * from the content/manifest - skipping m_selected as this is set indirectly
     * by the HOST through the refreshStreamCallbacks() API
     */
    bool operator== (const ExtMediaStreamData &rhs) const {
        return ((m_streamType == rhs.m_streamType) &&
                (m_name == rhs.m_name) &&
                (m_groupId == rhs.m_groupId) &&
                ((m_uri.absoluteUri == rhs.m_uri.absoluteUri) &&
                 (m_uri.relativeUri == rhs.m_uri.relativeUri)) &&
                (m_lang == rhs.m_lang) &&
                (m_mediaSelectionFlags == rhs.m_mediaSelectionFlags) &&
                (m_id == rhs.m_id) &&
                (m_label == rhs.m_label) &&
                (m_codec == rhs.m_codec));
    }

    /**
     * Set the name of the media
     * @param name Name string
     */
    void setName(const porting::string &name);

    /**
     * Set the group id for the media
     * @param groupId Group id for this media
     */
    void setGroupId(const char *groupId);

    /**
     * Set the type of the stream
     * @param type Type of stream
     */
    void setStreamType(ABR_STREAM_TYPE type);

private:
    /**
     * creates a unique label to represent the media
     */
    void createLabel();

    // type of stream represented by this media
    ABR_STREAM_TYPE m_streamType;
    /// The friendly name of the media type
    porting::string m_name;
    ///An identifier indicating to which group the media belongs.
    porting::string m_groupId;
    /// the relative + absolute uri of the playlist file for this media
    UriPair m_uri;
    /// language of the stream.
    porting::string m_lang;
    /// a bitmask for the media selection flags - use the ABR_MEDIA_SELECTION_FLAGS enum
    Primitive<int,0> m_mediaSelectionFlags;
    // Whether the host app has selected this stream for delivery
    Primitive<bool,false> m_selected;
    // A unique Id for this stream
    Primitive<int16_t,0> m_id;
    // a unique label to represent the media
    porting::string m_label;
    // the codec for this stream
    porting::string m_codec;

};

} // namespace abr


#endif // EXTMEDIASTREAMDATA_H
