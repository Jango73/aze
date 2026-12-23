// Application
#include "CGitRef.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitRef::CGitRef()
    : m_bSymbolic(false)
{
}

//-------------------------------------------------------------------------------------------------

CGitRef::CGitRef(const QString& sName, const QString& sId, bool bSymbolic)
    : m_sName(sName)
    , m_sId(sId)
    , m_bSymbolic(bSymbolic)
{
}

//-------------------------------------------------------------------------------------------------

}
