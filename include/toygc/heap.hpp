#pragma once

#include "object.hpp"
#include "visitor.hpp"

#include <vector>
#include <algorithm>
#include <cstddef>

namespace toygc {

    class Heap {
    public:
        Heap() = default;
        Heap(const Heap&) = delete;
        Heap& operator=(const Heap&) = delete;

        ~Heap() {
            for (Object* obj : objects) {
                delete obj;
            }
        }

        template<typename T, typename... Args>
        T* allocate(Args&&... _args) {
            static_assert(std::is_base_of_v<Object, T>,
                "Heap::allocate<T> requires T to derive from Object");
            T* obj = new T(std::forward<Args>(_args)...);
            objects.push_back(obj);
            return obj;
        }

        void addRoot(Object* _obj) {
            roots.push_back(_obj);
        }

        void removeRoot(Object* _obj) {
            roots.erase(std::remove(roots.begin(), roots.end(), _obj), roots.end());
        }

        std::size_t objectCount() const { return objects.size(); }
        std::size_t rootCount() const { return roots.size(); }

    private:
        std::vector<Object*> objects;
        std::vector<Object*> roots;

    }

}