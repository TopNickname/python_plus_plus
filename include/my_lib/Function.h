#pragma once
#include "VectorN.h"
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Описание функции: имя, допустимое число аргументов и реализация.
	class FunctionInfo {
	public:
		using Function = double(*)(const VectorN<double>&);

	private:
		std::string name_;
		size_t min_args_;
		size_t max_args_;
		bool unlimited_;
		Function fn_;

		FunctionInfo(const std::string& name, size_t min_args, size_t max_args,
			bool unlimited, Function fn)
			: name_(name), min_args_(min_args), max_args_(max_args),
			unlimited_(unlimited), fn_(fn) {}

	public:
		// Функция с фиксированным числом аргументов.
		static FunctionInfo fixed(const std::string& name, size_t arity, Function fn) {
			if (name.empty())
				throw std::invalid_argument("FunctionInfo: empty name");
			if (fn == nullptr)
				throw std::invalid_argument("FunctionInfo: null function");
			return FunctionInfo(name, arity, arity, false, fn);
		}

		// Функция с переменным числом аргументов (не меньше min_args).
		static FunctionInfo variadic(const std::string& name, size_t min_args, Function fn) {
			if (name.empty())
				throw std::invalid_argument("FunctionInfo: empty name");
			if (fn == nullptr)
				throw std::invalid_argument("FunctionInfo: null function");
			return FunctionInfo(name, min_args, 0, true, fn);
		}

		// Функция с числом аргументов в диапазоне [min_args, max_args].
		static FunctionInfo ranged(const std::string& name, size_t min_args,
			size_t max_args, Function fn) {
			if (name.empty())
				throw std::invalid_argument("FunctionInfo: empty name");
			if (fn == nullptr)
				throw std::invalid_argument("FunctionInfo: null function");
			if (max_args < min_args)
				throw std::invalid_argument("FunctionInfo: max_args < min_args");
			return FunctionInfo(name, min_args, max_args, false, fn);
		}

		const std::string& name() const noexcept { return name_; }
		size_t minArgs() const noexcept { return min_args_; }
		size_t maxArgs() const noexcept { return max_args_; }
		bool isUnlimited() const noexcept { return unlimited_; }

		bool accepts(size_t count) const noexcept {
			if (count < min_args_)
				return false;
			if (!unlimited_ && count > max_args_)
				return false;
			return true;
		}

		double apply(const VectorN<double>& args) const {
			if (!accepts(args.size())) {
				throw std::invalid_argument(
					"Function '" + name_ + "': invalid argument count");
			}
			return fn_(args);
		}
	};

	// Таблица встроенных и пользовательских функций.
	class FunctionTable {
	private:
		VectorN<FunctionInfo> functions_;

	public:
		// Регистрирует стандартный набор математических функций.
		FunctionTable() {
			addFixed("sin", 1, [](const VectorN<double>& a) { return std::sin(a[0]); });
			addFixed("cos", 1, [](const VectorN<double>& a) { return std::cos(a[0]); });
			addFixed("tan", 1, [](const VectorN<double>& a) { return std::tan(a[0]); });
			addFixed("asin", 1, [](const VectorN<double>& a) { return std::asin(a[0]); });
			addFixed("acos", 1, [](const VectorN<double>& a) { return std::acos(a[0]); });
			addFixed("atan", 1, [](const VectorN<double>& a) { return std::atan(a[0]); });
			addFixed("atan2", 2, [](const VectorN<double>& a) { return std::atan2(a[0], a[1]); });
			addFixed("sinh", 1, [](const VectorN<double>& a) { return std::sinh(a[0]); });
			addFixed("cosh", 1, [](const VectorN<double>& a) { return std::cosh(a[0]); });
			addFixed("tanh", 1, [](const VectorN<double>& a) { return std::tanh(a[0]); });

			addFixed("sqrt", 1, [](const VectorN<double>& a) { return std::sqrt(a[0]); });
			addFixed("cbrt", 1, [](const VectorN<double>& a) { return std::cbrt(a[0]); });
			addFixed("abs", 1, [](const VectorN<double>& a) { return std::fabs(a[0]); });
			addFixed("exp", 1, [](const VectorN<double>& a) { return std::exp(a[0]); });
			addFixed("ln", 1, [](const VectorN<double>& a) { return std::log(a[0]); });
			addRanged("log", 1, 2, [](const VectorN<double>& a) {
				if (a.size() == 1)
					return std::log(a[0]);
				return std::log(a[0]) / std::log(a[1]);
			});
			addFixed("log10", 1, [](const VectorN<double>& a) { return std::log10(a[0]); });
			addFixed("log2", 1, [](const VectorN<double>& a) { return std::log2(a[0]); });
			addFixed("floor", 1, [](const VectorN<double>& a) { return std::floor(a[0]); });
			addFixed("ceil", 1, [](const VectorN<double>& a) { return std::ceil(a[0]); });
			addFixed("round", 1, [](const VectorN<double>& a) { return std::round(a[0]); });
			addFixed("trunc", 1, [](const VectorN<double>& a) { return std::trunc(a[0]); });
			addFixed("sign", 1, [](const VectorN<double>& a) {
				if (a[0] > 0.0) return 1.0;
				if (a[0] < 0.0) return -1.0;
				return 0.0;
			});
			addFixed("pow", 2, [](const VectorN<double>& a) {
				return std::pow(a[0], a[1]);
			});
			addFixed("hypot", 2, [](const VectorN<double>& a) {
				return std::hypot(a[0], a[1]);
			});
			addFixed("clamp", 3, [](const VectorN<double>& a) {
				if (a[1] > a[2])
					throw std::domain_error("Function 'clamp': lower bound is greater than upper bound");
				if (a[0] < a[1]) return a[1];
				if (a[0] > a[2]) return a[2];
				return a[0];
			});

			// Функции с произвольным числом аргументов.
			addVariadic("min", 1, [](const VectorN<double>& a) {
				double result = a[0];
				for (size_t i = 1; i < a.size(); ++i)
					if (a[i] < result) result = a[i];
				return result;
			});
			addVariadic("max", 1, [](const VectorN<double>& a) {
				double result = a[0];
				for (size_t i = 1; i < a.size(); ++i)
					if (a[i] > result) result = a[i];
				return result;
			});
			addVariadic("sum", 1, [](const VectorN<double>& a) {
				double result = 0.0;
				for (size_t i = 0; i < a.size(); ++i)
					result += a[i];
				return result;
			});
			addVariadic("avg", 1, [](const VectorN<double>& a) {
				double result = 0.0;
				for (size_t i = 0; i < a.size(); ++i)
					result += a[i];
				return result / static_cast<double>(a.size());
			});

			// Условная функция: if(условие, если_истина, если_ложь).
			addFixed("if", 3, [](const VectorN<double>& a) {
				return a[0] != 0.0 ? a[1] : a[2];
			});
		}

		// Добавляет или заменяет функцию с тем же именем.
		void add(const FunctionInfo& fn) {
			for (size_t i = 0; i < functions_.size(); ++i) {
				if (functions_[i].name() == fn.name()) {
					functions_[i] = fn;
					return;
				}
			}
			functions_.push_back(fn);
		}

		void addFixed(const std::string& name, size_t arity,
			FunctionInfo::Function fn) {
			add(FunctionInfo::fixed(name, arity, fn));
		}

		void addVariadic(const std::string& name, size_t min_args,
			FunctionInfo::Function fn) {
			add(FunctionInfo::variadic(name, min_args, fn));
		}

		void addRanged(const std::string& name, size_t min_args, size_t max_args,
			FunctionInfo::Function fn) {
			add(FunctionInfo::ranged(name, min_args, max_args, fn));
		}

		const FunctionInfo* find(const std::string& name) const {
			for (size_t i = 0; i < functions_.size(); ++i) {
				if (functions_[i].name() == name)
					return &functions_[i];
			}
			return nullptr;
		}

		const VectorN<FunctionInfo>& functions() const noexcept {
			return functions_;
		}

		size_t size() const noexcept {
			return functions_.size();
		}
	};

} // namespace std_plus
