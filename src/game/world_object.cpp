// world_object.cpp (0x800b64c4..0x800b8418): CWorldObject, the scene node that owns the world's
// compartments and streams them in. The identity and scene-node queries (AsWorldObject as weak
// in-class copies), DrawShadows/Draw over the compartment list, BeginUpdate (services the data
// streamer while requests are pending, then stores the world volume's extents in the sweep-extent
// records ISceneNode's words +0x0c..+0x18 point at), HandleBulletCollision (texture swap on the
// hit compartment, impact frame, particles, decal, sound and AI noise, pass-through),
// ServiceDataStreamer (the compartment load state machine: buffer, CPT and CDB reads in chunks
// of 524288 bytes per unit of time, then the compartment pushed and added to the world volume),
// HandleExplosion, GetCompartment, Acquire, the destructor and the constructor, the weak
// dwi::list<CWorldObject::SRequest>/dwi::list<CCompartment> reserve and destructors,
// dwi::list_node<CCompartment>'s and dwi::CMemFactory's weak destructors, the two big-file
// filename hooks and the static initialiser of the filename tables (with CFilenameTable's weak
// destructor). Merged from the fragments world_object_draw, world_object_explosion,
// world_object_dtor, world_object_request_reserve, world_object_list_reserve,
// world_object_list, world_object_node_dtor and world_object; it defines __vt__12CWorldObject,
// the file's RTTI records and the class's statics.
//
// Names from the mangled symbols and the vtables (__vt__12CWorldObject, __vt__12CCompartment).
// Inferred: CWorldObject's members past ISceneNode (the memory factory +0x24, the compartment
// list +0x40, the request list +0xc8, the world volume +0x110, the draw flag +0x160, the load
// progress +0x168 and pending count +0x16c), SRequest's fields, the dwi::list/CMemFactory
// layouts and inline members, and the contact, surface, particle-system and bullet views.
// CCompartment is a 104-byte ISceneNode view; GetLocalBoundingVolume(0) gives its CDB object.
//
// The file compiles with RTTI on and deferred inlining, so the definitions below are written
// last to first (the compiler emits them in reverse; the original numbers the destructor-chain
// records and RTTI records before every function's extab label). Every list member is defined
// in the class, so the weak reserve and destructor copies come out right after the constructor,
// their first user. The dwi::list template is the shared game/DwiContainers.h (its range
// constructor passes the sentinel computed from 'this' (+16) to link_range, which takes the tail
// from the sentinel; clear() destroys each node with the node's destructor, here
// a direct ~CCompartment call). SRequest keeps its reuse flag as a 4-byte array (Acquire builds
// the request on the stack and copies it word by word).
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/ISceneNode.h"

class CExplosion;
class CAIFilterObject;
class CCDBObject;
class CPTHeader;
class CDB;
class CTriangle;
class CPlane;
class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CVolFiber;
class CAnimatedVolume;
class CWorldVolume;

extern "C" void MEM_free(void*);
void* DWI_allocalign(const char*, int, int, int);
int GetCompartmentSizeFromIndex(int);
void GetCompartmentCDBNameFromIndex(int, char*, int);
void GetCompartmentCPTNameFromIndex(int, char*, int);
void GetCptFilenameFromBigFile(int, char*, int);
void GetCdbFilenameFromBigFile(int, char*, int);
void PlayBackgroundImpactSound(CBullet*, int);
void MakeNoise(void*, CAIFilterObject*, const CVector3&, int, float, bool, int);

extern "C" {
int FILESYS_opensync(const char*, int, int, int*);
int FILESYS_closesync(int, int);
int ASYNCFILE_cancel(int);
int ASYNCFILE_read(int, int, void*, int);
int ASYNCFILE_getstatus(int);
int ASYNCFILE_release(int, int*, int*);
}


/* inferred: a collision contact (normal, position, surface, object) */
#include "game/CDBFile.h"
#include "game/SClsnContact.h"


#include "game/CCollision.h"


#include "game/CSurfaceType.h"


#include "game/CParticleSystem.h"
#include "game/CBullet.h"
#include "game/CAIDoodad.h"
#include "game/CAIFilterObject.h"


#include "game/CBulletDecalManager.h"

#include "game/IVolume.h"


#include "game/CWorldVolume.h"


#include "game/CCompartment.h"
inline CCDBObject* CCompartment::GetCDBObject() { return (CCDBObject*)GetLocalBoundingVolume((EVolumeType)0); }


