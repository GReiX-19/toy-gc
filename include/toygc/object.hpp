#pragma once

#include "visitor.hpp"
#include <cstdint>

namespace toygc {

    class Heap;

    template<typename T>
    class Ref;

    class Object {
    public:
        virtual ~Object() = default;

        virtual void trace(Visitor& _visitor) const = 0;

        bool isObjectOld() const { return isOld; };

        bool marked = false;

    private:
        friend class Heap;
        template<typename T> friend class Ref;
        bool isOld = false;
        int32_t survivedCollections = 0;
        Heap* heap = nullptr;

    };

}