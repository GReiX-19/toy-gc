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
            for (Object* obj : youngObjects) {
                delete obj;
            }
            for (Object* obj : oldObjects) {
                delete obj;
            }
        }

        template<typename T, typename... Args>
        T* allocate(Args&&... _args) {
            static_assert(std::is_base_of_v<Object, T>,
                "Heap::allocate<T> requires T to derive from Object");
            T* obj = new T(std::forward<Args>(_args)...);
            youngObjects.push_back(obj);
            stats.totalObjectsAllocated++;
            return obj;
        }

        void addRoot(Object* _obj) {
            roots.push_back(_obj);
        }

        void removeRoot(Object* _obj) {
            roots.erase(std::remove(roots.begin(), roots.end(), _obj), roots.end());
        }

        std::size_t objectCount() const { return youngObjects.size() + oldObjects.size(); }
        std::size_t rootCount() const { return roots.size(); }

        void mark() {

        }

        void sweep() {

        }

        void minorCollect() {

        }

        void fullCollect() {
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

            auto sweepVector = [this](std::vector<Object*>& _vec) {
                std::size_t before = _vec.size();
                _vec.erase(
                    std::remove_if(_vec.begin(), _vec.end(), [](Object* _obj) {
                        if (!_obj->marked) {
                            delete _obj;
                            return true;
                        }
                        _obj->marked = false;
                        return false;
                        }),
                    _vec.end());

                return before - _vec.size();
                };

            std::size_t freed = sweepVector(youngObjects) + sweepVector(oldObjects);
            stats.objectsFreedLastCollection = freed;
            stats.totalObjectsFreed += freed;

            stats.collectionsRun++;
        }

        const HeapStats& getStats() const {
            return stats;
        }

    private:
        std::vector<Object*> youngObjects;
        std::vector<Object*> oldObjects;
        std::vector<Object*> roots;
        HeapStats stats;

        static constexpr int32_t PROMOTIO_THRESHOLD = 3;
    };

}