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
#ifndef M3U8CONTENTLOADER_H
#define M3U8CONTENTLOADER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "FileParserBase.h" // For enum MANIFEST_FILE_TYPE
#include "M3u8MediaSource.h"
#include "M3u8ParserErrorHandler.h"
#include "M3u8Representation.h"
#include "M3u8RepresentationSet.h"
#include "M3u8Tag.h"
#include "M3u8UriBuilder.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "RemoveCopy.h"
#include "StaticPolicy.h"
#include "ByteRangeUri.h"
#include "DateRangeParser.h"

// limit the number of media sources that M3u8ContentLoader should process in a manifest file
#define MAX_NUM_MEDIA_SOURCES 100000

namespace abr {

namespace m3u8 {

template<typename newtype>
bool convertSecondsTo(const StringOverlay &durationStr, newtype &value, const int* decimalMultiplier, const bool supportDecimal, const bool supportNegative);

bool durationSecondsToNanos(const StringOverlay &durationStr, DurationNanos &value, const bool supportDecimal, const bool supportNegative);
bool durationSecondsToMs(const StringOverlay &durationStr, DurationMs &value, const bool supportDecimal, const bool supportNegative);

/**
 * Loads an m3u or m3u8 file from a given URI and parses it, reporting parsing
 * failures and exposing the asset details, media sources and representations
 * encapsulated within it.
 */
class M3u8ContentLoader : private porting::noncopyable {
    friend class M3u8ContentLoaderTest;
public:
    /**
     * Parse a pre-downloaded M3u or M3u8 file.
     * @param doc The document to parse.
     * @param fileDetails The URL of the file that the document came from.
     * @param tagMap The tag map to use to register tag multiplicity found.
     * @param dateRanges A pointer to storage for date ranges.
     */
    M3u8ContentLoader(
        const porting::vector<char> &doc,
        porting::shared_ptr<ByteRangeUri>& fileDetails,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<DateRanges> dateRanges = porting::shared_ptr<DateRanges>(),
        porting::shared_ptr<M3u8MediaSourceSet> lastParsedSourceSet = porting::shared_ptr<M3u8MediaSourceSet>()
        );

    /**
     * Virtual destructor
    */
    virtual ~M3u8ContentLoader() {}

    /**
     * @brief operator ()
     * Do the parsing.
     */
    void operator()();

    /**
     * Returns true if no error occurred during retrieval or parsing of this
     * content loader or child content loaders.
     * @param[out] errorStatus is a specific error to be passed to the protocol
     * @return True if the retrieval and parsing succeeded.
     */
    bool parsedOk(ABR_STATUS& errorStatus);

    /**
     * Return the asset type declared in the asset.
     * @return The type of this asset.
     */
    ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return a vector of media sources that are referenced in this file.
     * Since the content loader makes no use of the parsed data, the caller
     * can consume, modify or destroy the contents as it sees fit.
     * @return A vector of media sources referenced in this file.
     */
    porting::shared_ptr<M3u8MediaSourceSet> getMediaSources();

    /**
     * Return a set of representations found in this file.  If no
     * representations are found, then a default representation is returned
     * containing all of the media sources found in the parsed file.
     * @return A copy of the representations found in this file.
     */
    M3u8RepresentationSet getRepresentations();

    /**
     * Return a representation set with a single representation
     * containing all of the media sources found in the parsed file.
     * @param streamType is EXT_STREAM_INF, EXT_STREAM_INF or EXT_MEDIA.
     * @return A copy of the representations found in this file.
     */
    M3u8RepresentationSet getDefaultRepresentationSet(M3u8Representation::TYPE streamType = M3u8Representation::EXT_STREAM_INF);

    /**
     * Return the Target Duration found in this file.  If no target
     * duration was found then zero will be returned
     * @return the target duration
     */
    DurationMs getTargetDuration() const;

    /**
     * Return the version number found in this file.  If no version
     * was found then one will be returned
     * @return the playlist version
     */
    int getVersionNumber() const;

    /**
     * Method to determine if the parsed document is a media playlist
     * or a master index file.
     * @return the url type
     */
    URL_TYPE getUrlType() const;

    /**
     * @brief isDynamicallyUpdating
     * @return true if the file has to be reload because it can change (LIVE) or grow (VOD type EVENT)
     */
    bool isDynamicallyUpdating() const;

    /**
     * Gets the target tuning time in milliseconds.
     * @param[out] targetTuningTimeMs is the target tuning time to be returned.
     * @return true if the target tuning time is set. False otherwise.
     */
    bool getTargetTuningTimeMs(DurationMs& targetTuningTimeMs);

    /**
     * Gets the start offset in milliseconds.
     * (positive values measure from the start of the playlist, negative measure from the end of the playlist)
     * @param[out] startOffsetMs is the target start offset to be returned.
     * @return true if the start offset is set. False otherwise.
     */
    bool getStartOffsetMs(DurationMs& startOffsetMs);

