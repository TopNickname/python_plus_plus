#pragma once
#include "deque.h"
#include <stdexcept>

namespace std_plus {

	template<typename T>
	class Stack {
	private:
		Deque<T> data_;

		template<typename U>
		friend std::ostream& operator<<(std::ostream& os, const Stack<U>& s);

	public:
		Stack() = default;

		bool empty() const noexcept { return data_.empty(); }
		size_t size() const noexcept { return data_.size(); }

		T& top() {
			if (data_.empty()) throw std::out_of_range("Stack: empty");
			return data_[data_.size() - 1];
		}
		const T& top() const {
			if (data_.empty()) throw std::out_of_range("Stack: empty");
			return data_[data_.size() - 1];
		}

		void push(const T& el) { data_.push_back(el); }
		void pop() { data_.pop_back(); }
		void swap(Stack& v) noexcept { data_.swap(v.data_); }

		bool operator==(const Stack<T>& v) const { return data_ == v.data_; }
		bool operator!=(const Stack<T>& v) const { return data_ != v.data_; }
		bool operator<(const Stack<T>& v) const { return data_ < v.data_; }
		bool operator>(const Stack<T>& v) const { return data_ > v.data_; }
		bool operator<=(const Stack<T>& v) const { return data_ <= v.data_; }
		bool operator>=(const Stack<T>& v) const { return data_ >= v.data_; }
	};

	template<typename T>
	inline std::ostream& operator<<(std::ostream& os, const Stack<T>& s) {
		os << s.data_;
		return os;
	}

}
