// A fragment of scene.cpp (0x800d8588): dwi::vector<CCollision>::end returns an iterator past the last element.
// The dwi containers and CCollision are named by the mangled symbols; the
// vector's members (size, capacity, data) and the iterator's pointer are
// inferred, and CCollision is a 32-byte view (the stride the code shows).
// The function is a weak template member emitted in this file, defined
// __declspec(weak) and instantiated explicitly. The rest of the file is not
// part of this unit.
#include "game/CCollision.h"


namespace dwi {
template <class T>
class vec_iter {
public:
    vec_iter(T* p) : m_p(p) {}
    ~vec_iter();

    T* m_p;
};

template <class T>
class vector {
public:
    vec_iter<T> end();
    vec_iter<T> begin();

    int m_size;
    int m_capacity;
    T* m_data;
};

template <class T> __declspec(weak) vec_iter<T> vector<T>::end() {
    return vec_iter<T>(m_data + m_size);
}
}

template class dwi::vector<CCollision>;
