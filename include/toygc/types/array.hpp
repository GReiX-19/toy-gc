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
		explicit Array(std::size_t _size) : m_elements(_size) {}

		std::size_t size() const {
			return m_elements.size();
		}

		void push(Ref<Object> _obj) {
			m_elements.push_back(_obj);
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