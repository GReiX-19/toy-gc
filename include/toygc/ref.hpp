#pragma once

#include "object.hpp"

#include <type_traits>

namespace toygc {

    template<typename T>
    class Ref {
        static_assert(std::is_base_of_v<Object, T>,
            "Ref<T> requires T to derive from Object");

        T* m_ptr = nullptr;
    public:
        Ref() = default;
        Ref(T* _p) : m_ptr(_p) {}
        Ref(std::nullptr_t) : m_ptr(nullptr) {}

        T* operator->() const { return ptr; };
        T& operator*() const { return *ptr; };
        T* get() const { return ptr; };

        explicit operator bool() const { return ptr != nullptr; }

        Object* asObject() const { return static_cast<Object*>(ptr); }

        Ref& operator=(T* _p) {
            ptr = _p;
            return *this;
        }

        bool operator==(const Ref& _other) const { return ptr == other.ptr; }
        bool operator!=(const Ref& _other) const { return ptr != other.ptr; }
    };

}