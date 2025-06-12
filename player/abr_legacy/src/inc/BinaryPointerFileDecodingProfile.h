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
#ifndef BINARYPOINTERFILEDECODINGPROFILE_H
#define BINARYPOINTERFILEDECODINGPROFILE_H

#include "BitstreamStructuresDetail.h"
#include "BpfStructures.h"

namespace legacy_abr {

struct BinaryPointerFileDecodingProfile {

  template<typename EVType, typename Parser, typename S>
  bool preDecode(const EVType, Parser &, S &) {
    return true;
  } 

  template<typename EVType, typename Parser, typename S>
  bool postDecode(const EVType evType, Parser &parser, S &s) {
    return true;
  } 

  template<typename Parser>
  bool postDecode(const IntType<global_metadata::SUB_CHANNEL_LOOP_LENGTH>, Parser  &parser, global_metadata::Type &s) {
      enum { maxSubchannelLengthBytes = 1024 };

      const bool ok = s.get<global_metadata::SUB_CHANNEL_LOOP_LENGTH>()().m_value <= maxSubchannelLengthBytes;

      if (!ok) {
          LOG_WARNING(
              "Failed decoding of global_metadata::SUB_CHANNEL_LOOP_LENGTH because size of " +
              porting::lexical_cast<porting::string>(s.get<global_metadata::SUB_CHANNEL_LOOP_LENGTH>()().m_value) +
              " bytes exceeds limit of " +
              porting::lexical_cast<porting::string>(static_cast<int>(maxSubchannelLengthBytes)) +
              " bytes.");
          s.get<global_metadata::SUB_CHANNEL_DATA>()().clear();
      } else if (s.get<global_metadata::SUB_CHANNEL_LOOP_LENGTH>()().m_value == 0) {
          s.get<global_metadata::SUB_CHANNEL_DATA>()().clear();
      } else {
          // Make the first sub channel data available for decode.
          s.get<global_metadata::SUB_CHANNEL_DATA>()().resize(1);
      }
      return ok;
  }

  template<typename EVType, typename Parser, typename S>
  bool postVectorEntryDecode(const EVType evType, Parser &parser, S &s) {
      return true;
  }

  template<typename Parser>
  bool postVectorEntryDecode(const IntType<global_metadata::SUB_CHANNEL_DATA>, Parser &parser, global_metadata::Type &s) {
      size_t totalSizeBits = 0;

      for (typename bitstream::detail::DataTypeOf<global_metadata::Type, global_metadata::SUB_CHANNEL_DATA>::Type::EncapsulatedType::const_iterator i = s.get<global_metadata::SUB_CHANNEL_DATA>()().begin(); i != s.get<global_metadata::SUB_CHANNEL_DATA>()().end(); ++i) {
          totalSizeBits += i->totalSizeBits();
      }

      size_t subChannelLoopLengthValue = s.get<global_metadata::SUB_CHANNEL_LOOP_LENGTH>()().m_value;

      bool parseOk = true;

      if (totalSizeBits < subChannelLoopLengthValue * BITS_IN_BYTE) {
          // Increase the vector size by 1.
          s.get<global_metadata::SUB_CHANNEL_DATA>()().resize(s.get<global_metadata::SUB_CHANNEL_DATA>()().size() + 1);
      } else if (totalSizeBits > subChannelLoopLengthValue * BITS_IN_BYTE) {
          parseOk = false;
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }

      return parseOk;
  }

  template<typename Parser>
  bool postDecode(const IntType<global_metadata::sub_channel_data::SUB_CHANNEL_ENTRY_LENGTH>, Parser &parser, global_metadata::sub_channel_data::Type &s) {
      m_subChannelEntryLengthStartBit = parser.getCurrentOffset();
      return true;
  }

  template<typename Parser>
  bool postDecode(const IntType<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_LENGTH>, Parser &parser, global_metadata::sub_channel_data::Type &s) {
      enum { maxSubChannelLocation = 4096 };
      const size_t subChannelLocationLength = s.get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_LENGTH>()().m_value;

      bool decodeOk = (subChannelLocationLength <= maxSubChannelLocation);

      if (decodeOk) {
        s.get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()().resize(subChannelLocationLength);
      }

      return decodeOk;
  }

