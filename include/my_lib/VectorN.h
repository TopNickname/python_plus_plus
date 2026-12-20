#pragma once
#include <cstddef>
#include <initializer_list>
#include <ostream>
#include <algorithm>
#include <stdexcept>
#include <iterator>
#include <new>
#include <type_traits>
#include <utility>
#include <cmath>
#include <cstdlib>

// Динамический массив в стиле std::vector с ручным управлением временем жизни.
namespace std_plus {

	template<typename T>
	class VectorN {
	private:
		size_t vsize = 0, memory_size = 0;
		T* mem = nullptr;

		static T* allocate(size_t n) {
			return n == 0 ? nullptr : static_cast<T*>(::operator new(sizeof(T) * n));
		}
		static void deallocate(T* p) noexcept {
			::operator delete(p);
		}
		static void destroy_at(T* p) noexcept {
			p->~T();
		}

		void init_empty(size_t n);
		void init_filled(size_t n, const T& el);
		void init_default(size_t n);
		void cleanup_failed_init() noexcept;
		void mem_resize(size_t new_size);
		void grow_if_needed();
		void insert_value(size_t i, T&& value);

	public:
		// Итератор произвольного доступа (как у std::vector).
		template<bool IsConst>
		class iterator_base {
			using vector_pointer = std::conditional_t<IsConst, const VectorN*, VectorN*>;
			using pointer_type = std::conditional_t<IsConst, const T*, T*>;
			vector_pointer vec;
			std::ptrdiff_t i;

			template<bool> friend class iterator_base;

		public:
			using iterator_category = std::random_access_iterator_tag;
			using value_type = T;
			using difference_type = std::ptrdiff_t;
			using pointer = pointer_type;
			using reference = std::conditional_t<IsConst, const T&, T&>;

			iterator_base(vector_pointer _vec, difference_type _i = 0) : vec(_vec), i(_i) {}

			template<bool Other, std::enable_if_t<IsConst || !Other, int> = 0>
			iterator_base(const iterator_base<Other>& x) : vec(x.vec), i(x.i) {}

			iterator_base& operator++() { ++i; return *this; }
			iterator_base operator++(int) { iterator_base tmp = *this; ++i; return tmp; }
			iterator_base& operator--() { --i; return *this; }
			iterator_base operator--(int) { iterator_base tmp = *this; --i; return tmp; }
			iterator_base& operator+=(difference_type n) { i += n; return *this; }
			iterator_base& operator-=(difference_type n) { i -= n; return *this; }
			iterator_base operator+(difference_type n) const { iterator_base tmp = *this; tmp += n; return tmp; }
			iterator_base operator-(difference_type n) const { iterator_base tmp = *this; tmp -= n; return tmp; }

			template<bool Other>
			difference_type operator-(const iterator_base<Other>& x) const { return i - x.i; }

			reference operator[](difference_type n) const {
				return (*vec)[static_cast<size_t>(i + n)];
			}
			reference operator*() const { return (*vec)[static_cast<size_t>(i)]; }
			pointer operator->() const { return &(*vec)[static_cast<size_t>(i)]; }

			template<bool Other>
			bool operator==(const iterator_base<Other>& x) const { return vec == x.vec && i == x.i; }
			template<bool Other>
			bool operator!=(const iterator_base<Other>& x) const { return !(*this == x); }
			template<bool Other>
			bool operator<(const iterator_base<Other>& x) const { return i < x.i; }
			template<bool Other>
			bool operator>(const iterator_base<Other>& x) const { return i > x.i; }
			template<bool Other>
			bool operator<=(const iterator_base<Other>& x) const { return i <= x.i; }
			template<bool Other>
			bool operator>=(const iterator_base<Other>& x) const { return i >= x.i; }

			friend iterator_base operator+(difference_type n, const iterator_base& it) {
				return it + n;
			}
		};

		using value_type = T;
		using size_type = size_t;
		using difference_type = std::ptrdiff_t;
		using reference = T&;
		using const_reference = const T&;
		using pointer = T*;
		using const_pointer = const T*;
		using iterator = iterator_base<false>;
		using const_iterator = iterator_base<true>;

		VectorN(size_t n, const T& el);
		VectorN(size_t n);

		VectorN();
		VectorN(const VectorN& v);
		VectorN(VectorN&& v) noexcept;
		VectorN(std::initializer_list<T> list);

		template<size_t N>
		VectorN(const T(&arr)[N]);
		~VectorN();