/* inferred: the size word of a loaded file header (+4) */
struct LoadedHeaderView {
    unsigned char unknown00[4];
    int size;
};

#include "game/DwiContainers.h"


#include "game/CWorldObject.h"

/* inferred: the request list's push (an insert before pos) */
inline void CWorldObject::PushRequest(const SRequest& request, RequestNode* pos) {
    RequestNode* node;
    RequestNode* prev = pos->m_prev;
    node = m_requests.m_free;
    m_requests.m_free = node->m_next;
    if (node) {
        node->m_prev = 0;
        node->m_next = 0;
        node->m_data = request;
    }
    m_requests.m_count++;
    prev->m_next = node;
    node->m_prev = prev;
    node->m_next = pos;
    pos->m_prev = node;
}

inline void CWorldObject::PushCompartment(CompartmentNode* pos, const CCompartment& value) {
    CompartmentNode* prev = pos->m_prev;
    CompartmentNode* node = m_compartments.m_free;
    m_compartments.m_free = node->m_next;
    CompartmentNode* added = new (node) CompartmentNode(0, 0, value);
    m_compartments.m_count++;
    prev->m_next = added;
    added->m_prev = prev;
    added->m_next = pos;
    pos->m_prev = added;
}

class CFilenameTable {
public:
    CFilenameTable() : m_count(0), m_names(0) {}
    ~CFilenameTable() { delete[] m_names; }

    int m_count;
    char* m_names;
};
// GetCptFilenameFromBigFile
void GetCptFilenameFromBigFile(int index, char* name, int size) {
    GetCompartmentCPTNameFromIndex(index, name, size);
}

// GetCdbFilenameFromBigFile
void GetCdbFilenameFromBigFile(int index, char* name, int size) {
    GetCompartmentCDBNameFromIndex(index, name, size);
}

// ctor
CWorldObject::CWorldObject() : m_volume(4) {
    m_drawEnabled = true;
    m_unknown164 = 0;
    m_compartments.reserve(4, "World Object Cache");
    m_requests.reserve(4, "World Object Requests");
    CCompartment::LoadShared();
    m_sCompartmentSize = (0x900000 - CCompartment::GetSharedSize()) / 4;
    int largest = 0;
    for (int i = 0;; i++) {
        int size = GetCompartmentSizeFromIndex(i);
        if (size > largest)
            largest = size;
        else if (size < 0)
            break;
    }
    if (largest < m_sCompartmentSize)
        m_sCompartmentSize = largest;
    m_sCompartmentSize += 128;
    m_factory.Init(DWI_allocalign(0, m_sCompartmentSize * 4, 16, 1024), m_sCompartmentSize, 4);
}

// dtor
CWorldObject::~CWorldObject() {
}

// Acquire
void CWorldObject::Acquire(const SAcquireSet& set, bool reset) {
    if (reset) {
        m_progress = 0.0f;
        m_pending = 0;
    }
    RequestNode* it = m_requests.m_head.m_next;
    RequestNode* node;
    RequestNode* end = &m_requests.m_head;
    while (it != end) {
        node = it;
        it = it->m_next;
        if (set.Lacks(node->m_data.m_index)) {
            ASYNCFILE_cancel(node->m_data.m_async);
            FILESYS_closesync(node->m_data.m_file, 100);
            char** buffer = (char**)node->m_data.m_buffer;
            if (buffer) {
                m_factory.m_used--;
                *buffer = (char*)m_factory.m_free;
                m_factory.m_free = (int)buffer;
            }
            RequestNode* next;
            RequestNode* prev;
            prev = node->m_prev;
            next = node->m_next;
            prev->m_next = next;
            next->m_prev = prev;
            node->m_prev = 0;
            node->m_next = m_requests.m_free;
            m_requests.m_free = node;
            m_requests.m_count--;
        }
    }
    CompartmentNode* cend = &m_compartments.m_head;
    for (CompartmentNode* c = m_compartments.m_head.m_next; c != cend; c = c->m_next) {
        bool lacks = true;
        const int* p = set.m_indices;
        for (int j = 0; j < 4 && lacks; p++, j++)
            lacks = *p != c->m_data.m_index;
        c->m_data.m_loaded = lacks;
    }
    for (int i = 0; i < 4; i++) {
        int index = set.m_indices[i];
        CCompartment* compartment;
        CompartmentNode* c2;
        for (c2 = m_compartments.m_head.m_next; c2 != cend; c2 = c2->m_next) {
            if (index == c2->m_data.m_index) {
                compartment = &c2->m_data;
                goto found;
            }
        }
        compartment = 0;
    found:
        if (compartment)
            continue;
        RequestNode* rn;
        bool requested = false;
        for (rn = m_requests.m_head.m_next; rn != end; rn = rn->m_next) {
            if (index == rn->m_data.m_index) {
                requested = true;
                break;
            }
        }
        if (requested)
            continue;
        SRequest request;
        request.m_state = 0;
        request.m_index = index;
        request.m_file = 0;
        request.m_async = 0;
        request.m_reuse[0] = 0;
        request.m_buffer = 0;
        request.m_cursor = 0;
        request.m_offset = 0;
        request.m_cpt = 0;
        request.m_cdb = 0;
        PushRequest(request, end);
        m_pending++;
    }
}
// GetCompartment
CCompartment* CWorldObject::GetCompartment(int index) {
    CompartmentNode* node = m_compartments.m_head.m_next;
    CompartmentNode* end = &m_compartments.m_head;
    for (; node != end; node = node->m_next) {
        if (index == node->m_data.m_index)
            return &node->m_data;
    }
    return 0;
}

