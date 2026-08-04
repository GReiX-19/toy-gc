#pragma once

#include "visitor.hpp"
#include "object.hpp"
#include <vector>

namespace toygc {

    class MarkVisitor : public Visitor {
    public:
        explicit MarkVisitor(std::vector<Object*>& _worklist, bool _minorMode) :
            m_worklist(_worklist), m_minorMode(_minorMode) {
        }

        void visit(Object* _child) override {
            if (_child == nullptr)
                return;

            if (m_minorMode and _child->isObjectOld()) {
                return;
            }

            if (!_child->marked) {
                _child->marked = true;
                m_worklist.push_back(_child);
            }
        }

    private:
        std::vector<Object*>& m_worklist;
        bool m_minorMode;

    };

}