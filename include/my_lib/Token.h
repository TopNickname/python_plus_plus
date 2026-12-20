#pragma once
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>

namespace std_plus {

	// Тип лексемы, полученной от лексера и обработанной парсером.
	enum class TokenType {
		Number,      // числовой литерал
		Identifier,  // имя переменной
		Operator,    // оператор (унарный или бинарный)
		Function,    // вызов функции (после свёртки аргументов)
		LeftParen,   // открывающая скобка
		RightParen,  // закрывающая скобка
		Comma        // разделитель аргументов функции
	};

	// Арность оператора: сколько операндов он потребляет.
	enum class Arity {
		None = 0,
		Unary = 1,
		Binary = 2
	};

	// Токен — единица входного и выходного потока транслятора.
	class Token {
	private:
		TokenType type_;
		std::string lexeme_;
		double value_;
		Arity arity_;
		size_t arg_count_;

		Token(TokenType type, const std::string& lexeme, double value, Arity arity,
			size_t arg_count = 0)
			: type_(type), lexeme_(lexeme), value_(value), arity_(arity),
			arg_count_(arg_count) {}

	public:
		// Фабрики токенов.
		static Token makeNumber(double value, const std::string& lexeme = "") {
			return Token(TokenType::Number, lexeme, value, Arity::None);
		}
		static Token makeIdentifier(const std::string& name) {
			return Token(TokenType::Identifier, name, 0.0, Arity::None);
		}
		static Token makeOperator(const std::string& symbol, Arity arity = Arity::None) {
			return Token(TokenType::Operator, symbol, 0.0, arity);
		}
		static Token makeFunction(const std::string& name, size_t arg_count) {
			return Token(TokenType::Function, name, 0.0, Arity::None, arg_count);
		}
		static Token makeLeftParen() {
			return Token(TokenType::LeftParen, "(", 0.0, Arity::None);
		}
		static Token makeRightParen() {
			return Token(TokenType::RightParen, ")", 0.0, Arity::None);
		}
		static Token makeComma() {
			return Token(TokenType::Comma, ",", 0.0, Arity::None);
		}

		TokenType type() const noexcept { return type_; }
		const std::string& lexeme() const noexcept { return lexeme_; }
		double value() const noexcept { return value_; }
		Arity arity() const noexcept { return arity_; }
		size_t argCount() const noexcept { return arg_count_; }

		bool isNumber() const noexcept { return type_ == TokenType::Number; }
		bool isIdentifier() const noexcept { return type_ == TokenType::Identifier; }
		bool isOperator() const noexcept { return type_ == TokenType::Operator; }
		bool isFunction() const noexcept { return type_ == TokenType::Function; }
		bool isUnaryOperator() const noexcept {
			return isOperator() && arity_ == Arity::Unary;
		}
		bool isBinaryOperator() const noexcept {
			return isOperator() && arity_ == Arity::Binary;
		}
		bool isLeftParen() const noexcept { return type_ == TokenType::LeftParen; }
		bool isRightParen() const noexcept { return type_ == TokenType::RightParen; }
		bool isComma() const noexcept { return type_ == TokenType::Comma; }

		// Строковое представление токена для RPN и отладки:
		// унарные операторы — с префиксом "u", функции — с "/<арность>".
		std::string toString() const {
			switch (type_) {
			case TokenType::Number: {
				std::ostringstream out;
				out << std::setprecision(15) << value_;
				return out.str();
			}
			case TokenType::Identifier:
				return lexeme_;
			case TokenType::Operator:
				if (arity_ == Arity::Unary) {
					return "u" + lexeme_;
				}
				return lexeme_;
			case TokenType::Function:
				return lexeme_ + "/" + std::to_string(arg_count_);
			case TokenType::LeftParen:
				return "(";
			case TokenType::RightParen:
				return ")";
			case TokenType::Comma:
				return ",";
			}
			return "";
		}

		bool operator==(const Token& other) const {
			return type_ == other.type_ &&
				lexeme_ == other.lexeme_ &&
				value_ == other.value_ &&
				arity_ == other.arity_ &&
				arg_count_ == other.arg_count_;
		}
		bool operator!=(const Token& other) const {
			return !(*this == other);
		}
	};

	inline std::ostream& operator<<(std::ostream& os, const Token& token) {
		os << token.toString();
		return os;
	}

} // namespace std_plus
