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
#ifndef BITSTREAMRANDOMACCESSOR_H
#define BITSTREAMRANDOMACCESSOR_H

#include "BitstreamLocalStorage.h"
#include "BitstreamStructuresDetail.h"
#include "BitstreamTypes.h"
#include "EmptyDecodingProfile.h"
#include "IsDerivative.h"

#include "Primitive.h"

namespace bitstream {

/**
 * A forward declaration of the bitstream random accessor reference.
 */
template<typename BufType, typename Structure, typename CPType>
class BitstreamRandomAccessorRef;

/**
 * Provide access to an addressable value overlaid on a bitstream.
 */
template<typename T, typename BufType>
class AddressableValue {
public:
    /**
     * Constructor which specifies the overlay point.
     * @param T Not used.
     * @param buffer The buffer to overlay upon.
     * @param dataOffsetBits The buffer offset of the overlay in bits.
     */
    AddressableValue(T, BufType &buffer, const int dataOffsetBits) :
        m_buffer(buffer),
        m_dataOffsetBits(dataOffsetBits) {
    }

    /**
     * Implicitly convert to a const version of the underlying loacl storage type.
     * Reads the data from the underlying buffer and stores it in local storage.
     * @return Returns a const reference to the read value from local storage.
     */
    operator const typename LocalStorage<T>::LocalStorageType &() {
        m_buffer.read(m_dataOffsetBits, m_value);
        return m_value.m_value;
    }

    /**
     * Assignment operator.
     * Allow assignment to the underlying addressable value.
     * @param v The value being assigned.
     * @return A reference to *this.
     */
    AddressableValue<T, BufType> &operator=(const typename LocalStorage<T>::LocalStorageType &v) {
        m_value.m_value = v;
        m_buffer.write(m_dataOffsetBits, m_value);
        return *this;
    }

    /**
     * Return the offset of the overlay in bits.
     */
    int getOffsetBits() const {
        return m_dataOffsetBits;
    }

private:
    /// The underlying buffer to overlay the addressable value upon.
    BufType &m_buffer;
    /// The data offset in bits within the underlying buffer to read from.
    const int m_dataOffsetBits;
    /// Local storage for reading the value to.
    LocalStorage<T> m_value;
};

/**
 * Provide access to an optional value overlaid on a bitstream.
 */
template<typename T, typename BufType, typename CPType, bool isCompoundType>
class AddressableOptionalValue {
public:
    AddressableOptionalValue();
    /**
     * Provide access to an optional value overlaid on a bitstream.
     * @param optionalValue The optional value being overlaid.
     * @param buffer The buffer providing the storage.
     * @param dataOffsetBits The buffer offset of the overlay in bits.
     * @param codingPolicy The coding policy being used.
     */
    AddressableOptionalValue(T &optionalValue, BufType &buffer, const int dataOffsetBits, CPType &codingPolicy) :
        m_optionalValue(optionalValue),
        m_codingPolicy(codingPolicy),
        m_buffer(buffer),
        m_dataOffsetBits(dataOffsetBits) {
    }

    /**
     * Return a pointer to the underlying optional value.
     * @return Delegated value from from optional value get method.
     */
    AddressableValue<typename T::DataType, BufType> *get() {
        return m_optionalValue.get() ? m_dereferencedValue : 0;
    }

    /**
     * Dereference the underlying optional value.
     * @return Delegated value from optional value get method.
     */
    typename T::DataType *operator->() {
        return &m_dereferencedValue;
    }

