#pragma once
#include "Function.h"
#include "Operator.h"
#include "Token.h"
#include "VectorN.h"
#include "queue.h"
#include "stack.h"
#include <stdexcept>
#include <string>

namespace std_plus {

	// Парсер преобразует токены в RPN (shunting-yard):
	// унарные и бинарные операторы, вызовы функций, скобки и запятые.
	class Parser {
	private:
		const OperatorTable& operators_;
		const FunctionTable& functions_;

		// Контекст открытой скобки. Для вызова функции хранит её имя и
		// количество уже встреченных запятых (аргументов на единицу больше).
		struct ParenContext {
			bool is_call;
			std::string function_name;
			size_t separator_count;

			ParenContext(bool call, const std::string& name)
				: is_call(call), function_name(name), separator_count(0) {}
		};

		// Выталкивает из стека операторы, которые должны выполниться до current.
		void popHigherOrEqual(Stack<Token>& op_stack, Queue<Token>& output,
			const OperatorInfo& current) const {
			while (!op_stack.empty()) {
				const Token& top = op_stack.top();
				if (top.isLeftParen())
					break;

				const OperatorInfo* top_info = operators_.find(top.lexeme(), top.arity());
				if (top_info == nullptr) {
					throw std::logic_error(
						"Translator: unknown operator in parser stack");
				}

				bool should_pop =
					top_info->precedence() > current.precedence() ||
					(top_info->precedence() == current.precedence() &&
						current.associativity() == Associativity::Left);
				if (!should_pop)
					break;

				output.push(top);
				op_stack.pop();
			}
		}

		// Переносит операторы из стека в выход до ближайшей открывающей скобки.
		void popUntilLeftParen(Stack<Token>& op_stack, Queue<Token>& output) const {
			while (!op_stack.empty() && !op_stack.top().isLeftParen()) {
				output.push(op_stack.top());
				op_stack.pop();
			}
		}

	public:
		Parser(const OperatorTable& operators, const FunctionTable& functions)
			: operators_(operators), functions_(functions) {}

		// Строит очередь токенов в порядке RPN.
		// Бросает std::runtime_error при синтаксической ошибке.
		Queue<Token> parse(const VectorN<Token>& tokens) const {
			Queue<Token> output;
			Stack<Token> op_stack;
			Stack<ParenContext> contexts;

			// true, когда на текущей позиции ожидается операнд
			// (начало выражения, после оператора, запятой или открывающей скобки).
			bool expect_operand = true;

			for (size_t i = 0; i < tokens.size(); ++i) {
				const Token& token = tokens[i];

				switch (token.type()) {
				case TokenType::Number:
					if (!expect_operand) {
						throw std::runtime_error(
							"Translator: missing operator before '" +
							token.toString() + "'");
					}
					output.push(token);
					expect_operand = false;
					break;

				case TokenType::Identifier: {
					bool is_call = i + 1 < tokens.size() &&
						tokens[i + 1].isLeftParen();

					if (!expect_operand) {
						throw std::runtime_error(
							"Translator: missing operator before '" +
							token.lexeme() + "'");
					}

					if (!is_call) {
						output.push(token);
						expect_operand = false;
						break;
					}

					// Вызов функции: имя уже проверено по таблице функций.
					if (functions_.find(token.lexeme()) == nullptr) {
						throw std::runtime_error(
							"Translator: unknown function '" +
							token.lexeme() + "'");
					}

					// На стек кладём функцию, затем её открывающую скобку.
					op_stack.push(Token::makeFunction(token.lexeme(), 0));
					op_stack.push(Token::makeLeftParen());
					contexts.push(ParenContext(true, token.lexeme()));
					expect_operand = true;
					++i;   // пропускаем '('
					break;
				}

				case TokenType::LeftParen:
					if (!expect_operand) {
						throw std::runtime_error(
							"Translator: missing operator before '('");
					}
					op_stack.push(token);
					contexts.push(ParenContext(false, ""));
					expect_operand = true;
					break;

				case TokenType::Comma:
					if (expect_operand) {
						throw std::runtime_error(
							"Translator: unexpected comma");
					}
					if (contexts.empty() || !contexts.top().is_call) {
						throw std::runtime_error(
							"Translator: comma outside function arguments");
					}

					// Завершаем RPN текущего аргумента.
					popUntilLeftParen(op_stack, output);
					++contexts.top().separator_count;
					expect_operand = true;
					break;

				case TokenType::RightParen: {
					if (expect_operand) {
						throw std::runtime_error(
							"Translator: empty parentheses or missing operand");
					}
					if (contexts.empty()) {
						throw std::runtime_error(
							"Translator: mismatched closing parenthesis");
					}

					popUntilLeftParen(op_stack, output);
					if (op_stack.empty() || !op_stack.top().isLeftParen()) {
						throw std::runtime_error(
							"Translator: mismatched closing parenthesis");
					}
					op_stack.pop();   // убираем открывающую скобку

					ParenContext context = contexts.top();
					contexts.pop();

					if (context.is_call) {
						if (op_stack.empty() || !op_stack.top().isFunction()) {
							throw std::logic_error(
								"Translator: function token missing in parser stack");
						}
						Token function_token = op_stack.top();
						op_stack.pop();

						size_t arg_count = context.separator_count + 1;
						const FunctionInfo* info =
							functions_.find(function_token.lexeme());
						if (info == nullptr) {
							throw std::logic_error(
								"Translator: unknown function in parser stack");
						}
						if (!info->accepts(arg_count)) {
							throw std::runtime_error(
								"Translator: function '" +
								function_token.lexeme() + "' does not accept " +
								std::to_string(arg_count) + " argument(s)");
						}
						output.push(Token::makeFunction(
							function_token.lexeme(), arg_count));
					}

					expect_operand = false;
					break;
				}

				case TokenType::Operator: {
					Arity arity = expect_operand ? Arity::Unary : Arity::Binary;
					const OperatorInfo* info = operators_.find(token.lexeme(), arity);
					if (info == nullptr) {
						if (arity == Arity::Unary) {
							throw std::runtime_error(
								"Translator: operator '" + token.lexeme() +
								"' cannot be unary");
						}
						throw std::runtime_error(
							"Translator: operator '" + token.lexeme() +
							"' cannot be binary");
					}

					Token applied = Token::makeOperator(info->symbol(), info->arity());
					if (info->isUnary()) {
						// Префиксный оператор не выталкивает ожидающие бинарные
						// операторы (2 ** -3, -2 ** 2).
						op_stack.push(applied);
					}
					else {
						popHigherOrEqual(op_stack, output, *info);
						op_stack.push(applied);
					}
					expect_operand = true;
					break;
				}

				case TokenType::Function:
					throw std::logic_error(
						"Translator: function token must not appear in source stream");
				}
			}

			if (tokens.empty()) {
				throw std::runtime_error("Translator: empty expression");
			}
			if (expect_operand) {
				throw std::runtime_error(
					"Translator: expression ends with an operator");
			}
			if (!contexts.empty()) {
				throw std::runtime_error(
					"Translator: mismatched opening parenthesis");
			}

			// Переносим оставшиеся операторы в выходную очередь.
			while (!op_stack.empty()) {
				Token top = op_stack.top();
				op_stack.pop();
				if (top.isLeftParen()) {
					throw std::runtime_error(
						"Translator: mismatched opening parenthesis");
				}
				output.push(top);
			}

			return output;
		}
	};

} // namespace std_plus