// HandleExplosion
void CWorldObject::HandleExplosion(const CExplosion& explosion) {
    CompartmentNode* node = m_compartments.m_head.m_next;
    CompartmentNode* end = &m_compartments.m_head;
    for (; node != end; node = node->m_next)
        node->m_data.HandleExplosion(explosion);
}

// ServiceDataStreamer
void CWorldObject::ServiceDataStreamer(float dt) {
    RequestNode* request;
    CompartmentNode* node;
    CompartmentNode* end;
    int chunk;
    bool done;
    char cptName[128];
    char cdbName[128];

    if (dt < 1.0f)
        dt = 1.0f;
    end = &m_compartments.m_head;
    done = false;
    chunk = (int)(524288.0f * dt);
    while (!done && m_requests.m_count != 0) {
        request = m_requests.m_head.m_next;
        switch (request->m_data.m_state) {
        case 0:
            if (m_factory.m_used < m_factory.m_count) {
                char** buffer = (char**)m_factory.m_free;
                m_factory.m_free = (int)*buffer;
                m_factory.m_used++;
                request->m_data.m_buffer = (char*)buffer;
            } else {
                CompartmentNode* node;
                for (node = m_compartments.m_head.m_next; node != end; node = node->m_next) {
                    if (node->m_data.m_loaded)
                        break;
                }
                CCompartment* compartment = &node->m_data;
                request->m_data.m_buffer = compartment->m_buffer;
                request->m_data.m_reuse[0] = true;
                compartment->m_drawEnabled = false;
                CCDBObject* object = (CCDBObject*)compartment->GetLocalBoundingVolume((EVolumeType)0);
                m_volume.RemoveSubVolume(*object);
                done = true;
            }
            request->m_data.m_cursor = request->m_data.m_buffer;
            request->m_data.m_state = 1;
            break;
        case 1:
            if (request->m_data.m_reuse[0]) {
                for (node = m_compartments.m_head.m_next; node != end; node = node->m_next) {
                    if (node->m_data.m_buffer == request->m_data.m_buffer) {
                        CompartmentNode* next;
                        CompartmentNode* prev = node->m_prev;
                        next = node->m_next;
                        prev->m_next = next;
                        next->m_prev = prev;
                        node->~CompartmentNode();
                        node->m_prev = 0;
                        node->m_next = m_compartments.m_free;
                        m_compartments.m_free = node;
                        m_compartments.m_count--;
                        break;
                    }
                }
            }
            request->m_data.m_state = 2;
            break;
        case 2: {
            request->m_data.m_cursor = (char*)(((int)request->m_data.m_cursor + 127) & ~127);
            request->m_data.m_offset = 0;
            request->m_data.m_cpt = (CPTHeader*)request->m_data.m_cursor;
            request->m_data.m_state = 3;
            GetCptFilename(request->m_data.m_index, cptName, 128);
            FILESYS_opensync(cptName, 33, 100, &request->m_data.m_file);
            break;
        }
        case 3:
            request->m_data.m_async = ASYNCFILE_read(request->m_data.m_file, request->m_data.m_offset, request->m_data.m_cursor, chunk);
            request->m_data.m_state = 4;
            done = true;
            break;
        case 4:
            if (ASYNCFILE_getstatus(request->m_data.m_async) == 1) {
                int got = 0;
                ASYNCFILE_release(request->m_data.m_async, 0, &got);
                request->m_data.m_cursor += got;
                request->m_data.m_offset += got;
                m_progress += (float)got / (float)((LoadedHeaderView*)request->m_data.m_cpt)->size;
                if (request->m_data.m_cursor - (char*)request->m_data.m_cpt < ((LoadedHeaderView*)request->m_data.m_cpt)->size) {
                    request->m_data.m_state = 3;
                } else {
                    FILESYS_closesync(request->m_data.m_file, 100);
                    request->m_data.m_state = 5;
                }
            } else {
                done = true;
            }
            break;
        case 5: {
            request->m_data.m_cursor = (char*)(((int)request->m_data.m_cursor + 15) & ~15);
            request->m_data.m_offset = 0;
            request->m_data.m_cdb = (CDB*)request->m_data.m_cursor;
            request->m_data.m_state = 6;
            GetCdbFilename(request->m_data.m_index, cdbName, 128);
            FILESYS_opensync(cdbName, 33, 100, &request->m_data.m_file);
            break;
        }
        case 6:
            request->m_data.m_async = ASYNCFILE_read(request->m_data.m_file, request->m_data.m_offset, request->m_data.m_cursor, chunk);
            request->m_data.m_state = 7;
            done = true;
            break;
        case 7:
            if (ASYNCFILE_getstatus(request->m_data.m_async) == 1) {
                int got = 0;
                int status = 0;
                ASYNCFILE_release(request->m_data.m_async, &status, &got);
                request->m_data.m_cursor += got;
                request->m_data.m_offset += got;
                m_progress += (float)got / (float)((LoadedHeaderView*)request->m_data.m_cdb)->size;
                if (request->m_data.m_cursor - (char*)request->m_data.m_cdb < ((LoadedHeaderView*)request->m_data.m_cdb)->size) {
                    request->m_data.m_state = 6;
                } else {
                    FILESYS_closesync(request->m_data.m_file, 100);
                    request->m_data.m_state = 8;
                }
            } else {
                done = true;
            }
            break;
        case 8: {
            {
                CCompartment compartment;
                PushCompartment(end, compartment);
            }
            CCompartment* added = &m_compartments.m_head.m_prev->m_data;
            added->Init(request->m_data.m_index, request->m_data.m_buffer, request->m_data.m_cpt, request->m_data.m_cdb);
            CCDBObject* object = (CCDBObject*)added->GetLocalBoundingVolume((EVolumeType)0);
            m_volume.AddSubVolume(*object);
            done = true;
            RequestNode* next;
            RequestNode* prev;
            RequestNode* first = m_requests.m_head.m_next;
            prev = first->m_prev;
            next = first->m_next;
            prev->m_next = next;
            next->m_prev = prev;
            first->m_prev = 0;
            first->m_next = m_requests.m_free;
            m_requests.m_free = first;
            m_requests.m_count--;
            break;
        }
        }
    }
}

