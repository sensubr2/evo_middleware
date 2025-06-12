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
 * $Id$
 */
#ifndef VALUEHISTORY_H
#define VALUEHISTORY_H

#include "CompilerAssertion.h"
#include "PortableObjects.h"

namespace abr {

/**
 * Maintains a history list of values for a given number of values.
 * @param ValueType The type of the value held.
 * @param maxValues The maximum number of history entries to hold before binning one.
 * @param minValues The minimum number of history entries to hold.
 */
template<typename ValueType, size_t maxValues, size_t minValues = 0>
class ValueHistory :
    // maxValues must be >= minValues, else the caller is an idiot.
    CompilerAssertion<(maxValues >= minValues),
    // Similarly a history of 0 is not useful to anyone.
    CompilerAssertion<(maxValues > 0)> > {

  /// I have only one friend :(
  friend class ValueHistoryTest;
public:
  /**
   * Default constructor.
   * Use only where minValues == 0.
   */
  ValueHistory();

  /**
   * Default constructor, sets a history of minValues containing defaultValue.
   * Use only where minValues != 0.
   * @param defaultValue The default value to populate the history with.
   */
  explicit ValueHistory(const ValueType &defaultValue);

  /**
   * Add a new value to the history.
   * @param v The value to add.
   * @return true if history contains maxValues entries.
   */
  bool add(const ValueType &v);

  /**
   * @param noSamplesValue The value to return if there are no samples.
   * @return The most recent value added to the history.
   */
  const ValueType &mostRecent(const ValueType &noSamplesValue = 0) const;
  
  /**
   * Clear the history values back to default constructed state.
   * @param defaultValue The default value of history entries when using minValues > 0.
   */
  void clear(const ValueType defaultValue = 0);

  /**
   * Indicates whether the history is empty.
   * In the case that minValues is non-zero, this always returns false.
   */
  bool empty() const;

  /**
   * Return the average of all values.
   * @param noSamplesValue The value to return if there are no samples.
   * @return The average of the history values, or 0 if the history is empty.
   */
  ValueType getAverage(const ValueType &noSamplesValue = 0) const;

private:
  /// The container type.
  typedef porting::list<ValueType> ValueContainer;
  /// Storage for the value history.
  ValueContainer m_values;
};

} // namespace abr

#include "ValueHistoryInline.h"

#endif


