#pragma once
#include "deque.h"
#include <stdexcept>

namespace std_plus {

	template<typename T>
	class Queue {
	private:
		Deque<T> data_;

		template<typename U>
		friend std::ostream& operator<<(std::ostream& os, const Queue<U>& q);

	public:
		Queue() = default;

		bool empty() const noexcept { return data_.empty(); }
		size_t size() const noexcept { return data_.size(); }

		T& front() {
			if (data_.empty()) throw std::out_of_range("Queue: empty");
			return data_[0];
		}
		const T& front() const {
			if (data_.empty()) throw std::out_of_range("Queue: empty");
			return data_[0];
		}
		T& back() {
			if (data_.empty()) throw std::out_of_range("Queue: empty");
			return data_[data_.size() - 1];
		}
		const T& back() const {
			if (data_.empty()) throw std::out_of_range("Queue: empty");
			return data_[data_.size() - 1];
		}

		void push(const T& el) { data_.push_back(el); }
		void pop() { data_.pop_front(); }
		void swap(Queue& v) noexcept { data_.swap(v.data_); }

		bool operator==(const Queue<T>& v) const { return data_ == v.data_; }
		bool operator!=(const Queue<T>& v) const { return data_ != v.data_; }
		bool operator<(const Queue<T>& v) const { return data_ < v.data_; }
		bool operator>(const Queue<T>& v) const { return data_ > v.data_; }
		bool operator<=(const Queue<T>& v) const { return data_ <= v.data_; }
		bool operator>=(const Queue<T>& v) const { return data_ >= v.data_; }
	};

	template<typename T>
	inline std::ostream& operator<<(std::ostream& os, const Queue<T>& q) {
		os << q.data_;
		return os;
	}

}
