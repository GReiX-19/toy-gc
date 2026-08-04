#pragma once

#include "object.hpp"
#include "visitor.hpp"
#include "markVisitor.hpp"

#include <vector>
#include <unordered_set>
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
            obj->heap = this;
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
        std::size_t youngCount() const { return youngObjects.size(); }
        std::size_t oldCount() const { return oldObjects.size(); }
        std::size_t rootCount() const { return roots.size(); }

        void minorCollect() {
            std::vector<Object*> worklist;
            MarkVisitor visitor(worklist, true);

            for (Object* root : roots) {
                if (root != nullptr and !root->isOld and !root->marked) {
                    root->marked = true;
                    worklist.push_back(root);
                }
            }

            for (Object* rememberedOwner : rememberedSet) {
                rememberedOwner->trace(visitor);
            }

            while (!worklist.empty()) {
                Object* obj = worklist.back();
                worklist.pop_back();
                obj->trace(visitor);
            }

            std::size_t before = youngObjects.size();
            std::size_t survivors = 0;
            std::vector<Object*> stillYoung;
            stillYoung.reserve(youngObjects.size());

            for (Object* obj : youngObjects) {
                if (!obj->marked) {
                    delete obj;
                    continue;
                }
                survivors++;
                obj->marked = false;
                obj->survivedCollections++;

                if (obj->survivedCollections >= PROMOTION_THRESHOLD) {
                    obj->isOld = true;
                    oldObjects.push_back(obj);
                }
                else {
                    stillYoung.push_back(obj);
                }
            }

            youngObjects = std::move(stillYoung);

            stats.objectsFreedLastCollection = before - survivors;
            stats.totalObjectsFreed += before - survivors;
            stats.collectionsRun++;

            rememberedSet.clear();
        }

        void fullCollect() {
            std::vector<Object*> worklist;
            MarkVisitor visitor(worklist, false);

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

        void recordWrite(Object* _owner) {
            rememberedSet.insert(_owner);
        }

        const HeapStats& getStats() const {
            return stats;
        }

        bool isObjectOld(Object* _obj) const {
            return _obj->isOld;
        }

    private:
        std::vector<Object*> youngObjects;
        std::vector<Object*> oldObjects;
        std::vector<Object*> roots;
        std::unordered_set<Object*> rememberedSet;
        HeapStats stats;

        static constexpr int32_t PROMOTION_THRESHOLD = 3;
    };

}