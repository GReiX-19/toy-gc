#pragma once

#include "visitor.hpp"
#include "object.hpp"
#include <vector>

namespace toygc {

    class MarkVisitor : public Visitor {
    public:
        explicit MarkVisitor(std::vector<Object*>& _worklist) :
            m_worklist(_worklist) {
        }

        void visit(Object* _child) override {
            if (_child != nullptr and !_child->marked) {
                _child->marked = true;
                m_worklist.push_back(_child);
            }
        }

    private:
        std::vector<Object*>& m_worklist;

    };

}