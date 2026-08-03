#pragma once

#include "../object.hpp"
#include "../ref.hpp"
#include "../visitor.hpp"
#include <vector>
#include <cstddef>

namespace toygc {

	class Array : public Object {
	public:
		Array() = default;
		Array(size_t _initialSize) {
			m_elements.reserve(_initialSize);
		}

		std::size_t size() const {
			return m_elements.size();
		}

		void push(Object* _obj) {
			m_elements.push_back(Ref<Object>(this, _obj));
		}

		Ref<Object>& at(std::size_t _idx) {
			return m_elements.at(_idx);
		}

		const Ref<Object>& at(std::size_t _idx) const {
			return m_elements.at(_idx);
		}

		void trace(Visitor& _visitor) const override {
			for (const auto& ref : m_elements) {
				if (ref)
					_visitor.visit(ref.asObject());
			}
		}
	private:
		std::vector<Ref<Object>> m_elements;

	};

}