		VectorN<T>& operator=(VectorN<T> v);
		T& operator[](size_t i);
		const T& operator[](size_t i) const;
		void swap(VectorN<T>& v) noexcept;
		void push_back(const T& el);
		void push_back(T&& el);
		T pop_back();

		long long rfind(const T& el) const;
		long long find(const T& el) const;
		size_t count(const T& el) const;
		size_t capacity() const noexcept;
		void shrink_to_fit();
		T& front();
		const T& front() const;
		T& back();
		const T& back() const;
		size_t size() const noexcept;
		void resize(size_t n);
		void resize(size_t n, const T& el);
		iterator begin() noexcept;
		iterator end() noexcept;
		const_iterator begin() const noexcept;
		const_iterator end() const noexcept;
		const_iterator cbegin() const noexcept;
		const_iterator cend() const noexcept;
		T* data() noexcept;
		const T* data() const noexcept;

		void erase(size_t s, size_t d = 1);
		void insert(size_t i, const T& el);
		void insert(size_t i, T&& el);
		bool empty() const noexcept;
		void clear();

		bool operator==(const VectorN<T>& v) const;
		bool operator<(const VectorN<T>& v) const;
		bool operator>(const VectorN<T>& v) const;
		bool operator<=(const VectorN<T>& v) const;
		bool operator>=(const VectorN<T>& v) const;
		bool operator!=(const VectorN<T>& v) const;

#pragma region math
		VectorN operator+(const VectorN<T>& v) const;
		VectorN operator-(const VectorN<T>& v) const;
		VectorN& operator+=(const VectorN<T>& v);
		VectorN& operator-=(const VectorN<T>& v);
		T operator*(const VectorN<T>& v) const;
		VectorN operator*(const T& c) const;
		VectorN& operator*=(const T& c);
		double length() const;
		void normalize();
		void abs();
#pragma endregion
	};

#pragma region memory

	template<typename T>
	inline void VectorN<T>::init_empty(size_t n) {
		vsize = 0;
		memory_size = n;
		mem = allocate(n);
	}

	template<typename T>
	inline void VectorN<T>::cleanup_failed_init() noexcept {
		for (size_t i = 0; i < vsize; ++i) {
			destroy_at(mem + i);
		}
		deallocate(mem);
		mem = nullptr;
		memory_size = 0;
		vsize = 0;
	}