  template<typename Parser>
  bool postDecode(const IntType<global_metadata::sub_channel_data::VERTICAL_RESOLUTION>, Parser &parser, global_metadata::sub_channel_data::Type &s) {
      const int currentOffsetBits = parser.getCurrentOffset();
      const int entryLength = s.get<global_metadata::sub_channel_data::SUB_CHANNEL_ENTRY_LENGTH>()().m_value;

      bool ok = true;

      // Check if we consumed too much data.
      if (m_subChannelEntryLengthStartBit + entryLength * BITS_IN_BYTE < currentOffsetBits) {
        ok = false;
      // Check if we need to discard some data.
      } else if (m_subChannelEntryLengthStartBit + entryLength > currentOffsetBits) {
        parser.discard(m_subChannelEntryLengthStartBit + entryLength - currentOffsetBits);
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }

      return ok;
  }

  template<typename Parser>
  bool postDecode(const IntType<binary_pointer_file::INDEX_LENGTH>, Parser &parser, binary_pointer_file::Type &s) {
      const int maxIndexLength = 1024 * 1024;
      const int indexLength = s.get<binary_pointer_file::INDEX_LENGTH>()().m_value;

      bool ok = indexLength <= maxIndexLength;

      if (indexLength == 0) {
          // Work-around for headend bug.
          ok = false;
      } else if (ok) {
          s.get<binary_pointer_file::CHUNK_METADATA>()().resize(1);
          m_chunkMetadataStartBit = parser.getCurrentOffset();
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }

      return ok;
  }

  template<typename Parser>
  bool postVectorEntryDecode(const IntType<binary_pointer_file::CHUNK_METADATA>, Parser &parser, binary_pointer_file::Type &s) {
      const int indexLength = s.get<binary_pointer_file::INDEX_LENGTH>()().m_value;
      
      const int currentOffset = parser.getCurrentOffset();

      bool ok = true;

      if (currentOffset < m_chunkMetadataStartBit + indexLength * BITS_IN_BYTE) {
          s.get<binary_pointer_file::CHUNK_METADATA>()().resize(s.get<binary_pointer_file::CHUNK_METADATA>()().size() + 1);
      } else if (currentOffset > m_chunkMetadataStartBit + indexLength * BITS_IN_BYTE) {
          ok = false;
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }

      return ok;
  }

  template<typename Parser>
  bool preDecode(const IntType<chunk_metadata::ENTRY_FLAGS>, Parser &parser, chunk_metadata::Type &s) {
      // Initially add one entry.
      s.get<chunk_metadata::ENTRY_FLAGS>()().resize(1);
      return true;
  }

  template<typename Parser>
  bool postVectorEntryDecode(const IntType<chunk_metadata::ENTRY_FLAGS>, Parser &parser, chunk_metadata::Type &s) {
      if (s.get<chunk_metadata::ENTRY_FLAGS>()().back().get<chunk_metadata::entry_flags::MORE_BYTES>()().m_value) {
          s.get<chunk_metadata::ENTRY_FLAGS>()().resize(s.get<chunk_metadata::ENTRY_FLAGS>()().size() + 1);
      }
      return true;
  }

  template<typename Parser>
  bool preDecode(const IntType<chunk_metadata::PSI_DATA>, Parser &parser, chunk_metadata::Type &s) {
      m_chunkMetadataEntryDataLengthStartBit = parser.getCurrentOffset();

      if (s.get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PSI>()().m_value) {
          s.get<chunk_metadata::PSI_DATA>()().set();
      } else {
          s.get<chunk_metadata::PSI_DATA>()().clear();
      }
      return true;
  }

  template<typename Parser>
  bool postDecode(const IntType<chunk_metadata::psi_data::DATA_LENGTH>, Parser &parser, chunk_metadata::psi_data::Type &s) {
      s.get<chunk_metadata::psi_data::SECTION_DATA>()().resize(s.get<chunk_metadata::psi_data::DATA_LENGTH>()().m_value);
      return true;
  }