    /**
     * @return true if the playlist contains EXT-X-I-FRAMES-ONLY tag
     */
    bool isIFrameOnly() const;

    /**
     * @return the media sequence number of the last parsed playlist
     */
    MediaSequenceType getCurrentMediaSequence() const;

private:
    /// Represents the basic types of the m3u8 entries.
    enum M3u8EntryType {
        /// The entry is a blank link.
        M3U8_ENTRY_BLANK,
        /// The entry is a comment.
        M3U8_ENTRY_COMMENT,
        /// The entry is an M3u8 tag.
        M3U8_ENTRY_TAG,
        /// The entry is a URI.
        M3U8_ENTRY_URI
    };

    /**
     * @brief The PlayListEventTpe enum
     * type for the eventType tag, Is used to know if the tag is present and
     * to define the valid valus. These values could be:
     */
    enum PlayListEventTpe{
        NONE,//The EventType tag is not defined
        VOD,//The EventType is defined as VOD
        EVENT//The EventType is defined as EVENT
    };

    /// The function signature for a tag handler. */
    typedef void (M3u8ContentLoader::*TagHandler)(const M3u8Tag &tag);
    /// Typedef for a tag list associated with a URI found in an M3u8 file.
    typedef RemoveCopy<porting::vector<M3u8Tag> > UriTagList;
    /** Type type of the map between a tag and its handler. */
    typedef porting::map<TagType, TagHandler> TagHandlerMapType;

    /**
     * Parse a downloaded document.
     * @param doc A reference to the document contents to parse.
     * @param manifestFileType The type of the document being parsed.
     */
    void parseDocument(const porting::vector<char> &doc);

    /**
     * Handle an unknown tag.
     * @param tag The tag being handled.
     */
    void handleUnknownTag(const M3u8Tag &tag);

    /**
     * Handle an EXTM3U tag.
     * @param tag The tag being handled.
     */
    void handleTagExtM3u(const M3u8Tag &tag);

