#include "BaseStructorCounterStats.h"

namespace abr {

namespace porting {

namespace test {

BaseStructorCounterStats::BaseStructorCounterStats() :
	m_defaultConstructCount(0),
	m_valueConstructCount(0),
	m_copyConstructCount(0),
	m_destructCount(0),
	m_assignCount(0) {
}

} // namespace test

} // namespace porting

} // namespace abr
