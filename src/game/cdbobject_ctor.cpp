// A fragment of cdbobject.cpp (0x8007164c): CCDBObject::DisablePassThru (a
// static member storing the file-local pass-through flag) and the
// CCDBObject constructors: the copy constructor (the database pointer and
// two vectors, copied as doubleword pairs) and the constructor from a CDB
// (the database pointer). The file name is this project's; the original
// record is cdbobject.cpp. IVolume, CCDBObject and CDB are named by the
// mangled symbols; the class is the shared CCDBObject.h (its two CVector3
// members copied as the union's doubleword pairs). The flag is file-local in
// the original; this fragment declares it non-static so it links to the
// original object. IVolume's destructor is inline (weak in the original), so
// the compiler's copy of it is a weak duplicate, linked to the original copy.
class CCollision;
class CDB;

#include "game/CVector3.h"
#include "game/CCDBObject.h"


extern bool g_bDisablePassThru;



void CCDBObject::DisablePassThru(bool disable) {
    g_bDisablePassThru = disable;
}

CCDBObject::CCDBObject(const CCDBObject& other) : m_db(other.m_db), m_min(other.m_min), m_max(other.m_max) {
}

CCDBObject::CCDBObject(CDB* db) : m_db(db) {
}
