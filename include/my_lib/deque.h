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

// Кольцевой буфер в динамической памяти с ручным управлением временем жизни.
namespace std_plus {

	template<typename T>
	class Deque {
	private:
		size_t vsize = 0, memory_size = 0;
		size_t head = 0;          // физический индекс логического элемента [0]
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

		// Доступ к элементу по логическому индексу без проверки границ.
		T& slot(size_t i) noexcept { return mem[(head + i) % memory_size]; }
		const T& slot(size_t i) const noexcept { return mem[(head + i) % memory_size]; }

	public:
		// Итератор произвольного доступа (как у std::deque).
		template<bool IsConst>
		class iterator_base {
			using deque_pointer = std::conditional_t<IsConst, const Deque*, Deque*>;
			using pointer_type = std::conditional_t<IsConst, const T*, T*>;
			deque_pointer dq;
			std::ptrdiff_t i;

			template<bool> friend class iterator_base;

		public:
			using iterator_category = std::random_access_iterator_tag;
			using value_type = T;
			using difference_type = std::ptrdiff_t;
			using pointer = pointer_type;
			using reference = std::conditional_t<IsConst, const T&, T&>;

			iterator_base(deque_pointer _dq, difference_type _i = 0) : dq(_dq), i(_i) {}

			template<bool Other, std::enable_if_t<IsConst || !Other, int> = 0>
			iterator_base(const iterator_base<Other>& x) : dq(x.dq), i(x.i) {}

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
				return (*dq)[static_cast<size_t>(i + n)];
			}
			reference operator*() const { return (*dq)[static_cast<size_t>(i)]; }
			pointer operator->() const { return &(*dq)[static_cast<size_t>(i)]; }

			template<bool Other>
			bool operator==(const iterator_base<Other>& x) const { return dq == x.dq && i == x.i; }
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
		using iterator = iterator_base<false>;
		using const_iterator = iterator_base<true>;

		Deque(size_t n, const T& el);
		Deque(size_t n);

		Deque();
		Deque(const Deque& v);
		Deque(Deque&& v) noexcept;
		Deque(std::initializer_list<T> list);

		template<size_t N>
		Deque(const T(&arr)[N]);
		~Deque();

		Deque<T>& operator=(Deque<T> v);
		T& operator[](size_t i);
		const T& operator[](size_t i) const;
		void swap(Deque<T>& v) noexcept;
		void push_back(const T& el);
		void push_back(T&& el);
		void push_front(const T& el);
		void push_front(T&& el);
		T pop_back();
		T pop_front();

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

		void erase(size_t s, size_t d = 1);
		void insert(size_t i, const T& el);
		void insert(size_t i, T&& el);
		bool empty() const noexcept;
		void clear();

		bool operator==(const Deque<T>& v) const;
		bool operator<(const Deque<T>& v) const;
		bool operator>(const Deque<T>& v) const;
		bool operator<=(const Deque<T>& v) const;
		bool operator>=(const Deque<T>& v) const;
		bool operator!=(const Deque<T>& v) const;
	};

#pragma region memory

	template<typename T>
	inline void Deque<T>::init_empty(size_t n) {
		vsize = 0;
		memory_size = n;
		head = 0;
		mem = allocate(n);
	}

	template<typename T>
	inline void Deque<T>::cleanup_failed_init() noexcept {
		for (size_t i = 0; i < vsize; ++i) {
			destroy_at(&slot(i));
		}
		deallocate(mem);
		mem = nullptr;
		memory_size = 0;
		vsize = 0;
		head = 0;
	}

