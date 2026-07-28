#pragma once

#include "visitor.hpp"

namespace toygc {

    class Heap;

    class Object {
    public:
        virtual ~Object() = default;

        virtual void trace(Visitor& _visitor) = 0;

        bool marked = false;

    private:
        friend class Heap;

    };

}