#pragma once

#include "object.hpp"
#include <type_traits>

namespace toygc {

    class Heap;

    template<typename T>
    class Ref {
    public:
        Ref() = default;
        explicit Ref(Object* _owner) : m_owner(_owner) {};
        Ref(Object* _owner, T* _p) : m_ptr(_p), m_owner(_owner) {}

        T* operator->() const { return m_ptr; };
        T& operator*() const { return *m_ptr; };
        T* get() const { return m_ptr; };

        explicit operator bool() const { return m_ptr != nullptr; }

        Object* asObject() const { return static_cast<Object*>(m_ptr); }

        Ref& operator=(T* _p) {
            m_ptr = _p;

            if (m_owner != nullptr and m_owner->isOld and _p != nullptr and !_p->isOld) {
                m_owner->heap->recordWrite(m_owner);
            }

            return *this;
        }

        bool operator==(const Ref& _other) const { return m_ptr == _other.m_ptr; }
        bool operator!=(const Ref& _other) const { return m_ptr != _other.m_ptr; }
    private:
        static_assert(std::is_base_of_v<Object, T>, "Ref<T> requires T to derive from Object");

        T* m_ptr = nullptr;
        Object* m_owner = nullptr;
    };

}