    /**
     * Returns the offset of the overlay in bits.
     * @return The offset of the overlay in bits.
     */
    int getOffsetBits() const {
        return m_dataOffsetBits;
    }
private:
    /// A reference to the optioanl value.
    T &m_optionalValue;
    /// The coding policy being used.
    CPType &m_codingPolicy;
    /// Storage for the underlying value.
    AddressableValue<typename T::DataType, BufType> m_dereferencedValue;
    /// A reference to the underlying buffer.
    BufType &m_buffer;
    /// The data offset in bits within the underlying buffer to read from.
    const int m_dataOffsetBits;
};

/**
 * Provide access to an optional value overlaid on a bitstream.
 */
template<typename T, typename BufType, typename CPType>
class AddressableOptionalValue<T, BufType, CPType, true> {
public:
    AddressableOptionalValue();
    /**
     * Provide access to an optional value overlaid on a bitstream.
     * @param optionalValue The optional value being overlaid.
     * @param buffer The buffer providing the storage.
     * @param dataOffsetBits The buffer offset of the overlay in bits.
     */
    AddressableOptionalValue(T &optionalValue, BufType &buffer, const int dataOffsetBits, CPType &codingPolicy) :
        m_optionalValue(optionalValue),
        m_codingPolicy(codingPolicy),
        m_buffer(buffer),
        m_dataOffsetBits(dataOffsetBits),
        m_dereferencedValue(m_buffer, m_codingPolicy, *m_optionalValue, m_dataOffsetBits) {
    }

    /**
     * Return a pointer to the underlying optional value.
     * @return Delegated value from from optional value get method.
     */
    template<typename T::DataType::IndexType i>
    BitstreamRandomAccessorRef<BufType, typename T::DataType, CPType> *get();

    /**
     * Dereference the underlying optional value.
     * @return Delegated value from optional value get method.
     */
    BitstreamRandomAccessorRef<BufType, typename T::DataType, CPType> *operator->() {
        return &m_dereferencedValue;
    }

    /**
     * Dereference the underlying optional value.
     * @return Delegated value from optional value get method.
     */
    BitstreamRandomAccessorRef<BufType, typename T::DataType, CPType> &operator*() {
        return m_dereferencedValue;
    }

    /**
     * Returns the offset of the overlay in bits.
     * @return The offset of the overlay in bits.
     */
    int getOffsetBits() const {
        return m_dataOffsetBits;
    }
private:
    /// A reference to the optioanl value.
    T &m_optionalValue;
    /// The coding policy being used.
    CPType &m_codingPolicy;
    /// A reference to the underlying buffer.
    BufType &m_buffer;
    /// The data offset in bits within the underlying buffer to read from.
    const int m_dataOffsetBits;
    /// Storage for the underlying value.
    BitstreamRandomAccessorRef<BufType, typename T::DataType, CPType> m_dereferencedValue;
};

/**
 * A compile-time only structure for meaningful template error messages.
 * At compile time, if the derived type has no deferencing type mapper, then this type is used.
 */
struct UnhandleDerivedReturnTypeForBitstreamRandomAccessor;

/**
 * Derive the return type of the type that will be returned from dereferencing an accessor index.
 * If no dereferencing type mapping is provided for the deferenced type, then this unspecialised
 * template provides a more meaningful error message.
 * @param BufType The type of the underlying buffer.
 * @param Structure The type of the structure being addressed.
 * @param i The index within the structure being addressed.
 * @param CPType The Coding policy type.
 * @param T The storage type.
 */
template<typename BufType, typename Structure, typename Structure::IndexType i, typename CPType, typename T>
struct DerivedReturnType {
    /// Default mapping for unhandled types.
    typedef UnhandleDerivedReturnTypeForBitstreamRandomAccessor Type;
};

/**
 * Partial specialisation of DerivedReturnType providing a mapping for FILE_TYPE_BASIC_STORAGE_TYPE.
 */
template<typename BufType, typename Structure, typename Structure::IndexType i, typename CPType>
struct DerivedReturnType<BufType, Structure, i, CPType, IntType<detail::FIELD_TYPE_BASIC_STORAGE_TYPE> > {
    typedef AddressableValue<typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, BufType> Type;
};

/**
 * Partial specialisation of DerivedReturnType providing a mapping for FIELD_TYPE_COMPOUND_STRUCTURE.
 */
template<typename BufType, typename Structure, typename Structure::IndexType i, typename CPType>
struct DerivedReturnType<BufType, Structure, i, CPType, IntType<detail::FIELD_TYPE_COMPOUND_STRUCTURE> > {
    typedef BitstreamRandomAccessorRef<BufType, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, CPType> Type;
};

/**
 * Partial specialisation of DerivedReturnType providing a mapping for FIELD_TYPE_OPTIONAL_VALUE.
 */
template<typename BufType, typename Structure, typename Structure::IndexType i, typename CPType>
struct DerivedReturnType<BufType, Structure, i, CPType, IntType<detail::FIELD_TYPE_OPTIONAL_VALUE> > {
    typedef AddressableOptionalValue<typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, BufType, CPType, IsDerivative<detail::BeginList, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType::DataType>::VALUE> Type;
};

/**
 * Provide random access to a bitstream structure by reference.
 * @param BufType The underlying buffer type.
 * @param Structure The structure being dereferenced.
 * @param CPType The coding policy type.
 */
template<typename BufType, typename Structure, typename CPType>
class BitstreamRandomAccessorRef {
public:
    /**
     * Construct an accessor for dereferencing a bistream compound structure.
     * @param buffer The underlying buffer to provide random access to.
     * @param codingProfile A reference to the coding profile to use.
     * @param structure A reference to the structure being decoded.
     * @param baseOffsetBits The offset in the buffer to begin decoding structure, in bits.
     */
    BitstreamRandomAccessorRef(
        BufType &buffer,
        CPType &codingProfile,
        Structure &structure,
        const int baseOffsetBits) :
            m_buffer(buffer),
            m_codingProfile(codingProfile),
            m_structure(structure),
            m_baseOffsetBits(baseOffsetBits) {
    }

