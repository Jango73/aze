
// Application
#include "CGitTreeEntry.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitTreeEntry::CGitTreeEntry(const QString& sMode, const QString& sName, const QString& sId)
    : m_sMode(sMode.rightJustified(6, QLatin1Char('0')))
    , m_sName(sName)
    , m_sId(sId)
{
}

//-------------------------------------------------------------------------------------------------

}