// HandleBulletCollision
void CWorldObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    SClsnContact* contact;
    CompartmentNode* node;
    CompartmentNode* end;
    bool enabled;
    const CDBTri* surface;
    enabled = true;
    contact = collision.m_contacts;
    surface = contact->m_tri;
    if (surface->m_info.m_word.m_index >= 0) {
        end = &m_compartments.m_head;
        for (node = m_compartments.m_head.m_next; node != end; node = node->m_next) {
            if (contact->m_object == node->m_data.GetCDBObject()) {
                enabled = !node->m_data.TextureSwapCollisionDisabled(surface->m_info.m_word.m_index);
                if (enabled)
                    node->m_data.TextureSwap(surface->m_info.m_word.m_index);
                break;
            }
        }
    }
    if (enabled) {
        CVector3 right;
        CVector3 front;
        CMatrix matrix;
        matrix.Ident();
        CVector3 velocity;
        bullet->GetForward(velocity);
        float d = contact->m_normal.Dot(velocity);
        CVector3 up(-2.0f * d * contact->m_normal.d.v[0], -2.0f * d * contact->m_normal.d.v[1], -2.0f * d * contact->m_normal.d.v[2]);
        up.d.v[0] += velocity.d.v[0];
        up.d.v[1] += velocity.d.v[1];
        up.d.v[2] += velocity.d.v[2];
        up.Normalize();
        bool decal = false;
        if (d > 0.0001f)
            decal = true;
        if ((float)__fabs(up.Dot(CVector3(1.0f, 0.0f, 0.0f))) <= 0.9999f) {
            front.Cross(up, CVector3(1.0f, 0.0f, 0.0f));
            front.Normalize();
            right.Cross(front, up);
        } else {
            right.Cross(up, CVector3(0.0f, 0.0f, 1.0f));
            right.Normalize();
            front.Cross(up, right);
        }
        matrix.SetRight(right);
        matrix.SetFront(front);
        matrix.SetUp(up);
        matrix.SetPos(contact->m_position);
        bool projectile = bullet->AsProjectile() != 0;
        if (surface->m_info.m_word.m_surface >= 0) {
            bool shootThru = CSurfaceType::IsShootThru(surface->m_info.m_word.m_surface);
            if (projectile || shootThru) {
                int crc = CSurfaceType::GetParticleCRC(surface->m_info.m_word.m_surface);
                if (crc) {
                    CParticleSystem* system = CParticleSystem::Create(crc);
                    if (system)
                        system->SetLocalToWorld(matrix);
                }
            }
            if (projectile) {
                if (CSurfaceType::GetDecalIndex(surface->m_info.m_word.m_surface) != -1)
                    g_BulletDecalManager.AddBulletDecal(collision, decal);
            }
            int sound = CSurfaceType::GetSoundIndex(surface->m_info.m_word.m_surface);
            if (sound) {
                PlayBackgroundImpactSound(bullet, sound);
                CAIFilterObject* filter = 0;
                if (bullet->GetFiredBy())
                    filter = bullet->GetFiredBy()->GetAIDoodad()->m_filter;
                MakeNoise(0, filter, contact->m_position, 52, 0.6f, false, 2);
            }
            if (shootThru)
                bullet->Penetrate(collision);
        } else {
            if (projectile) {
                CParticleSystem* system = CParticleSystem::Create(0xe9ac3f2e);
                if (system)
                    system->SetLocalToWorld(matrix);
            }
            PlayBackgroundImpactSound(bullet, 1);
            CAIFilterObject* filter = 0;
            if (bullet->GetFiredBy())
                filter = bullet->GetFiredBy()->GetAIDoodad()->m_filter;
            MakeNoise(0, filter, contact->m_position, 52, 0.6f, false, 2);
        }
    } else {
        bullet->Penetrate(collision);
    }
}