    /**
     * Dereference an accessor using a random access index.
     * @param i The index to deference within the structure.
     * @return An object of the correct type for accessing the underlying data.
     */
    template<typename Structure::IndexType i>
    inline typename DerivedReturnType<
            BufType,
            Structure,
            i,
            CPType,
            typename detail::TypeOfField<
                typename detail::DataTypeOf<
                    Structure, i
                >::Type::EncapsulatedType
            >::Type
        >::Type get();

private:
    /// A reference to the underlying buffer.
    BufType &m_buffer;
    /// A reference to the coding profile being used.
    CPType &m_codingProfile;
    /// The structure being referenced.
    Structure &m_structure;
    /// The base offset into the buffer of the first element in the structure, in bits.
    const int m_baseOffsetBits;
};

/**
 * Provide all functionality of base class BitstreamRandomAccessorRef, plus 
 * provide storage for buffer, coding profile and data structure.
 * @param BufType The overlaid buffer type.
 * @param Structure The structure to interpret the buffer contents as.
 * @param CPType the coding profile to use.
 */
template<typename BufType, typename Structure, typename CPType = EmptyDecodingProfile>
class BitstreamRandomAccessor : public BitstreamRandomAccessorRef<BufType, Structure, CPType> {
public:
    /**
     * Provide storage and random access intepretation for a structure for buffer.
     * @param buffer The buffer to interpret.
     * @param codingProfile The coding profile to use.
     */
    explicit BitstreamRandomAccessor(const BufType &buffer, CPType codingProfile = CPType()) :
        BitstreamRandomAccessorRef<BufType, Structure, CPType>(m_buffer, m_codingProfile, m_structure, 0),
        m_buffer(buffer),
        m_codingProfile(codingProfile) {
    }
    
    /**
     * Provide direct access to the underlying buffer.
     * @return A reference to the underlying buffer.
     */
    BufType &getBuffer() {
        return m_buffer;
    }

