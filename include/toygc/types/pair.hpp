#pragma once

#include "../object.hpp"
#include "../ref.hpp"
#include "../visitor.hpp"

namespace toygc {

    class Pair : public Object {
    public:
        Pair() : first(this), second(this) {}
        Pair(Object* _first, Object* _second) : first(this, _first), second(this, _second) {}

        void trace(Visitor& _visitor) const override {
            if (first)
                _visitor.visit(first.asObject());
            if (second)
                _visitor.visit(second.asObject());
        }

        Ref<Object> first;
        Ref<Object> second;
    };

}