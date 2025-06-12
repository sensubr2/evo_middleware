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
#ifndef BITSTREAMPARSER_H
#define BITSTREAMPARSER_H

#include "AbrCommon.h"
#include "BitstreamCommon.h"
#include "BitstreamOptionalValue.h"
#include "BitstreamStructuresDetail.h"
#include "BitstreamTypes.h"
#include "Primitive.h"

namespace bitstream {

/**
 * Parse a bitstream into structures.
 * T must be a derivative of BitstreamBuffer or conform to its interface.
 */
template<typename T>
class BitstreamParser : private legacy_abr::NotAllocatable {
public:
    /**
     * Create a new parser to parse @param buffer
     */
    explicit BitstreamParser(T buffer);

    /**
     * Provide a linear parse of an entire structure using an empty decoding profile.
     * @param structure The structure to parse.
     * @return Returns true if the parsing completed successfully.
     */
    template<typename Structure>
    bool parseAll(Structure &structure);

    /**
     * Provide a linear parse of an entire structure using a specific decoding profile.
     * @param structure The structure to parse.
     * @param decodingProfile The decoding profile to use during parsing.
     * @return Returns true if the parsing completed successfully.
     */
    template<typename Structure, typename DecodingProfile>
    bool parseAll(Structure &structure, DecodingProfile &decodingProfile);
    
    /**
     * Parse a simple data type.
     * DataType is the the data type being parsed.
     * @param dataType The instance of DataType to parse.
     * @return True if parsing succeeded.
     */
    template<typename DataType>
    bool parse(DataType &dataType);

    /**
     * Discard (skip over) a given number of bits in the bitstream.
     * @param bits The number of bits to skip.
     * @return True if there was enough bits to discard.
     */
    bool discard(const unsigned int bits);

    /**
     * @return The current number of bits consumed from the bitstream.
     */
    int getCurrentOffset() const;

    /**
     * @return True if all bits in the bitstream have been consumed.
     */
    bool eof() const;

    /**
     * Return a const reference to the underlying buffer.
     * @return A const reference to the underlying buffer.
     */
    const T &getBuffer() const;

private:
    /**
     * Parse the next item in a structure.
     * @param endIndex The entry index to stop at.
     * @param field The next field to decode.
     * @param structure The full structure @param field belongs to.
     * @param decodingProfile The decoding profile to use for decode.
     * @param currentBitOffset The current bit offset to decode from.
     * @param isCompoundStructure Flag to indicate if the field to decode is an embedded compound structure.
     * @param isLastFlag Flag to indicate if this field is the last in the structure.
     * @return True if all entries up to endIndex were decoded successfully.
     */
    template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile>
    bool parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, const IntType<false> isCompoundStructure, const IntType<true> isLastFlag);
    template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile>
    bool parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, const IntType<true> isCompoundStructure, const IntType<true> isLastFlag);
    template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile, typename CompoundType>
    bool parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, const CompoundType isCompoundStructure, const IntType<false> isLastFlag);

    /**
     * Parse a single storage type in a structure.
     * @param index The index of this field in the structure.
     * @param field The field to decode.
     * @param structure The structure the field belongs to.
     * @param decodingProfile The decoding profile to use.
     * @param currentBitOffset The bit offset within the buffer to decode from.
     */
    template<int index, typename FieldType, typename Structure, typename DecodingProfile>
    bool parse(IntType<detail::FIELD_TYPE_BASIC_STORAGE_TYPE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile);

    /**
     * Parse a single vector in a structure.
     * @param field The vector to decode.
     * @param decodingProfile The decoding profile to use.
     * @param currentBitOffset The bit offset within the buffer to decode from.
     */
    template<int index, typename FieldType, typename Structure, typename DecodingProfile>
    bool parse(IntType<detail::FIELD_TYPE_VECTOR>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile);

    /**
     * Parse an optional value if it is populated.
     * @param field The vector to decode.
     * @param decodingProfile The decoding profile to use.
     * @param currentBitOffset The bit offset within the buffer to decode from.
     */
    template<int index, typename FieldType, typename Structure, typename DecodingProfile>
    bool parse(IntType<detail::FIELD_TYPE_OPTIONAL_VALUE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile);

    /**
     * Parse a compound field structure.
     * @param field The vector to decode.
     * @param decodingProfile The decoding profile to use.
     * @param currentBitOffset The bit offset within the buffer to decode from.
     */
    template<int index, typename FieldType, typename Structure, typename DecodingProfile>
    bool parse(IntType<detail::FIELD_TYPE_COMPOUND_STRUCTURE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile);

    void advance(const int advanceBits);

    /// The underlying buffer.
    T m_buffer;
    /// The current offset in the buffer in bits.
    Primitive<int> m_dataOffsetBits;
};

} // namespace abr

#include "BitstreamParserInline.h"

#endif

