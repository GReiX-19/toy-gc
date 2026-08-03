#pragma once

#include "object.hpp"
#include "visitor.hpp"
#include "markVisitor.hpp"

#include <vector>
#include <algorithm>
#include <cstddef>

namespace toygc {

    struct HeapStats {
        std::size_t collectionsRun = 0;
        std::size_t objectsFreedLastCollection = 0;
        std::size_t totalObjectsFreed = 0;
        std::size_t totalObjectsAllocated = 0;
    };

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
            stats.totalObjectsAllocated++;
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

        void mark() {
            std::vector<Object*> worklist;
            MarkVisitor visitor(worklist);

            for (Object* root : roots) {
                if (root != nullptr and !root->marked) {
                    root->marked = true;
                    worklist.push_back(root);
                }
            }

            while (!worklist.empty()) {
                Object* obj = worklist.back();
                worklist.pop_back();
                obj->trace(visitor);
            }
        }

        void sweep() {
            std::size_t before = objects.size();

            objects.erase(
                std::remove_if(objects.begin(), objects.end(), [](Object* _obj) {
                    if (!_obj->marked) {
                        delete _obj;
                        return true;
                    }
                    _obj->marked = false;
                    return false;
                    }),
                objects.end());

            std::size_t freed = before - objects.size();
            stats.objectsFreedLastCollection = freed;
            stats.totalObjectsFreed += freed;
        }

        void collect() {
            mark();
            sweep();
            stats.collectionsRun++;
        }

        const HeapStats& getStats() const {
            return stats;
        }

    private:
        std::vector<Object*> objects;
        std::vector<Object*> roots;
        HeapStats stats;

    };

}