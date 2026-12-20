#pragma once
#include "Token.h"
#include "VectorN.h"
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Ассоциативность операторов одинакового приоритета.
	enum class Associativity {
		Left,
		Right
	};

	namespace detail {
		// Преобразует значение к целому для битовых операций.
		// Допускаются только конечные целые числа в пределах точного
		// представления double (2^53), чтобы избежать неопределённого поведения.
		inline long long toBitInteger(double value, const char* op) {
			const double limit = 9007199254740992.0;
			if (!std::isfinite(value) || std::trunc(value) != value ||
				value < -limit || value > limit) {
				throw std::domain_error(
					std::string("Translator: bitwise operator '") + op +
					"' requires integer operands");
			}
			return static_cast<long long>(value);
		}

		// Проверяет и возвращает счётчик сдвига (0..63).
		inline long long toShiftCount(double value, const char* op) {
			long long shift = toBitInteger(value, op);
			if (shift < 0 || shift >= 64) {
				throw std::domain_error(
					"Translator: shift count out of range");
			}
			return shift;
		}
	} // namespace detail

	// Описание оператора: символ, арность, приоритет, ассоциативность
	// и функция вычисления.
	class OperatorInfo {
	public:
		using UnaryFunction = double(*)(double);
		using BinaryFunction = double(*)(double, double);

	private:
		std::string symbol_;
		Arity arity_;
		int precedence_;
		Associativity associativity_;
		UnaryFunction unary_fn_;
		BinaryFunction binary_fn_;

		OperatorInfo(const std::string& symbol, Arity arity, int precedence,
			Associativity associativity, UnaryFunction unary_fn, BinaryFunction binary_fn)
			: symbol_(symbol), arity_(arity), precedence_(precedence),
			associativity_(associativity), unary_fn_(unary_fn), binary_fn_(binary_fn) {}

	public:
		// Создаёт описание унарного оператора.
		static OperatorInfo unary(const std::string& symbol, int precedence,
			Associativity associativity, UnaryFunction fn) {
			if (symbol.empty())
				throw std::invalid_argument("OperatorInfo: empty symbol");
			if (fn == nullptr)
				throw std::invalid_argument("OperatorInfo: null unary function");
			return OperatorInfo(symbol, Arity::Unary, precedence, associativity, fn, nullptr);
		}

		// Создаёт описание бинарного оператора.
		static OperatorInfo binary(const std::string& symbol, int precedence,
			Associativity associativity, BinaryFunction fn) {
			if (symbol.empty())
				throw std::invalid_argument("OperatorInfo: empty symbol");
			if (fn == nullptr)
				throw std::invalid_argument("OperatorInfo: null binary function");
			return OperatorInfo(symbol, Arity::Binary, precedence, associativity, nullptr, fn);
		}

		const std::string& symbol() const noexcept { return symbol_; }
		Arity arity() const noexcept { return arity_; }
		int precedence() const noexcept { return precedence_; }
		Associativity associativity() const noexcept { return associativity_; }

		bool isUnary() const noexcept { return arity_ == Arity::Unary; }
		bool isBinary() const noexcept { return arity_ == Arity::Binary; }

		double applyUnary(double value) const {
			if (arity_ != Arity::Unary || unary_fn_ == nullptr)
				throw std::logic_error("OperatorInfo: operator is not unary");
			return unary_fn_(value);
		}

		double applyBinary(double left, double right) const {
			if (arity_ != Arity::Binary || binary_fn_ == nullptr)
				throw std::logic_error("OperatorInfo: operator is not binary");
			return binary_fn_(left, right);
		}
	};

	// Таблица операторов: поиск по символу и арности, распознавание
	// операторов во входной строке (включая многосимвольные).
	class OperatorTable {
	private:
		VectorN<OperatorInfo> operators_;

		const OperatorInfo* findExisting(const std::string& symbol, Arity arity) const {
			for (size_t i = 0; i < operators_.size(); ++i) {
				if (operators_[i].symbol() == symbol && operators_[i].arity() == arity)
					return &operators_[i];
			}
			return nullptr;
		}

	public:
		// Регистрирует стандартные операторы с приоритетами, близкими к C++:
		//   ||  &&  |  ^  &  == !=  < <= > >=  << >>  + -  * / %
		//   унарные + - ! ~  и ** (возведение в степень, правоассоциативно).
		OperatorTable() {
			addBinary("||", 1, Associativity::Left, [](double a, double b) {
				return (a != 0.0 || b != 0.0) ? 1.0 : 0.0;
			});
			addBinary("&&", 2, Associativity::Left, [](double a, double b) {
				return (a != 0.0 && b != 0.0) ? 1.0 : 0.0;
			});
			addBinary("|", 3, Associativity::Left, [](double a, double b) {
				long long x = detail::toBitInteger(a, "|");
				long long y = detail::toBitInteger(b, "|");
				return static_cast<double>(x | y);
			});
			addBinary("^", 4, Associativity::Left, [](double a, double b) {
				long long x = detail::toBitInteger(a, "^");
				long long y = detail::toBitInteger(b, "^");
				return static_cast<double>(x ^ y);
			});
			addBinary("&", 5, Associativity::Left, [](double a, double b) {
				long long x = detail::toBitInteger(a, "&");
				long long y = detail::toBitInteger(b, "&");
				return static_cast<double>(x & y);
			});
			addBinary("==", 6, Associativity::Left, [](double a, double b) {
				return a == b ? 1.0 : 0.0;
			});
			addBinary("!=", 6, Associativity::Left, [](double a, double b) {
				return a != b ? 1.0 : 0.0;
			});
			addBinary("<", 7, Associativity::Left, [](double a, double b) {
				return a < b ? 1.0 : 0.0;
			});
			addBinary("<=", 7, Associativity::Left, [](double a, double b) {
				return a <= b ? 1.0 : 0.0;
			});
			addBinary(">", 7, Associativity::Left, [](double a, double b) {
				return a > b ? 1.0 : 0.0;
			});
			addBinary(">=", 7, Associativity::Left, [](double a, double b) {
				return a >= b ? 1.0 : 0.0;
			});
			addBinary("<<", 8, Associativity::Left, [](double a, double b) {
				long long x = detail::toBitInteger(a, "<<");
				long long shift = detail::toShiftCount(b, "<<");
				return static_cast<double>(static_cast<long long>(
					static_cast<unsigned long long>(x) << shift));
			});
			addBinary(">>", 8, Associativity::Left, [](double a, double b) {
				long long x = detail::toBitInteger(a, ">>");
				long long shift = detail::toShiftCount(b, ">>");
				return static_cast<double>(x >> shift);
			});
			addBinary("+", 9, Associativity::Left,
				[](double a, double b) { return a + b; });
			addBinary("-", 9, Associativity::Left,
				[](double a, double b) { return a - b; });
			addBinary("*", 10, Associativity::Left,
				[](double a, double b) { return a * b; });
			addBinary("/", 10, Associativity::Left, [](double a, double b) {
				if (b == 0.0)
					throw std::domain_error("Translator: division by zero");
				return a / b;
			});
			addBinary("%", 10, Associativity::Left, [](double a, double b) {
				if (b == 0.0)
					throw std::domain_error("Translator: modulo by zero");
				return std::fmod(a, b);
			});
			addUnary("+", 11, Associativity::Right,
				[](double a) { return +a; });
			addUnary("-", 11, Associativity::Right,
				[](double a) { return -a; });
			addUnary("!", 11, Associativity::Right,
				[](double a) { return a == 0.0 ? 1.0 : 0.0; });
			addUnary("~", 11, Associativity::Right, [](double a) {
				return static_cast<double>(~detail::toBitInteger(a, "~"));
			});
			addBinary("**", 12, Associativity::Right,
				[](double a, double b) { return std::pow(a, b); });
		}

		// Добавляет или заменяет оператор с той же парой (символ, арность).
		void add(const OperatorInfo& op) {
			for (size_t i = 0; i < operators_.size(); ++i) {
				if (operators_[i].symbol() == op.symbol() &&
					operators_[i].arity() == op.arity()) {
					operators_[i] = op;
					return;
				}
			}
			operators_.push_back(op);
		}

		void addUnary(const std::string& symbol, int precedence,
			Associativity associativity, OperatorInfo::UnaryFunction fn) {
			add(OperatorInfo::unary(symbol, precedence, associativity, fn));
		}

		void addBinary(const std::string& symbol, int precedence,
			Associativity associativity, OperatorInfo::BinaryFunction fn) {
			add(OperatorInfo::binary(symbol, precedence, associativity, fn));
		}

		// Ищет оператор по символу и арности. Возвращает nullptr, если не найден.
		const OperatorInfo* find(const std::string& symbol, Arity arity) const {
			return findExisting(symbol, arity);
		}

		// Проверяет, зарегистрирован ли символ хотя бы для одной арности.
		bool isKnownSymbol(const std::string& symbol) const {
			return findExisting(symbol, Arity::Unary) != nullptr ||
				findExisting(symbol, Arity::Binary) != nullptr;
		}

		// Пытается распознать оператор в позиции pos строки input.
		// Выбирает самый длинный подходящий символ.
		// Возвращает описание оператора или nullptr; matched_length — длина совпадения.
		const OperatorInfo* matchOperator(const std::string& input, size_t pos,
			size_t& matched_length) const {
			const OperatorInfo* best = nullptr;
			size_t best_length = 0;
			for (size_t i = 0; i < operators_.size(); ++i) {
				const std::string& symbol = operators_[i].symbol();
				if (symbol.size() <= best_length)
					continue;
				if (pos + symbol.size() > input.size())
					continue;
				if (input.compare(pos, symbol.size(), symbol) == 0) {
					best = &operators_[i];
					best_length = symbol.size();
				}
			}
			matched_length = best_length;
			return best;
		}

		// Все зарегистрированные операторы.
		const VectorN<OperatorInfo>& operators() const noexcept {
			return operators_;
		}

		size_t size() const noexcept {
			return operators_.size();
		}
	};

} // namespace std_plus
