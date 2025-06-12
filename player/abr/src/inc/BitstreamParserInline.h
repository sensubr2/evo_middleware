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
#ifndef BITSTREAMPARSERINLINE_H
#define BITSTREAMPARSERINLINE_H

#include "BitstreamParser.h"

#include "EmptyDecodingProfile.h"
#include "PortableObjects.h"

namespace bitstream {

template<typename T>
BitstreamParser<T>::BitstreamParser(T buffer) : m_buffer(buffer) {
}

template<typename T>
template<typename Structure>
bool BitstreamParser<T>::parseAll(Structure &structure) {
  EmptyDecodingProfile decodingProfile;
  return parseAll(structure, decodingProfile);
}

template<typename T>
template<typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parseAll(Structure &structure, DecodingProfile &decodingProfile) {
    return
        parseNext<Structure::INDEX>(
            structure.template get<static_cast<typename Structure::IndexType>(0)>(),
            structure,
            decodingProfile,
            IntType<IsDerivative<detail::BeginList, typename detail::DataTypeOf<Structure, 0>::Type::EncapsulatedType>::VALUE>(),
            IntType<Structure::INDEX == 0>());
}

template<typename T>
template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, IntType<false> isCompoundStructure, IntType<true> isLastFlag) {
    // Pre-decode
    bool decodeOk = decodingProfile.preDecode(IntType<FieldType::INDEX>(), *this, structure);

    // Decode
    if (decodeOk) {
        decodeOk = parse<FieldType::INDEX>(typename detail::TypeOfField<typename FieldType::EncapsulatedType>::Type(), field.m_data, structure, decodingProfile);
    }
    
    // Post-decode
    if (decodeOk) {
        decodeOk = decodingProfile.postDecode(IntType<FieldType::INDEX>(), *this, structure);
    }

    return decodeOk;
}

template<typename T>
template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, const IntType<true> isCompoundStructure, const IntType<true> isLastFlag) {
    // Pre-decode
    bool decodeOk = decodingProfile.preDecode(IntType<FieldType::INDEX>(), *this, structure);

    // Decode
    if (decodeOk) {
        decodeOk = parseAll(static_cast<typename FieldType::EncapsulatedType&>(field.m_data), decodingProfile);
    }
    
    // Post-decode
    if (decodeOk) {
        decodeOk = decodingProfile.postDecode(IntType<FieldType::INDEX>(), *this, structure);
    }

    return decodeOk;
}


template<typename T>
template<int endIndex, typename FieldType, typename Structure, typename DecodingProfile, typename CompoundType>
bool BitstreamParser<T>::parseNext(FieldType &field, Structure &structure, DecodingProfile &decodingProfile, const CompoundType isCompoundStructure, IntType<false> isLastFlag) {
    // Do everything we do on the last decode.
    bool decodeOk =
        parseNext<endIndex>(
            field,
            structure,
            decodingProfile, 
            isCompoundStructure,
            IntType<true>());

    // Also decode the next field too.
    if (decodeOk) {
        // Decode the next field.
        decodeOk = parseNext<endIndex>(
            field.next(structure),
            structure,
            decodingProfile,
            IntType<IsDerivative<detail::BeginList, typename detail::DataTypeOf<Structure, static_cast<int>(FieldType::INDEX) + 1>::Type::EncapsulatedType>::VALUE>(),
            IntType<endIndex == FieldType::INDEX + 1>());
    }

    return decodeOk;
}

template<typename T>
template<int index, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parse(IntType<detail::FIELD_TYPE_BASIC_STORAGE_TYPE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile) {
    bool result = m_buffer.read(m_dataOffsetBits, field);
    advance(field.getSizeBits());    
    return result;
}

template<typename T>
template<int index, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parse(IntType<detail::FIELD_TYPE_VECTOR>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile) {
    bool allOkay = true;

    // Iterators can't be used here, since the decoding policy can reallocate 
    // the vector after the decoding of each entry.
    for (size_t count = 0; allOkay && count < field.size(); ++count) {
        allOkay = parse<index>(typename detail::TypeOfField<typename FieldType::value_type>::Type(), field[count], structure, decodingProfile);

        if (allOkay) {
            allOkay = decodingProfile.postVectorEntryDecode(IntType<index>(), *this, structure);
        }
    }

    return allOkay;
}

template<typename T>
template<int index, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parse(IntType<detail::FIELD_TYPE_OPTIONAL_VALUE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile) {
    bool okay = true;

    if (field.get()) {
        // Field is present.  Decode it.
        okay = parseAll(*field, decodingProfile);
    }

    return okay;
}

template<typename T>
template<int index, typename FieldType, typename Structure, typename DecodingProfile>
bool BitstreamParser<T>::parse(IntType<detail::FIELD_TYPE_COMPOUND_STRUCTURE>, FieldType &field, Structure &structure, DecodingProfile &decodingProfile) {
    return parseAll(field, decodingProfile);
}

template<typename T>
bool BitstreamParser<T>::discard(const unsigned int bits) {
    m_dataOffsetBits += bits;

    bool ok = (m_dataOffsetBits <= static_cast<int>(m_buffer.getSizeBits()));
    if (!ok) {
        m_dataOffsetBits = m_buffer.getSizeBits();
    }

    return ok;
}

template<typename T>
bool BitstreamParser<T>::eof() const {
    return static_cast<unsigned int>(m_dataOffsetBits) >= m_buffer.getSizeBits();
}

template<typename T>
int BitstreamParser<T>::getCurrentOffset() const {
    return m_dataOffsetBits;
}

template<typename T>
template<typename DataType>
bool BitstreamParser<T>::parse(DataType &dataType) {

    const bool ok = m_buffer.read(m_dataOffsetBits, dataType);
    m_dataOffsetBits = abr::porting::max(m_dataOffsetBits + DataType::SIZE_BITS, m_buffer.getSizeBits());
    return ok;
}

template<typename T>
void BitstreamParser<T>::advance(const int advanceBits) {
    m_dataOffsetBits = m_dataOffsetBits + advanceBits;
    bool ok = (m_dataOffsetBits <= static_cast<int>(m_buffer.getSizeBits()));
    if (!ok) {
        m_dataOffsetBits = static_cast<int>(m_buffer.getSizeBits());
    }
}

} // namespace abr

#endif

