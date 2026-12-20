#pragma once
#include "Hash.h"
#include "Token.h"
#include "VectorN.h"
#include <cstddef>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Таблица макросов: константы (PI = 3.14) и функции
	// (square(x) = x * x). Подстановка выполняется на уровне токенов.
	class MacroTable {
	public:
		// Описание одного макроса.
		class Definition {
		private:
			std::string name_;
			VectorN<std::string> parameters_;
			VectorN<Token> body_;

		public:
			Definition(const std::string& name,
				const VectorN<std::string>& parameters,
				const VectorN<Token>& body)
				: name_(name), parameters_(parameters), body_(body) {}

			const std::string& name() const noexcept { return name_; }
			const VectorN<std::string>& parameters() const noexcept {
				return parameters_;
			}
			const VectorN<Token>& body() const noexcept { return body_; }
			bool isFunctionLike() const noexcept { return !parameters_.empty(); }

			// Строка вида "name" или "name(a, b)".
			std::string signatureString() const {
				std::string result = name_;
				if (!parameters_.empty()) {
					result += "(";
					for (size_t i = 0; i < parameters_.size(); ++i) {
						if (i != 0)
							result += ", ";
						result += parameters_[i];
					}
					result += ")";
				}
				return result;
			}

			// Тело макроса в виде строки токенов.
			std::string bodyString() const {
				std::string result;
				for (size_t i = 0; i < body_.size(); ++i) {
					if (i != 0)
						result += " ";
					result += body_[i].toString();
				}
				return result;
			}

			std::string toString() const {
				return signatureString() + " = " + bodyString();
			}
		};

	private:
		HashTable<std::string, Definition> definitions_;

		static void appendTokens(VectorN<Token>& destination,
			const VectorN<Token>& source) {
			for (size_t i = 0; i < source.size(); ++i)
				destination.push_back(source[i]);
		}

		static bool isActive(const VectorN<std::string>& active,
			const std::string& name) {
			return active.find(name) >= 0;
		}

		// Разбирает список аргументов вызова макроса.
		// open_paren — индекс открывающей скобки; возвращает индекс после закрывающей.
		static size_t parseArguments(const VectorN<Token>& tokens,
			size_t open_paren, VectorN<VectorN<Token>>& arguments,
			const std::string& macro_name) {
			VectorN<Token> current;
			size_t depth = 0;
			size_t pos = open_paren + 1;
			bool closed = false;

			while (pos < tokens.size()) {
				const Token& token = tokens[pos];

				if (token.isLeftParen()) {
					++depth;
					current.push_back(token);
				}
				else if (token.isRightParen()) {
					if (depth == 0) {
						arguments.push_back(current);
						closed = true;
						++pos;
						break;
					}
					--depth;
					current.push_back(token);
				}
				else if (token.isComma() && depth == 0) {
					arguments.push_back(current);
					current = VectorN<Token>();
				}
				else {
					current.push_back(token);
				}
				++pos;
			}

			if (!closed) {
				throw std::runtime_error(
					"Macro '" + macro_name + "': missing closing parenthesis");
			}
			return pos;
		}

		VectorN<Token> expandRecursive(const VectorN<Token>& tokens,
			VectorN<std::string>& active) const {
			VectorN<Token> result;
			size_t i = 0;

			while (i < tokens.size()) {
				const Token& token = tokens[i];

				if (token.isIdentifier()) {
					const Definition* definition = find(token.lexeme());
					if (definition != nullptr) {
						if (isActive(active, definition->name())) {
							throw std::runtime_error(
								"Macro '" + definition->name() +
								"': recursive expansion");
						}

						if (definition->isFunctionLike()) {
							if (i + 1 >= tokens.size() ||
								!tokens[i + 1].isLeftParen()) {
								throw std::runtime_error(
									"Macro '" + definition->name() +
									"': expected '(' after macro name");
							}

							VectorN<VectorN<Token>> raw_arguments;
							size_t next_pos = parseArguments(
								tokens, i + 1, raw_arguments, definition->name());

							if (raw_arguments.size() !=
								definition->parameters().size()) {
								throw std::runtime_error(
									"Macro '" + definition->name() +
									"': expected " +
									std::to_string(definition->parameters().size()) +
									" argument(s), got " +
									std::to_string(raw_arguments.size()));
							}

							// Сначала раскрываем макросы внутри аргументов,
							// затем подставляем их в тело.
							for (size_t a = 0; a < raw_arguments.size(); ++a) {
								if (raw_arguments[a].empty()) {
									throw std::runtime_error(
										"Macro '" + definition->name() +
										"': empty argument");
								}
								raw_arguments[a] =
									expandRecursive(raw_arguments[a], active);
							}

							VectorN<Token> substituted;
							for (size_t b = 0; b < definition->body().size(); ++b) {
								const Token& body_token = definition->body()[b];
								long long parameter_index = -1;
								if (body_token.isIdentifier()) {
									parameter_index = definition->parameters().find(
										body_token.lexeme());
								}

								if (parameter_index >= 0) {
									// Скобки сохраняют приоритет аргумента.
									substituted.push_back(Token::makeLeftParen());
									appendTokens(substituted,
										raw_arguments[static_cast<size_t>(parameter_index)]);
									substituted.push_back(Token::makeRightParen());
								}
								else {
									substituted.push_back(body_token);
								}
							}

							active.push_back(definition->name());
							VectorN<Token> expanded =
								expandRecursive(substituted, active);
							active.pop_back();

							appendTokens(result, expanded);
							i = next_pos;
						}
						else {
							active.push_back(definition->name());
							VectorN<Token> expanded =
								expandRecursive(definition->body(), active);
							active.pop_back();

							appendTokens(result, expanded);
							++i;
						}
						continue;
					}
				}

				result.push_back(token);
				++i;
			}

			return result;
		}

	public:
		// Добавляет или заменяет макрос с тем же именем.
		void add(const Definition& definition) {
			definitions_.add(definition.name(), definition);
		}

		bool contains(const std::string& name) const {
			return definitions_.contains(name);
		}

		const Definition* find(const std::string& name) const {
			if (!definitions_.contains(name))
				return nullptr;
			return &definitions_.at(name);
		}

		bool erase(const std::string& name) {
			return definitions_.erase(name);
		}

		void clear() {
			definitions_.clear();
		}

		size_t size() const noexcept { return definitions_.size(); }
		bool empty() const noexcept { return definitions_.empty(); }

		const HashTable<std::string, Definition>& definitions() const noexcept {
			return definitions_;
		}

		// Раскрывает все макросы в потоке токенов.
		VectorN<Token> expand(const VectorN<Token>& tokens) const {
			VectorN<std::string> active;
			return expandRecursive(tokens, active);
		}
	};

} // namespace std_plus
