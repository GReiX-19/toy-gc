#pragma once

namespace toygc {

    class Object;

    class Visitor {
    public:
        virtual ~Visitor() = default;

        virtual void visit(Object* _child) = 0;
    };

}