	template<typename T>
	inline void VectorN<T>::init_filled(size_t n, const T& el) {
		init_empty(n);
		try {
			for (; vsize < n; ++vsize) {
				new (mem + vsize) T(el);
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline void VectorN<T>::init_default(size_t n) {
		init_empty(n);
		try {
			for (; vsize < n; ++vsize) {
				new (mem + vsize) T();
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline void VectorN<T>::mem_resize(size_t new_size) {
		if (new_size == memory_size) {
			return;
		}
		T* new_mem = allocate(new_size);
		size_t to_move = std::min(vsize, new_size);
		size_t constructed = 0;
		try {
			for (; constructed < to_move; ++constructed) {
				new (new_mem + constructed) T(std::move_if_noexcept(mem[constructed]));
			}
		}
		catch (...) {
			for (size_t i = 0; i < constructed; ++i) {
				destroy_at(new_mem + i);
			}
			deallocate(new_mem);
			throw;
		}

		for (size_t i = 0; i < vsize; ++i) {
			destroy_at(mem + i);
		}
		deallocate(mem);
		mem = new_mem;
		memory_size = new_size;
		vsize = to_move;
	}

	template<typename T>
	inline void VectorN<T>::grow_if_needed() {
		if (vsize == memory_size) {
			size_t new_size = memory_size == 0 ? 1 : memory_size * 2;
			if (new_size <= memory_size) {
				throw std::length_error("VectorN: capacity overflow");
			}
			mem_resize(new_size);
		}
	}

	template<typename T>
	inline void VectorN<T>::shrink_to_fit() {
		if (vsize != memory_size) {
			mem_resize(vsize);
		}
	}

	template<typename T>
	inline size_t VectorN<T>::capacity() const noexcept {
		return memory_size;
	}

#pragma endregion

#pragma region constructors_and_assignment

	template<typename T>
	inline VectorN<T>& VectorN<T>::operator=(VectorN<T> v) {
		swap(v);
		return *this;
	}

	template<typename T>
	inline VectorN<T>::VectorN(size_t n, const T& el) {
		init_filled(n, el);
	}

	template<typename T>
	inline VectorN<T>::VectorN(size_t n) {
		init_default(n);
	}

	template<typename T>
	inline VectorN<T>::VectorN() {
		init_empty(0);
	}

	template<typename T>
	template<size_t N>
	inline VectorN<T>::VectorN(const T(&arr)[N]) {
		init_empty(N);
		try {
			for (; vsize < N; ++vsize) {
				new (mem + vsize) T(arr[vsize]);
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline VectorN<T>::VectorN(std::initializer_list<T> list) {
		init_empty(list.size());
		try {
			for (const T& el : list) {
				new (mem + vsize) T(el);
				++vsize;
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline VectorN<T>::VectorN(const VectorN<T>& v) {
		init_empty(v.vsize);
		try {
			for (; vsize < v.vsize; ++vsize) {
				new (mem + vsize) T(v.mem[vsize]);
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline VectorN<T>::VectorN(VectorN<T>&& v) noexcept
		: vsize(v.vsize), memory_size(v.memory_size), mem(v.mem) {
		v.mem = nullptr;
		v.vsize = 0;
		v.memory_size = 0;
	}

	template<typename T>
	inline VectorN<T>::~VectorN() {
		clear();
		deallocate(mem);
	}

#pragma endregion

#pragma region front-back

	template<typename T>
	inline T& VectorN<T>::front() {
		if (vsize == 0) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[0];
	}

	template<typename T>
	inline const T& VectorN<T>::front() const {
		if (vsize == 0) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[0];
	}

	template<typename T>
	inline T& VectorN<T>::back() {
		if (vsize == 0) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[vsize - 1];
	}

	template<typename T>
	inline const T& VectorN<T>::back() const {
		if (vsize == 0) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[vsize - 1];
	}

	template<typename T>
	inline typename VectorN<T>::iterator VectorN<T>::begin() noexcept {
		return iterator(this, 0);
	}

	template<typename T>
	inline typename VectorN<T>::iterator VectorN<T>::end() noexcept {
		return iterator(this, static_cast<std::ptrdiff_t>(vsize));
	}

	template<typename T>
	inline typename VectorN<T>::const_iterator VectorN<T>::begin() const noexcept {
		return const_iterator(this, 0);
	}

	template<typename T>
	inline typename VectorN<T>::const_iterator VectorN<T>::end() const noexcept {
		return const_iterator(this, static_cast<std::ptrdiff_t>(vsize));
	}

	template<typename T>
	inline typename VectorN<T>::const_iterator VectorN<T>::cbegin() const noexcept {
		return begin();
	}

	template<typename T>
	inline typename VectorN<T>::const_iterator VectorN<T>::cend() const noexcept {
		return end();
	}

#pragma endregion

#pragma region push-pop

	template<typename T>
	inline void VectorN<T>::push_back(const T& el) {
		if (vsize == memory_size) {
			// el может ссылаться на элемент этого же вектора.
			T value(el);
			grow_if_needed();
			new (mem + vsize) T(std::move(value));
		}
		else {
			new (mem + vsize) T(el);
		}
		++vsize;
	}

	template<typename T>
	inline void VectorN<T>::push_back(T&& el) {
		if (vsize == memory_size) {
			T value(std::move(el));
			grow_if_needed();
			new (mem + vsize) T(std::move(value));
		}
		else {
			new (mem + vsize) T(std::move(el));
		}
		++vsize;
	}

	template<typename T>
	inline T VectorN<T>::pop_back() {
		if (vsize == 0) {
			throw std::out_of_range("VectorN: index out of range");
		}
		T result(std::move(mem[vsize - 1]));
		destroy_at(mem + vsize - 1);
		--vsize;
		return result;
	}

	template<typename T>
	inline size_t VectorN<T>::size() const noexcept {
		return vsize;
	}

#pragma endregion

#pragma region operator[]

	template<typename T>
	inline T& VectorN<T>::operator[](size_t i) {
		if (i >= vsize) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[i];
	}

	template<typename T>
	inline const T& VectorN<T>::operator[](size_t i) const {
		if (i >= vsize) {
			throw std::out_of_range("VectorN: index out of range");
		}
		return mem[i];
	}

#pragma endregion

#pragma region data

	template<typename T>
	inline T* VectorN<T>::data() noexcept {
		return mem;
	}

	template<typename T>
	inline const T* VectorN<T>::data() const noexcept {
		return mem;
	}

#pragma endregion

#pragma region algorithm

	template<typename T>
	inline void VectorN<T>::swap(VectorN<T>& v) noexcept {
		std::swap(vsize, v.vsize);
		std::swap(memory_size, v.memory_size);
		std::swap(mem, v.mem);
	}

	template<typename T>
	inline void VectorN<T>::erase(size_t s, size_t d) {
		if (d == 0) {
			return;
		}
		if (s > vsize || d > vsize - s) {
			throw std::out_of_range("VectorN: index out of range");
		}
		for (size_t i = s; i + d < vsize; ++i) {
			mem[i] = std::move(mem[i + d]);
		}
		for (size_t i = vsize - d; i < vsize; ++i) {
			destroy_at(mem + i);
		}
		vsize -= d;
	}

	template<typename T>
	inline long long VectorN<T>::find(const T& obj) const {
		for (size_t i = 0; i < vsize; ++i) {
			if (mem[i] == obj) {
				return static_cast<long long>(i);
			}
		}
		return -1;
	}

	template<typename T>
	inline long long VectorN<T>::rfind(const T& obj) const {
		for (size_t i = vsize; i != 0; --i) {
			if (mem[i - 1] == obj) {
				return static_cast<long long>(i - 1);
			}
		}
		return -1;
	}

	template<typename T>
	inline size_t VectorN<T>::count(const T& el) const {
		size_t ret = 0;
		for (size_t i = 0; i < vsize; ++i) {
			ret += static_cast<size_t>(mem[i] == el);
		}
		return ret;
	}

	template<typename T>
	inline void VectorN<T>::insert(size_t i, const T& el) {
		if (i > vsize) {
			throw std::out_of_range("VectorN: index out of range");
		}
		if (i == vsize) {
			push_back(el);
			return;
		}
		T value(el);
		insert_value(i, std::move(value));
	}

	template<typename T>
	inline void VectorN<T>::insert(size_t i, T&& el) {
		if (i > vsize) {
			throw std::out_of_range("VectorN: index out of range");
		}
		if (i == vsize) {
			push_back(std::move(el));
			return;
		}
		T value(std::move(el));
		insert_value(i, std::move(value));
	}

	template<typename T>
	inline void VectorN<T>::insert_value(size_t i, T&& value) {
		if (vsize == memory_size) {
			grow_if_needed();
		}
		new (mem + vsize) T(std::move(mem[vsize - 1]));
		try {
			for (size_t j = vsize - 1; j > i; --j) {
				mem[j] = std::move(mem[j - 1]);
			}
			mem[i] = std::move(value);
		}
		catch (...) {
			destroy_at(mem + vsize);
			throw;
		}
		++vsize;
	}

	template<typename T>
	inline void VectorN<T>::resize(size_t n) {
		if (n > vsize) {
			if (n > memory_size) {
				mem_resize(n);
			}
			size_t constructed = vsize;
			try {
				for (; constructed < n; ++constructed) {
					new (mem + constructed) T();
				}
			}
			catch (...) {
				for (size_t i = vsize; i < constructed; ++i) {
					destroy_at(mem + i);
				}
				throw;
			}
			vsize = n;
		}
		else if (n < vsize) {
			for (size_t i = n; i < vsize; ++i) {
				destroy_at(mem + i);
			}
			vsize = n;
		}
	}

	template<typename T>
	inline void VectorN<T>::resize(size_t n, const T& el) {
		if (n > vsize) {
			if (n > memory_size) {
				T value(el);
				mem_resize(n);
				size_t constructed = vsize;
				try {
					for (; constructed < n; ++constructed) {
						new (mem + constructed) T(value);
					}
				}
				catch (...) {
					for (size_t i = vsize; i < constructed; ++i) {
						destroy_at(mem + i);
					}
					throw;
				}
				vsize = n;
			}
			else {
				size_t constructed = vsize;
				try {
					for (; constructed < n; ++constructed) {
						new (mem + constructed) T(el);
					}
				}
				catch (...) {
					for (size_t i = vsize; i < constructed; ++i) {
						destroy_at(mem + i);
					}
					throw;
				}
				vsize = n;
			}
		}
		else if (n < vsize) {
			for (size_t i = n; i < vsize; ++i) {
				destroy_at(mem + i);
			}
			vsize = n;
		}
	}

	template<typename T>
	inline bool VectorN<T>::empty() const noexcept {
		return vsize == 0;
	}

	template<typename T>
	inline void VectorN<T>::clear() {
		for (size_t i = 0; i < vsize; ++i) {
			destroy_at(mem + i);
		}
		vsize = 0;
	}

#pragma endregion

#pragma region bool

	template<typename T>
	inline bool VectorN<T>::operator==(const VectorN<T>& v) const {
		if (vsize != v.vsize) {
			return false;
		}
		for (size_t i = 0; i < vsize; ++i) {
			if (!(mem[i] == v.mem[i])) {
				return false;
			}
		}
		return true;
	}

	template<typename T>
	inline bool VectorN<T>::operator!=(const VectorN<T>& v) const {
		return !(*this == v);
	}

	template<typename T>
	inline bool VectorN<T>::operator<(const VectorN<T>& v) const {
		size_t m = std::min(vsize, v.vsize);
		for (size_t i = 0; i < m; ++i) {
			if (mem[i] == v.mem[i]) {
				continue;
			}
			return mem[i] < v.mem[i];
		}
		return vsize < v.vsize;
	}

	template<typename T>
	inline bool VectorN<T>::operator>(const VectorN<T>& v) const {
		return v < *this;
	}

	template<typename T>
	inline bool VectorN<T>::operator<=(const VectorN<T>& v) const {
		return !(*this > v);
	}

	template<typename T>
	inline bool VectorN<T>::operator>=(const VectorN<T>& v) const {
		return !(*this < v);
	}

#pragma endregion

#pragma region math

	template<typename T>
	inline VectorN<T> VectorN<T>::operator+(const VectorN<T>& v) const {
		if (vsize != v.vsize) {
			throw std::length_error("VectorN: incompatible sizes");
		}
		VectorN<T> result(vsize);
		for (size_t i = 0; i < vsize; ++i) {
			result[i] = mem[i] + v.mem[i];
		}
		return result;
	}

	template<typename T>
	inline VectorN<T> VectorN<T>::operator-(const VectorN<T>& v) const {
		if (vsize != v.vsize) {
			throw std::length_error("VectorN: incompatible sizes");
		}
		VectorN<T> result(vsize);
		for (size_t i = 0; i < vsize; ++i) {
			result[i] = mem[i] - v.mem[i];
		}
		return result;
	}

	template<typename T>
	inline T VectorN<T>::operator*(const VectorN<T>& v) const {
		if (vsize != v.vsize) {
			throw std::length_error("VectorN: incompatible sizes");
		}
		T res = T();
		for (size_t i = 0; i < vsize; ++i) {
			res += mem[i] * v.mem[i];
		}
		return res;
	}

	template<typename T>
	inline VectorN<T> VectorN<T>::operator*(const T& c) const {
		VectorN<T> result(*this);
		result *= c;
		return result;
	}

	template<typename T>
	inline VectorN<T>& VectorN<T>::operator*=(const T& c) {
		T factor(c);
		for (size_t i = 0; i < vsize; ++i) {
			mem[i] *= factor;
		}
		return *this;
	}

	template<typename T>
	inline void VectorN<T>::abs() {
		for (size_t i = 0; i < vsize; ++i) {
			using std::abs;
			mem[i] = static_cast<T>(abs(mem[i]));
		}
	}

	template<typename T>
	inline VectorN<T>& VectorN<T>::operator+=(const VectorN<T>& v) {
		if (vsize != v.vsize) {
			throw std::length_error("VectorN: incompatible sizes");
		}
		for (size_t i = 0; i < vsize; ++i) {
			mem[i] += v.mem[i];
		}
		return *this;
	}

	template<typename T>
	inline VectorN<T>& VectorN<T>::operator-=(const VectorN<T>& v) {
		if (vsize != v.vsize) {
			throw std::length_error("VectorN: incompatible sizes");
		}
		for (size_t i = 0; i < vsize; ++i) {
			mem[i] -= v.mem[i];
		}
		return *this;
	}

	template<typename T>
	inline double VectorN<T>::length() const {
		double sum = 0.0;
		for (size_t i = 0; i < vsize; ++i) {
			double x = static_cast<double>(mem[i]);
			sum += x * x;
		}
		return std::sqrt(sum);
	}

	template<typename T>
	inline void VectorN<T>::normalize() {
		double len = length();
		if (len == 0.0) {
			throw std::domain_error("VectorN: zero length");
		}
		double scale = 1.0 / len;
		for (size_t i = 0; i < vsize; ++i) {
			mem[i] = static_cast<T>(mem[i] * scale);
		}
	}

#pragma endregion

#pragma region cout

	template<typename T>
	inline std::ostream& operator<<(std::ostream& os, const VectorN<T>& v) {
		os << "[";
		for (size_t i = 0; i < v.size(); ++i) {
			if (i != 0) os << ", ";
			os << v[i];
		}
		os << "]";
		return os;
	}

#pragma endregion

}