    /**
     * Handle an EXTINF tag.
     * @param tag The tag being handled.
     */
    void handleTagExtInf(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-KEY tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXKey(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-MAP tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXMap(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-MEDIA-SEQUENCE tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXMediaSequence(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-DATERANGE tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXDaterange(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-PLAYLIST-TYPE tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXPlaylistType(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-STREAM-INF tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXStreamInf(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-I-FRAME-STREAM-INF tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXIFrameStreamInf(const M3u8Tag &tag);

    /**
    * Handle an EXT-X-PROGRAM-DATE-TIME tag.
    * @param tag The tag being handled.
    */
   void handleTagExtXProgramDateTime(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-TARGETDURATION tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXTargetDuration(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-ENDLIST tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXEndList(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-VERSION tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXVersion(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-DISCONTINUITY tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXDiscontinuity(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-DISCONTINUITY-SEQUENCE tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXDiscontinuitySequence(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-MEDIA tag.
     * @param tag The tag being handled.
     */

    void handleTagExtXMedia(const M3u8Tag &tag);


    /**
     * Handle an EXT-X-SOURCE tag. Default implementation ignores this tag.
     * doTagExtXSource has to be overriden.
     * @param tag The tag being handled.
     */
    void handleTagExtXSource(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-REMOTE tag. Default implementation ignores this tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXRemote(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-START tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXStart(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-I-FRAMES-ONLY tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXIFramesOnly(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-BYTERANGE tag.
     * @param tag The tag being handled.
     */
    void handleTagExtXByteRange(const M3u8Tag &tag);

    /**
     * Returns the basic type of a line in the M3u8 file (blank line, comment, uri, tag).
     * @param entry The line to return the type for.
     * @param leadingWhitespace Set to true if leading whitespace is found, else false.
     * @return The basic entry type of the M3u8 line.
     */
    static M3u8EntryType getM3u8EntryType(const StringOverlay &entry, bool &leadingWhitespace);

    /**
     * Static initializer for m_tagHandlers.
     * @return Initialization for m_tagHandlers.M3u8ContentLoader::
     */
    static TagHandlerMapType tagHandlersInitializer();

    /// The location of the playlist file being parsed.
    const porting::shared_ptr<ByteRangeUri> m_fileDetails;

    /// Map of M3u8 tags.
    M3u8Tag::TagMapType &m_tagMap;

    /// The target duration parameter read from the EXT-X-TARGETDURATION tag.
    Primitive<DurationMs> m_targetDurationMs;

    /// Flag to denote the the play list has end of list tag
    Primitive<bool, false> m_endTagExists;

    /// This flag is used to distinguish the case EVENT_TYPE_VOD & NO_END_OF_LIST_TAG
    /// in order to raise a log error at the end of parsing and not reload.
    Primitive<PlayListEventTpe, NONE> m_setType;

    /// accumulative value.
    UtcTimeInstant m_currentUtcAsEpochMs;

    /// The type of event the playlist declares this asset as.
    Primitive<ABR_ASSET_TYPE, ABR_ASSET_TYPE_LIVE> m_eventType;

    /// A flag to indicate if we have found enable the enable extensions tag.
    Primitive<bool> m_enableExtensionTags;

    /// True if the target tuning time is set. False otherwise.
    Primitive<bool, false> m_targetTuningTimeIsSet;

    /// The target tuning time from the EXT-X-START tag.
    Primitive<DurationMs> m_targetTuningTimeMs;

    /// True if the target tuning time is set. False otherwise.
    Primitive<bool, false> m_startOffsetIsSet;

    /// The target tuning time from the EXT-X-START tag.
    Primitive<DurationMs> m_startOffsetMs;

    /// True if EXT-X-I-FRAMES-ONLY tag is seen
    Primitive<bool> m_iframesOnly;

    // True if there is at least one EXT-X-I-FRAME-STREAM-INF tag in master playlist
    Primitive<bool> m_iframesAvailable;

    // True if the discontinuity tag was found
    Primitive<bool, false> m_discontinuityExists;

    // True if we have seen a VG-DRM EXT-X-KEY tag
    Primitive<bool> m_seenKeyTagVGDRM;

    /** A map containing a handler map for each of live and vod. */
    static const Static<TagHandlerMapType, ABR_STATIC_POLICY> m_tagHandlers;



    /**
     * Handle an EXT-X-SOURCE tag. This method is overwritten by M3u8ContentLoaderExt class.
     * @param tag The tag being handled.
     */
    virtual void doTagExtXSource(const M3u8Tag &tag) {}

    /**
     * Handle an EXT-X-REMOTE tag. This method is overwritten by M3u8ContentLoaderExt class.
     * @param tag The tag being handled.
     */
    virtual void doTagExtXRemote(const M3u8Tag &tag) {}

    /// A storage for class ids of those classes where there is an end-on-next
    porting::vector<porting::string> m_rangesThatShouldNotOverlap;

    /// If there is a date range with end-on-next=yes, check that other date ranges with the same class do not overlap.
    bool rangesWithEndOnNextOverlap();

    /// A flag indicating that we have parsed a program date time tag.
    Primitive <bool, false> m_programDateTimeFound;

    /// A flag indicating that a program date time tag is required in this playlist.
    Primitive <bool, false> m_programDateTimeRequired;

protected:
    /// Handler for errors.
    M3u8ParserErrorHandler m_errorHandler;

    /// Builder for compiling URI's.
    M3u8UriBuilder m_uriBuilder;

    /// The version number read from the EXT-X-VERSION tag.
    Primitive<int, 1> m_versionNumber;

    /// The current media sequence number.
    Primitive<MediaSequenceType> m_mediaSequence;

    /// The current discontinuity sequence number.
    Primitive<MediaSequenceType> m_discontinuitySequence;

    /// Playlists referenced by this resource.
    M3u8RepresentationSet m_representations;

    /// Media initialization section details we read from EXT-X-MAP tag.
    porting::shared_ptr<ByteRangeUri> m_initSectionUriDetails;

private:
    // A pointer to storage for date ranges
    porting::shared_ptr<DateRanges> m_dateRanges;

    // Storage for date range ids, used to ensure their uniqueness
    porting::vector<porting::string> m_dateRangeIds;

    /// Media resources referenced by this playlist.
    porting::shared_ptr<M3u8MediaSourceSet> m_mediaSources;

    Primitive<bool> m_seenHighPrecisionAudio;
};

/**
 * @brief The M3u8ContentLoaderExt class do the real work
 *  for handeling EXT-X-SOURDE and EXT-X-REMOTE
 */
class M3u8ContentLoaderExt : public M3u8ContentLoader {
    friend class M3u8ContentLoaderTest;

public:
    /**
     * @see M3u8ContentLoader
     */
    M3u8ContentLoaderExt(
        const porting::vector<char> &doc,
        porting::shared_ptr<ByteRangeUri>& fileDetails,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<DateRanges> dateRanges = porting::shared_ptr<DateRanges>(),
        porting::shared_ptr<M3u8MediaSourceSet> lastParsedSourceSet = porting::shared_ptr<M3u8MediaSourceSet>())
        : M3u8ContentLoader(doc,
                            fileDetails,
                            tagMap,
                            dateRanges,
                            lastParsedSourceSet) {
    }

private:

    /**
     * Handle an EXT-X-SOURDE tag.
     * @param tag The tag being handled.
     */
    virtual void doTagExtXSource(const M3u8Tag &tag);

    /**
     * Handle an EXT-X-REMOTE tag.
     * @param tag The tag being handled.
     */
    virtual void doTagExtXRemote(const M3u8Tag &tag);
};


} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