// BeginUpdate
void CWorldObject::BeginUpdate(float dt) {
    CVector3 low;
    CVector3 high;

    if (m_requests.m_count)
        ServiceDataStreamer(dt);
    m_volume.GetExtents(low, high);
    m_extentMinX->value = low.d.v[0];
    m_extentMinY->value = low.d.v[1];
    m_extentMaxX->value = high.d.v[0];
    m_extentMaxY->value = high.d.v[1];
}

// Draw
void CWorldObject::Draw(CDrawContext& context) {
    CompartmentNode* node = m_compartments.m_head.m_next;
    CompartmentNode* end = &m_compartments.m_head;
    for (; node != end; node = node->m_next) {
        if (node->m_data.IsDrawEnabled() && node->m_data.IsVisible(context))
            node->m_data.Draw(context);
    }
}

// DrawShadows
void CWorldObject::DrawShadows(CDrawContext& context) {
    CompartmentNode* node = m_compartments.m_head.m_next;
    CompartmentNode* end = &m_compartments.m_head;
    for (; node != end; node = node->m_next) {
        if (node->m_data.IsDrawEnabled() && node->m_data.IsVisible(context))
            node->m_data.DrawShadows(context);
    }
}

// GetLocalBoundingVolume
IVolume* CWorldObject::GetLocalBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_volume;
}

// GetWorldBoundingVolume
IVolume* CWorldObject::GetWorldBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_volume;
}

// IsVisible
bool CWorldObject::IsVisible(CDrawContext&) const {
    return true;
}

// IsDrawEnabled
bool CWorldObject::IsDrawEnabled() const {
    return m_drawEnabled;
}

// GetCollisionId
EClsnId CWorldObject::GetCollisionId() const {
    return (EClsnId)0;
}

// globals
int CWorldObject::m_sCompartmentSize;
void (*CWorldObject::GetCptFilename)(int, char*, int) = GetCptFilenameFromBigFile;
void (*CWorldObject::GetCdbFilename)(int, char*, int) = GetCdbFilenameFromBigFile;
CFilenameTable g_CptFnameTable;
CFilenameTable g_CdbFnameTable;

