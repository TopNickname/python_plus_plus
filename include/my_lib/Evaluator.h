#pragma once
#include "Function.h"
#include "Hash.h"
#include "Operator.h"
#include "Token.h"
#include "VectorN.h"
#include "queue.h"
#include "stack.h"
#include <cstddef>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Вычислитель RPN: строит дерево выражения и вычисляет его.
	// Поддерживает ленивый if и короткое замыкание &&/||.
	class Evaluator {
	private:
		struct Node {
			enum class Kind {
				Number,
				Identifier,
				Unary,
				Binary,
				Call
			};

			Kind kind;
			double number = 0.0;
			std::string name;
			Arity arity = Arity::None;
			Node* left = nullptr;
			Node* right = nullptr;
			VectorN<Node*> args;

			explicit Node(Kind k) : kind(k) {}
		};

		const OperatorTable& operators_;
		const FunctionTable& functions_;
		const HashTable<std::string, double>& variables_;

		static Node* createNode(VectorN<Node*>& pool, Node::Kind kind) {
			Node* node = new Node(kind);
			try {
				pool.push_back(node);
			}
			catch (...) {
				delete node;
				throw;
			}
			return node;
		}

		double evaluateNode(const Node* node) const {
			switch (node->kind) {
			case Node::Kind::Number:
				return node->number;

			case Node::Kind::Identifier:
				if (!variables_.contains(node->name)) {
					throw std::runtime_error(
						"Translator: undefined variable '" + node->name + "'");
				}
				return variables_.at(node->name);

			case Node::Kind::Unary: {
				const OperatorInfo* info =
					operators_.find(node->name, node->arity);
				if (info == nullptr) {
					throw std::logic_error(
						"Translator: unknown operator '" + node->name + "'");
				}
				return info->applyUnary(evaluateNode(node->left));
			}

			case Node::Kind::Binary: {
				const OperatorInfo* info =
					operators_.find(node->name, node->arity);
				if (info == nullptr) {
					throw std::logic_error(
						"Translator: unknown operator '" + node->name + "'");
				}

				// Короткое замыкание логических операторов.
				if (node->name == "&&") {
					double left = evaluateNode(node->left);
					if (left == 0.0)
						return 0.0;
					return evaluateNode(node->right) != 0.0 ? 1.0 : 0.0;
				}
				if (node->name == "||") {
					double left = evaluateNode(node->left);
					if (left != 0.0)
						return 1.0;
					return evaluateNode(node->right) != 0.0 ? 1.0 : 0.0;
				}

				double left = evaluateNode(node->left);
				double right = evaluateNode(node->right);
				return info->applyBinary(left, right);
			}

			case Node::Kind::Call: {
				const FunctionInfo* info = functions_.find(node->name);
				if (info == nullptr) {
					throw std::logic_error(
						"Translator: unknown function '" + node->name + "'");
				}

				// Ленивый if: вычисляется условие и только выбранная ветвь.
				if (node->name == "if" && node->args.size() == 3) {
					double condition = evaluateNode(node->args[0]);
					return condition != 0.0
						? evaluateNode(node->args[1])
						: evaluateNode(node->args[2]);
				}

				VectorN<double> args(node->args.size());
				for (size_t i = 0; i < node->args.size(); ++i)
					args[i] = evaluateNode(node->args[i]);
				return info->apply(args);
			}
			}

			throw std::logic_error("Translator: invalid expression node");
		}

	public:
		Evaluator(const OperatorTable& operators, const FunctionTable& functions,
			const HashTable<std::string, double>& variables)
			: operators_(operators), functions_(functions), variables_(variables) {}

		// Вычисляет выражение в RPN. Очередь передаётся по значению и
		// потребляется в процессе вычисления.
		double evaluate(Queue<Token> rpn) const {
			VectorN<Node*> pool;
			struct PoolGuard {
				VectorN<Node*>& nodes;
				~PoolGuard() {
					for (size_t i = 0; i < nodes.size(); ++i)
						delete nodes[i];
				}
			} guard{ pool };

			Stack<Node*> stack;

			while (!rpn.empty()) {
				Token token = rpn.front();
				rpn.pop();

				switch (token.type()) {
				case TokenType::Number: {
					Node* node = createNode(pool, Node::Kind::Number);
					node->number = token.value();
					stack.push(node);
					break;
				}

				case TokenType::Identifier: {
					Node* node = createNode(pool, Node::Kind::Identifier);
					node->name = token.lexeme();
					stack.push(node);
					break;
				}

				case TokenType::Operator: {
					const OperatorInfo* info =
						operators_.find(token.lexeme(), token.arity());
					if (info == nullptr) {
						throw std::logic_error(
							"Translator: unknown operator '" +
							token.lexeme() + "'");
					}

					Node* node = createNode(pool, info->isUnary()
						? Node::Kind::Unary
						: Node::Kind::Binary);
					node->name = token.lexeme();
					node->arity = token.arity();

					if (info->isUnary()) {
						if (stack.size() < 1) {
							throw std::runtime_error(
								"Translator: not enough operands for '" +
								token.lexeme() + "'");
						}
						node->left = stack.top();
						stack.pop();
					}
					else {
						if (stack.size() < 2) {
							throw std::runtime_error(
								"Translator: not enough operands for '" +
								token.lexeme() + "'");
						}
						node->right = stack.top();
						stack.pop();
						node->left = stack.top();
						stack.pop();
					}
					stack.push(node);
					break;
				}

				case TokenType::Function: {
					const FunctionInfo* info = functions_.find(token.lexeme());
					if (info == nullptr) {
						throw std::logic_error(
							"Translator: unknown function '" +
							token.lexeme() + "'");
					}
					if (stack.size() < token.argCount()) {
						throw std::runtime_error(
							"Translator: not enough arguments for function '" +
							token.lexeme() + "'");
					}

					Node* node = createNode(pool, Node::Kind::Call);
					node->name = token.lexeme();
					node->args = VectorN<Node*>(token.argCount());
					for (size_t i = token.argCount(); i > 0; --i) {
						node->args[i - 1] = stack.top();
						stack.pop();
					}
					stack.push(node);
					break;
				}

				case TokenType::LeftParen:
				case TokenType::RightParen:
				case TokenType::Comma:
					throw std::logic_error(
						"Translator: service token must not appear in RPN");
				}
			}

			if (stack.size() != 1) {
				throw std::runtime_error(
					"Translator: invalid RPN expression");
			}
			return evaluateNode(stack.top());
		}
	};

} // namespace std_plus
