/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef PADDINGINFO_H
#define PADDINGINFO_H

/**
 * A structure to carry the padding size
 */
namespace abr {
/**
 * A structure to hold padding sizes at front and rear
 */
class Padding {
private:
    Primitive<porting::uint32_t, 0> front;
    Primitive<porting::uint32_t, 0> rear;
public:
    /**
     * Create a padding object with default value, 0, 0 on front and rear respectively
     */
    Padding() { }
    /**
     * Create a padding object with the given size
     * @param[in] _front size of front padding
     * @param[in] _rear size of rear padding
     */
    Padding(porting::uint32_t _front, porting::uint32_t _rear) : front(_front), rear(_rear) {
    }
    /**
     * Reset padding values
     */
    void reset() {
        setFront(0);
        setRear(0);
    }
    /**
     * Sets the size of front padding
     */
    void setFront(porting::uint32_t _front) {
        front = _front;
    }
    /**
     * Sets the size of front padding
     */
    void setRear(porting::uint32_t _rear) {
        rear = _rear;
    }
    /**
     * Returns the size of front padding
     */
    porting::uint32_t getFront() const {
        return front;
    }
    /**
     * Returns the size of rear padding
     */
    porting::uint32_t getRear() const {
        return rear;
    }
};
/**
 * An empty Padding object for default value for the const reference
 */
const Padding DummyPadding;

/**
 * A class to manage the possible residue after the decryption.
 * User needs to trim out the dummy data based on this value set.
 */
class PartialData {
    Primitive<bool, false> m_enabled;
    Primitive<bool, false> m_addExtraBlockForIV;
    Primitive<porting::uint32_t, 0> m_ivBlockSize;
    Padding m_padding;
public:
    /**
     * Create a PartialData
     */
    PartialData() { }
    /**
     * Set the parameters of the partial data. padding size at front and rear will be
     * automatically calculated based on the block size, offset and length.
     * @param[in] blockSize Size of the encryption block.
     * @param[in] range Size and Offset of the data block from the beginning.
     * @returns adjusted range
     */
    ByteRange set(porting::uint32_t blockSize, const ByteRange& range) {
        m_enabled = true;
        m_ivBlockSize = blockSize;
        m_padding.setFront(static_cast<porting::uint32_t>(range.getOffset() % blockSize));
        const porting::uint64_t marginAtBack = (range.getNextStart()) % blockSize;
        if(marginAtBack > 0) {
            m_padding.setRear(static_cast<porting::uint32_t>(blockSize - marginAtBack));
        }

        // Calculate size and start position of the request
        ByteRange paddedRange(m_padding.getFront() + range.getLength() + m_padding.getRear(), range.getOffset() - m_padding.getFront(), m_padding.getFront());
        // The padding will ensure that startPostion is a multiple of blockSize
        // If we are starting the download after the first block, we need to get an earlier block for IV
        // Otherwise we can use the IV from the playlist
        if(paddedRange.getOffset() == 0) {
            m_addExtraBlockForIV = false;
        } else {
            m_addExtraBlockForIV = true;
            // extend range
            paddedRange.setOffset(paddedRange.getOffset() - blockSize);
            paddedRange.setLength(paddedRange.getLength() + blockSize);
            // block added to start of range, increase padding
            m_padding.setFront(m_padding.getFront() + blockSize);
            paddedRange.setPadding(paddedRange.getPadding() + blockSize);
        }
        return paddedRange;
    }
    /**
     * Check if PartialData is configured by calling set() function.
     */
    bool isEnabled() const {
        return m_enabled;
    }
    /**
     * Check if PartialData is configured by calling set() function.
     */
    bool hasExtraBlockForIV() const {
        return m_enabled && m_addExtraBlockForIV;
    }
    /**
     * @returns the configured encryption block size
     */
    porting::uint32_t getBlockSize() const {
        return m_ivBlockSize;
    }
    /**
     * @returns the calculated Padding object
     */
    const Padding& getPadding() const {
        return m_padding;
    }
};

}

#endif