  template<typename Parser>
  bool preDecode(const IntType<chunk_metadata::DISCONTINUITY_DATA>, Parser &parser, chunk_metadata::Type &s) {
      if (s.get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::DISCONTINUITY>()().m_value) {
          s.get<chunk_metadata::DISCONTINUITY_DATA>()().set();
      } else {
          s.get<chunk_metadata::DISCONTINUITY_DATA>()().clear();
      }
      return true;
  }

  template<typename Parser>
  bool preDecode(const IntType<chunk_metadata::PTS_DATA>, Parser &parser, chunk_metadata::Type &s) {
      if (s.get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PTS>()().m_value) {
          s.get<chunk_metadata::PTS_DATA>()().set();
      } else {
          s.get<chunk_metadata::PTS_DATA>()().clear();
      }
      return true;
  }

  template<typename Parser>
  bool preDecode(const IntType<chunk_metadata::XECM_DATA>, Parser &parser, chunk_metadata::Type &s) {
      if (s.get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::XECM>()().m_value) {
          s.get<chunk_metadata::XECM_DATA>()().set();
      } else {
          s.get<chunk_metadata::XECM_DATA>()().clear();
      }
      return true;
  }

  template<typename Parser>
  bool postDecode(const IntType<chunk_metadata::XECM_DATA>, Parser &parser, chunk_metadata::Type &s) {
      const int currentOffset = parser.getCurrentOffset();
      const int entryDataLength = s.get<chunk_metadata::ENTRY_DATA_LENGTH>()().m_value;

      bool ok = true;

      if (currentOffset > m_chunkMetadataEntryDataLengthStartBit + entryDataLength * BITS_IN_BYTE) {
          // Overrun.
          ok = false;
      } else if (currentOffset < m_chunkMetadataEntryDataLengthStartBit + entryDataLength * BITS_IN_BYTE) {
          // Underrun.
          parser.discard(m_chunkMetadataEntryDataLengthStartBit + entryDataLength * BITS_IN_BYTE - currentOffset);
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }
      return ok;
  }

  template<typename Parser>
  bool postDecode(const IntType<chunk_metadata::xecm_data::DATA_LENGTH>, Parser &parser, chunk_metadata::xecm_data::Type &s) {
      if (s.get<chunk_metadata::xecm_data::DATA_LENGTH>()().m_value == 0) {
          s.get<chunk_metadata::xecm_data::XECM_DATA_ENTRIES>()().clear();
      } else {
          s.get<chunk_metadata::xecm_data::XECM_DATA_ENTRIES>()().resize(1);
      }
      m_xecmDataEntriesStartBit = parser.getCurrentOffset();
      return true;
  }

  template<typename Parser>
  bool postVectorEntryDecode(const IntType<chunk_metadata::xecm_data::XECM_DATA_ENTRIES>, Parser &parser, chunk_metadata::xecm_data::Type &s) {
      const int currentOffset = parser.getCurrentOffset();
      const int dataLength = s.get<chunk_metadata::xecm_data::DATA_LENGTH>()().m_value;

      bool ok = true;

      if (m_xecmDataEntriesStartBit + dataLength * BITS_IN_BYTE < currentOffset) {
          s.get<chunk_metadata::xecm_data::XECM_DATA_ENTRIES>()().resize(s.get<chunk_metadata::xecm_data::XECM_DATA_ENTRIES>()().size() + 1);
      } else if (m_xecmDataEntriesStartBit + dataLength * BITS_IN_BYTE > currentOffset) {
          ok = false;
      } else {
          // MISRA requirement to terminate if-else-if with an unconditional else
      }
      
      return ok;
  }

private:
    Primitive<int> m_subChannelEntryLengthStartBit;
    Primitive<int> m_chunkMetadataStartBit;
    Primitive<int> m_chunkMetadataEntryDataLengthStartBit;
    Primitive<int> m_xecmDataEntriesStartBit;
};

} // namespace legacy_abr

#endif

