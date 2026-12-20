#pragma once
#include "Evaluator.h"
#include "Function.h"
#include "Hash.h"
#include "Lexer.h"
#include "Macro.h"
#include "Operator.h"
#include "Parser.h"
#include "Token.h"
#include "VectorN.h"
#include "queue.h"
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace std_plus {

	// Фасад транслятора: лексер, макросы, парсер, вычислитель и таблицы.
	class Translator {
	private:
		OperatorTable operators_;
		FunctionTable functions_;
		MacroTable macros_;
		HashTable<std::string, double> variables_;

		static std::string trim(const std::string& s) {
			size_t begin = 0;
			while (begin < s.size() &&
				std::isspace(static_cast<unsigned char>(s[begin])) != 0)
				++begin;
			size_t end = s.size();
			while (end > begin &&
				std::isspace(static_cast<unsigned char>(s[end - 1])) != 0)
				--end;
			return s.substr(begin, end - begin);
		}

		void validateVariableName(const std::string& name) const {
			if (!Lexer::isValidIdentifier(name)) {
				throw std::invalid_argument(
					"Translator: invalid variable name '" + name + "'");
			}
		}

	public:
		// Создаёт транслятор со стандартными таблицами операторов и функций.
		Translator() = default;

		// Создаёт транслятор с пользовательской таблицей операторов.
		explicit Translator(const OperatorTable& operators)
			: operators_(operators) {}

		// Доступ к таблицам (только для чтения).
		const OperatorTable& operators() const noexcept { return operators_; }
		const FunctionTable& functions() const noexcept { return functions_; }
		const MacroTable& macros() const noexcept { return macros_; }

		// Разбивает выражение на токены без раскрытия макросов.
		VectorN<Token> tokenize(const std::string& expression) const {
			Lexer lexer(operators_);
			return lexer.tokenize(expression);
		}

		// Переводит выражение в обратную польскую запись,
		// предварительно раскрыв макросы.
		Queue<Token> toRpn(const std::string& expression) const {
			Lexer lexer(operators_);
			Parser parser(operators_, functions_);

			VectorN<Token> tokens = lexer.tokenize(expression);
			tokens = macros_.expand(tokens);
			return parser.parse(tokens);
		}

		// Возвращает RPN в виде строки (токены через пробел).
		std::string toRpnString(const std::string& expression) const {
			Queue<Token> rpn = toRpn(expression);
			std::string result;
			bool first = true;
			while (!rpn.empty()) {
				if (!first)
					result += ' ';
				result += rpn.front().toString();
				rpn.pop();
				first = false;
			}
			return result;
		}

		// Вычисляет значение выражения.
		double evaluate(const std::string& expression) const {
			Queue<Token> rpn = toRpn(expression);
			Evaluator evaluator(operators_, functions_, variables_);
			return evaluator.evaluate(std::move(rpn));
		}

		// Устанавливает значение переменной.
		void setVariable(const std::string& name, double value) {
			validateVariableName(name);
			variables_.add(name, value);
		}

		// Возвращает значение переменной; бросает исключение, если она не определена.
		double getVariable(const std::string& name) const {
			if (!variables_.contains(name)) {
				throw std::runtime_error(
					"Translator: undefined variable '" + name + "'");
			}
			return variables_.at(name);
		}

		bool hasVariable(const std::string& name) const {
			return variables_.contains(name);
		}

		// Вычисляет выражение и сохраняет результат в переменной name.
		double assign(const std::string& name, const std::string& expression) {
			validateVariableName(name);
			double value = evaluate(expression);
			variables_.add(name, value);
			return value;
		}

		// Удаляет все переменные.
		void clearVariables() {
			variables_.clear();
		}

		// Все переменные.
		const HashTable<std::string, double>& variables() const noexcept {
			return variables_;
		}

		// Определяет макрос. signature — "PI" или "square(x)".
		void defineMacro(const std::string& signature, const std::string& expression) {
			std::string sig = trim(signature);
			if (sig.empty()) {
				throw std::invalid_argument(
					"Translator: empty macro signature");
			}

			std::string name;
			VectorN<std::string> parameters;
			size_t open = sig.find('(');

			if (open == std::string::npos) {
				name = sig;
			}
			else {
				if (sig[sig.size() - 1] != ')') {
					throw std::invalid_argument(
						"Translator: invalid macro signature '" + signature + "'");
				}
				name = trim(sig.substr(0, open));
				std::string parameter_text =
					trim(sig.substr(open + 1, sig.size() - open - 2));
				if (parameter_text.empty()) {
					throw std::invalid_argument(
						"Translator: macro parameter list cannot be empty");
				}

				size_t start = 0;
				while (true) {
					size_t comma = parameter_text.find(',', start);
					std::string parameter = trim(parameter_text.substr(start,
						comma == std::string::npos ? std::string::npos : comma - start));

					if (!Lexer::isValidIdentifier(parameter)) {
						throw std::invalid_argument(
							"Translator: invalid macro parameter '" + parameter + "'");
					}
					if (parameters.find(parameter) >= 0) {
						throw std::invalid_argument(
							"Translator: duplicate macro parameter '" + parameter + "'");
					}
					parameters.push_back(parameter);

					if (comma == std::string::npos)
						break;
					start = comma + 1;
				}
			}

			if (!Lexer::isValidIdentifier(name)) {
				throw std::invalid_argument(
					"Translator: invalid macro name '" + name + "'");
			}

			Lexer lexer(operators_);
			VectorN<Token> body = lexer.tokenize(expression);
			if (body.empty()) {
				throw std::invalid_argument(
					"Translator: empty macro body");
			}

			macros_.add(MacroTable::Definition(name, parameters, body));
		}

		bool hasMacro(const std::string& name) const {
			return macros_.contains(name);
		}

		bool undefineMacro(const std::string& name) {
			return macros_.erase(name);
		}

		void clearMacros() {
			macros_.clear();
		}
	};

} // namespace std_plus