    /**
     * Provide direct access to the underlying buffer.
     * @return A reference to the underlying buffer.
     */
    const BufType &getBuffer() const {
        return m_buffer;
    }

private:
    /// A copy of the buffer.
    BufType m_buffer;
    /// Storage for the coding profile being used.
    CPType m_codingProfile;
    /// Storage for the master structure being decoded.
    Structure m_structure;
};

namespace detail {

/**
 * Instantiates a random accessor instance for an addressable value.
 * @param IType The index type from structure (same as typename Structure::IndexType).
 * @param i The index to decode from the structure.
 * @param BufType The type of the buffer being used for data.
 * @param Structure The structure type being addressed.
 * @param CPType the coding profile type.
 * @param IntType<FIELD_TYPE_BASIC_STORAGE_TYPE> Type selector for correct overloading.
 * @param s A reference to the structure being interpreted.
 * @param buffer A reference to the buffer being read.
 * @param baseOffsetBits The offset through the buffer in bits.
 * @param codingProfile A reference to the coding profile being used.
 * @return Proxy object for accessing addressable value.
 */
template<typename IType, IType i, typename BufType, typename Structure, typename CPType>
AddressableValue<typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, BufType> getRandomAccessorType(
    IntType<FIELD_TYPE_BASIC_STORAGE_TYPE>,
    Structure &s,
    BufType &buffer,
    const int baseOffsetBits,
    CPType &codingProfile) {
    return 
        AddressableValue<
            typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType,
            BufType
        >(s.template get<i>()(), buffer, baseOffsetBits + s.template get<i>().offsetBits());
}

/**
 * Instantiates a random accessor instance for a compound structure.
 * @param IType The index type from structure (same as typename Structure::IndexType).
 * @param i The index to decode from the structure.
 * @param BufType The type of the buffer being used for data.
 * @param Structure The structure type being addressed.
 * @param CPType the coding profile type.
 * @param IntType<FIELD_TYPE_COMPOUND_STRUCTURE> Type selector for correct overloading.
 * @param s A reference to the structure being interpreted.
 * @param buffer A reference to the buffer being read.
 * @param baseOffsetBits The offset through the buffer in bits.
 * @param codingProfile A reference to the coding profile being used.
 * @return Proxy object for accessing a compound structure.
 */
template<typename IType, IType i, typename BufType, typename Structure, typename CPType>
BitstreamRandomAccessorRef<BufType, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, CPType> getRandomAccessorType(
    IntType<FIELD_TYPE_COMPOUND_STRUCTURE>,
    Structure &s,
    BufType &buffer,
    const int baseOffsetBits,
    CPType &codingProfile) {
    return
        BitstreamRandomAccessorRef<BufType, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, CPType>(
            buffer,
            codingProfile,
            s.template get<i>().m_value,
            baseOffsetBits + s.template get<i>().offsetBits()
        );
}

/**
 * Instantiates a random accessor instance for an optional value.
 * @param IType The index type from structure (same as typename Structure::IndexType).
 * @param i The index to decode from the structure.
 * @param BufType The type of the buffer being used for data.
 * @param Structure The structure type being addressed.
 * @param CPType the coding profile type.
 * @param IntType<FIELD_TYPE_OPTIONAL_VALUE> Type selector for correct overloading.
 * @param s A reference to the structure being interpreted.
 * @param buffer A reference to the buffer being read.
 * @param baseOffsetBits The offset through the buffer in bits.
 * @param codingProfile A reference to the coding profile being used.
 * @return Proxy object for accessing an addressable optional value.
 */
template<typename IType, IType i, typename BufType, typename Structure, typename CPType>
AddressableOptionalValue<
    typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType,
    BufType,
    CPType,
    IsDerivative<detail::BeginList, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType::DataType>::VALUE
> getRandomAccessorType(
    IntType<FIELD_TYPE_OPTIONAL_VALUE>,
    Structure &s,
    BufType &buffer,
    const int baseOffsetBits,
    CPType &codingProfile) {
    typedef AddressableOptionalValue<typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType, BufType, CPType, IsDerivative<detail::BeginList, typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType::DataType>::VALUE> ReturnType;
    
    return ReturnType(s.template get<i>()(), buffer, baseOffsetBits + s.template get<i>().offsetBits(), codingProfile);
}

}; // namespace detail

template<typename BufType, typename Structure, typename CPType>
template<typename Structure::IndexType i>
inline typename DerivedReturnType<
        BufType,
        Structure,
        i,
        CPType,
        typename detail::TypeOfField<
            typename detail::DataTypeOf<
                Structure, i
            >::Type::EncapsulatedType
        >::Type
    >::Type BitstreamRandomAccessorRef<BufType, Structure, CPType>::get() {

    typename detail::TypeOfField<
        typename detail::DataTypeOf<Structure, i>::Type::EncapsulatedType
    >::Type t;

    return detail::getRandomAccessorType<typename Structure::IndexType, i>(
        t, m_structure, m_buffer, m_baseOffsetBits, m_codingProfile);
}

} // namespace bitstream

#endif