	template<typename T>
	inline void Deque<T>::init_filled(size_t n, const T& el) {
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
	inline void Deque<T>::init_default(size_t n) {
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
	inline void Deque<T>::mem_resize(size_t new_size) {
		T* new_mem = allocate(new_size);
		size_t to_move = std::min(vsize, new_size);
		size_t constructed = 0;
		try {
			for (; constructed < to_move; ++constructed) {
				new (new_mem + constructed) T(std::move_if_noexcept(slot(constructed)));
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
			destroy_at(&slot(i));
		}
		deallocate(mem);
		mem = new_mem;
		memory_size = new_size;
		vsize = to_move;
		head = 0;
	}

	template<typename T>
	inline void Deque<T>::grow_if_needed() {
		if (vsize == memory_size) {
			size_t new_size = memory_size == 0 ? 1 : memory_size * 2;
			if (new_size <= memory_size) {
				throw std::length_error("Deque: capacity overflow");
			}
			mem_resize(new_size);
		}
	}

	template<typename T>
	inline void Deque<T>::shrink_to_fit() {
		if (vsize != memory_size) {
			mem_resize(vsize);
		}
	}

	template<typename T>
	inline size_t Deque<T>::capacity() const noexcept {
		return memory_size;
	}

#pragma endregion

#pragma region constructors_and_assignment

	template<typename T>
	inline Deque<T>& Deque<T>::operator=(Deque<T> v) {
		swap(v);
		return *this;
	}

	template<typename T>
	inline Deque<T>::Deque(size_t n, const T& el) {
		init_filled(n, el);
	}

	template<typename T>
	inline Deque<T>::Deque(size_t n) {
		init_default(n);
	}

	template<typename T>
	inline Deque<T>::Deque() {
		init_empty(0);
	}

	template<typename T>
	template<size_t N>
	inline Deque<T>::Deque(const T(&arr)[N]) {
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
	inline Deque<T>::Deque(std::initializer_list<T> list) {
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
	inline Deque<T>::Deque(const Deque<T>& v) {
		init_empty(v.size());
		try {
			for (; vsize < v.size(); ++vsize) {
				new (mem + vsize) T(v.slot(vsize));
			}
		}
		catch (...) {
			cleanup_failed_init();
			throw;
		}
	}

	template<typename T>
	inline Deque<T>::Deque(Deque<T>&& v) noexcept
		: vsize(v.vsize), memory_size(v.memory_size), head(v.head), mem(v.mem) {
		v.mem = nullptr;
		v.vsize = 0;
		v.memory_size = 0;
		v.head = 0;
	}

	template<typename T>
	inline Deque<T>::~Deque() {
		clear();
		deallocate(mem);
	}

#pragma endregion

#pragma region front-back

	template<typename T>
	inline T& Deque<T>::front() {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(0);
	}

	template<typename T>
	inline const T& Deque<T>::front() const {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(0);
	}

	template<typename T>
	inline T& Deque<T>::back() {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(vsize - 1);
	}

	template<typename T>
	inline const T& Deque<T>::back() const {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(vsize - 1);
	}

	template<typename T>
	inline typename Deque<T>::iterator Deque<T>::begin() noexcept {
		return iterator(this, 0);
	}

	template<typename T>
	inline typename Deque<T>::iterator Deque<T>::end() noexcept {
		return iterator(this, static_cast<std::ptrdiff_t>(vsize));
	}

	template<typename T>
	inline typename Deque<T>::const_iterator Deque<T>::begin() const noexcept {
		return const_iterator(this, 0);
	}

	template<typename T>
	inline typename Deque<T>::const_iterator Deque<T>::end() const noexcept {
		return const_iterator(this, static_cast<std::ptrdiff_t>(vsize));
	}

	template<typename T>
	inline typename Deque<T>::const_iterator Deque<T>::cbegin() const noexcept {
		return begin();
	}

	template<typename T>
	inline typename Deque<T>::const_iterator Deque<T>::cend() const noexcept {
		return end();
	}

#pragma endregion

#pragma region push-pop

	template<typename T>
	inline void Deque<T>::push_back(const T& el) {
		T value(el);
		push_back(std::move(value));
	}

	template<typename T>
	inline void Deque<T>::push_back(T&& el) {
		if (vsize == memory_size) {
			T value(std::move(el));
			grow_if_needed();
			new (mem + (head + vsize) % memory_size) T(std::move(value));
		}
		else {
			new (mem + (head + vsize) % memory_size) T(std::move(el));
		}
		++vsize;
	}

	template<typename T>
	inline void Deque<T>::push_front(const T& el) {
		T value(el);
		push_front(std::move(value));
	}

	template<typename T>
	inline void Deque<T>::push_front(T&& el) {
		if (vsize == memory_size) {
			T value(std::move(el));
			grow_if_needed();
			size_t new_head = (head + memory_size - 1) % memory_size;
			new (mem + new_head) T(std::move(value));
			head = new_head;
		}
		else {
			size_t new_head = (head + memory_size - 1) % memory_size;
			new (mem + new_head) T(std::move(el));
			head = new_head;
		}
		++vsize;
	}

	template<typename T>
	inline T Deque<T>::pop_back() {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		T result(std::move(slot(vsize - 1)));
		destroy_at(&slot(vsize - 1));
		--vsize;
		if (vsize == 0) {
			head = 0;
		}
		return result;
	}

	template<typename T>
	inline T Deque<T>::pop_front() {
		if (vsize == 0) {
			throw std::out_of_range("Deque: index out of range");
		}
		T result(std::move(mem[head]));
		destroy_at(&mem[head]);
		head = (head + 1) % memory_size;
		--vsize;
		if (vsize == 0) {
			head = 0;
		}
		return result;
	}

	template<typename T>
	inline size_t Deque<T>::size() const noexcept {
		return vsize;
	}

#pragma endregion

#pragma region operator[]

	template<typename T>
	inline T& Deque<T>::operator[](size_t i) {
		if (i >= vsize) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(i);
	}

	template<typename T>
	inline const T& Deque<T>::operator[](size_t i) const {
		if (i >= vsize) {
			throw std::out_of_range("Deque: index out of range");
		}
		return slot(i);
	}

#pragma endregion

#pragma region algorithm

	template<typename T>
	inline void Deque<T>::swap(Deque<T>& v) noexcept {
		std::swap(mem, v.mem);
		std::swap(memory_size, v.memory_size);
		std::swap(vsize, v.vsize);
		std::swap(head, v.head);
	}

	template<typename T>
	inline void Deque<T>::erase(size_t s, size_t d) {
		if (d == 0) {
			return;
		}
		if (s > vsize || d > vsize - s) {
			throw std::out_of_range("Deque: index out of range");
		}
		for (size_t i = s; i + d < vsize; ++i) {
			slot(i) = std::move(slot(i + d));
		}
		for (size_t i = vsize - d; i < vsize; ++i) {
			destroy_at(&slot(i));
		}
		vsize -= d;
		if (vsize == 0) {
			head = 0;
		}
	}

	template<typename T>
	inline long long Deque<T>::find(const T& obj) const {
		for (size_t i = 0; i < vsize; ++i) {
			if (slot(i) == obj) {
				return static_cast<long long>(i);
			}
		}
		return -1;
	}

	template<typename T>
	inline long long Deque<T>::rfind(const T& obj) const {
		for (size_t i = vsize; i != 0; --i) {
			if (slot(i - 1) == obj) {
				return static_cast<long long>(i - 1);
			}
		}
		return -1;
	}

	template<typename T>
	inline size_t Deque<T>::count(const T& el) const {
		size_t ret = 0;
		for (size_t i = 0; i < vsize; ++i) {
			ret += static_cast<size_t>(slot(i) == el);
		}
		return ret;
	}

	template<typename T>
	inline void Deque<T>::insert(size_t i, const T& el) {
		T value(el);
		insert_value(i, std::move(value));
	}

	template<typename T>
	inline void Deque<T>::insert(size_t i, T&& el) {
		T value(std::move(el));
		insert_value(i, std::move(value));
	}

	template<typename T>
	inline void Deque<T>::insert_value(size_t i, T&& value) {
		if (i > vsize) {
			throw std::out_of_range("Deque: index out of range");
		}
		grow_if_needed();
		if (i == vsize) {
			new (mem + (head + vsize) % memory_size) T(std::move(value));
			++vsize;
			return;
		}
		new (mem + (head + vsize) % memory_size) T(std::move(slot(vsize - 1)));
		try {
			for (size_t j = vsize - 1; j > i; --j) {
				slot(j) = std::move(slot(j - 1));
			}
			slot(i) = std::move(value);
		}
		catch (...) {
			destroy_at(&slot(vsize));
			throw;
		}
		++vsize;
	}

	template<typename T>
	inline void Deque<T>::resize(size_t n) {
		if (n > vsize) {
			if (n > memory_size) {
				mem_resize(n);
			}
			size_t constructed = vsize;
			try {
				for (; constructed < n; ++constructed) {
					new (&slot(constructed)) T();
				}
			}
			catch (...) {
				for (size_t i = vsize; i < constructed; ++i) {
					destroy_at(&slot(i));
				}
				throw;
			}
			vsize = n;
		}
		else {
			for (size_t i = n; i < vsize; ++i) {
				destroy_at(&slot(i));
			}
			vsize = n;
			if (vsize == 0) {
				head = 0;
			}
		}
	}

	template<typename T>
	inline void Deque<T>::resize(size_t n, const T& el) {
		if (n > vsize) {
			if (n > memory_size) {
				T value(el);
				mem_resize(n);
				size_t constructed = vsize;
				try {
					for (; constructed < n; ++constructed) {
						new (&slot(constructed)) T(value);
					}
				}
				catch (...) {
					for (size_t i = vsize; i < constructed; ++i) {
						destroy_at(&slot(i));
					}
					throw;
				}
				vsize = n;
			}
			else {
				size_t constructed = vsize;
				try {
					for (; constructed < n; ++constructed) {
						new (&slot(constructed)) T(el);
					}
				}
				catch (...) {
					for (size_t i = vsize; i < constructed; ++i) {
						destroy_at(&slot(i));
					}
					throw;
				}
				vsize = n;
			}
		}
		else {
			for (size_t i = n; i < vsize; ++i) {
				destroy_at(&slot(i));
			}
			vsize = n;
			if (vsize == 0) {
				head = 0;
			}
		}
	}

	template<typename T>
	inline bool Deque<T>::empty() const noexcept {
		return vsize == 0;
	}

	template<typename T>
	inline void Deque<T>::clear() {
		for (size_t i = 0; i < vsize; ++i) {
			destroy_at(&slot(i));
		}
		vsize = 0;
		head = 0;
	}

#pragma endregion

#pragma region bool

	template<typename T>
	inline bool Deque<T>::operator==(const Deque<T>& v) const {
		if (vsize != v.vsize) {
			return false;
		}
		for (size_t i = 0; i < vsize; ++i) {
			if (!(slot(i) == v[i])) {
				return false;
			}
		}
		return true;
	}

	template<typename T>
	inline bool Deque<T>::operator!=(const Deque<T>& v) const {
		return !(*this == v);
	}

	template<typename T>
	inline bool Deque<T>::operator<(const Deque<T>& v) const {
		size_t m = std::min(v.vsize, vsize);
		for (size_t i = 0; i < m; ++i) {
			if (slot(i) == v[i]) {
				continue;
			}
			return slot(i) < v[i];
		}
		return vsize < v.vsize;
	}

	template<typename T>
	inline bool Deque<T>::operator>(const Deque<T>& v) const {
		size_t m = std::min(v.vsize, vsize);
		for (size_t i = 0; i < m; ++i) {
			if (slot(i) == v[i]) {
				continue;
			}
			return slot(i) > v[i];
		}
		return vsize > v.vsize;
	}

	template<typename T>
	inline bool Deque<T>::operator>=(const Deque<T>& v) const {
		return !(*this < v);
	}

	template<typename T>
	inline bool Deque<T>::operator<=(const Deque<T>& v) const {
		return !(*this > v);
	}

#pragma endregion

#pragma region cout

	template<typename T>
	inline std::ostream& operator<<(std::ostream& os, const Deque<T>& v) {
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
