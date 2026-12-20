#pragma once
#include "Operator.h"
#include "Token.h"
#include "VectorN.h"
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Лексер разбивает входную строку на поток токенов.
	// Распознаёт числа (целые, дробные, с экспонентой), идентификаторы
	// переменных, скобки и операторы, зарегистрированные в OperatorTable.
	class Lexer {
	private:
		const OperatorTable& operators_;

		static bool isDigit(char c) noexcept {
			return std::isdigit(static_cast<unsigned char>(c)) != 0;
		}
		static bool isIdentifierStart(char c) noexcept {
			unsigned char uc = static_cast<unsigned char>(c);
			return std::isalpha(uc) != 0 || c == '_';
		}
		static bool isIdentifierPart(char c) noexcept {
			unsigned char uc = static_cast<unsigned char>(c);
			return std::isalnum(uc) != 0 || c == '_';
		}

		// Считывает число, начиная с текущей позиции pos, и сдвигает pos.
		Token readNumber(const std::string& input, size_t& pos) const {
			size_t start = pos;
			bool has_digits = false;

			while (pos < input.size() && isDigit(input[pos])) {
				++pos;
				has_digits = true;
			}
			if (pos < input.size() && input[pos] == '.') {
				++pos;
				while (pos < input.size() && isDigit(input[pos])) {
					++pos;
					has_digits = true;
				}
			}
			if (!has_digits) {
				throw std::runtime_error("Translator: invalid number");
			}

			// Опциональная экспонента: 1e3, 2.5E-2.
			if (pos < input.size() && (input[pos] == 'e' || input[pos] == 'E')) {
				++pos;
				if (pos < input.size() && (input[pos] == '+' || input[pos] == '-'))
					++pos;
				size_t exponent_start = pos;
				while (pos < input.size() && isDigit(input[pos]))
					++pos;
				if (pos == exponent_start) {
					throw std::runtime_error(
						"Translator: invalid exponent in number");
				}
			}

			std::string lexeme = input.substr(start, pos - start);
			double value = 0.0;
			try {
				size_t consumed = 0;
				value = std::stod(lexeme, &consumed);
				if (consumed != lexeme.size())
					throw std::invalid_argument("trailing characters");
			}
			catch (const std::exception&) {
				throw std::runtime_error(
					"Translator: invalid number '" + lexeme + "'");
			}
			return Token::makeNumber(value, lexeme);
		}

		// Считывает идентификатор переменной, начиная с текущей позиции pos.
		Token readIdentifier(const std::string& input, size_t& pos) const {
			size_t start = pos;
			++pos;
			while (pos < input.size() && isIdentifierPart(input[pos]))
				++pos;
			return Token::makeIdentifier(input.substr(start, pos - start));
		}

	public:
		explicit Lexer(const OperatorTable& operators) : operators_(operators) {}

		// Проверяет, является ли строка корректным именем переменной.
		static bool isValidIdentifier(const std::string& name) {
			if (name.empty())
				return false;
			if (!isIdentifierStart(name[0]))
				return false;
			for (size_t i = 1; i < name.size(); ++i) {
				if (!isIdentifierPart(name[i]))
					return false;
			}
			return true;
		}

		// Преобразует входную строку в вектор токенов.
		VectorN<Token> tokenize(const std::string& input) const {
			VectorN<Token> tokens;
			size_t pos = 0;

			while (pos < input.size()) {
				char c = input[pos];

				if (std::isspace(static_cast<unsigned char>(c)) != 0) {
					++pos;
					continue;
				}

				if (isDigit(c) || (c == '.' && pos + 1 < input.size() &&
					isDigit(input[pos + 1]))) {
					tokens.push_back(readNumber(input, pos));
				}
				else if (isIdentifierStart(c)) {
					tokens.push_back(readIdentifier(input, pos));
				}
				else if (c == '(') {
					tokens.push_back(Token::makeLeftParen());
					++pos;
				}
				else if (c == ')') {
					tokens.push_back(Token::makeRightParen());
					++pos;
				}
				else if (c == ',') {
					tokens.push_back(Token::makeComma());
					++pos;
				}
				else {
					size_t matched_length = 0;
					const OperatorInfo* op =
						operators_.matchOperator(input, pos, matched_length);
					if (op == nullptr || matched_length == 0) {
						throw std::runtime_error(
							std::string("Translator: invalid character '") + c + "'");
					}
					tokens.push_back(Token::makeOperator(op->symbol()));
					pos += matched_length;
				}
			}

			return tokens;
		}
	};

} // namespace std_plus
