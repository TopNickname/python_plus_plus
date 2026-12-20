#pragma once
#include "Translator.h"
#include <cctype>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace std_plus {

	// Интерактивная консольная сессия транслятора:
	// разбор команд, присваиваний и форматирование вывода.
	class ConsoleSession {
	private:
		Translator translator_;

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

		static std::string formatNumber(double value) {
			if (value == 0.0)
				return "0";
			std::ostringstream out;
			out << std::setprecision(15) << value;
			return out.str();
		}

		// Ищет одиночный '=' (присваивание), не путая его с ==, <=, >= и !=.
		static size_t findAssignmentOperator(const std::string& line) {
			for (size_t i = 0; i < line.size(); ++i) {
				if (line[i] != '=')
					continue;

				bool part_of_comparison = i > 0 &&
					(line[i - 1] == '<' || line[i - 1] == '>' ||
						line[i - 1] == '!' || line[i - 1] == '=');
				bool starts_double_equals = i + 1 < line.size() &&
					line[i + 1] == '=';
				if (part_of_comparison || starts_double_equals)
					continue;
				return i;
			}
			return std::string::npos;
		}

		static void printHelp(std::ostream& out) {
			out
				<< "Commands:\n"
				<< "  <expression>          evaluate an expression, e.g. 2 + 3 * (4 - 1)\n"
				<< "  <name> = <expression> assign a value to a variable, e.g. x = 2 * 3\n"
				<< "  :rpn <expression>     show reverse Polish notation\n"
				<< "  :vars                 show variable values\n"
				<< "  :clear                remove all variables\n"
				<< "  :macro <signature> = <expression>\n"
				<< "                        define a macro, e.g. :macro square(x) = x * x\n"
				<< "  :macros               show macros\n"
				<< "  :undef <name>         remove a macro\n"
				<< "  :functions            show built-in functions\n"
				<< "  :help                 show this help\n"
				<< "  :quit                 exit\n"
				<< "\n"
				<< "Operators (C++-like precedence):\n"
				<< "  ** (power, right-assoc), unary + - ! ~, * / %, + -,\n"
				<< "  << >>, < <= > >=, == !=, &, ^ (bitwise XOR), |, &&, ||.\n"
				<< "Bitwise operators & | ^ ~ << >> require integer operands.\n"
				<< "Built-in functions: sin, cos, tan, asin, acos, atan, atan2, sinh,\n"
				<< "  cosh, tanh, sqrt, cbrt, abs, exp, ln, log, log10, log2, floor,\n"
				<< "  ceil, round, trunc, sign, pow, hypot, clamp, min, max, sum, avg,\n"
				<< "  if. max/min/sum/avg accept any number of arguments.\n"
				<< "if(condition, then_value, else_value) chooses a value by condition\n"
				<< "and evaluates only the chosen branch.\n";
		}

		void printMacros(std::ostream& out) const {
			if (translator_.macros().empty()) {
				out << "No macros defined.\n";
				return;
			}
			for (const auto& entry : translator_.macros().definitions())
				out << entry.second.toString() << "\n";
		}

		void printFunctions(std::ostream& out) const {
			const auto& functions = translator_.functions().functions();
			if (functions.empty()) {
				out << "No functions defined.\n";
				return;
			}
			for (size_t i = 0; i < functions.size(); ++i) {
				if (i != 0)
					out << ", ";
				out << functions[i].name();
			}
			out << "\n";
		}

		void printVariables(std::ostream& out) const {
			if (translator_.variables().empty()) {
				out << "No variables defined.\n";
				return;
			}
			for (const auto& entry : translator_.variables()) {
				out << entry.first << " = " << formatNumber(entry.second) << "\n";
			}
		}

		// Выполняет команду, начинающуюся с ':'.
		// Возвращает false, если сессию нужно завершить.
		bool executeCommand(const std::string& line, std::ostream& out) {
			std::istringstream stream(line);
			std::string command;
			stream >> command;

			if (command == ":help") {
				printHelp(out);
			}
			else if (command == ":quit" || command == ":exit") {
				return false;
			}
			else if (command == ":vars") {
				printVariables(out);
			}
			else if (command == ":clear") {
				translator_.clearVariables();
				out << "All variables cleared.\n";
			}
			else if (command == ":rpn") {
				std::string expression;
				std::getline(stream, expression);
				expression = trim(expression);
				out << translator_.toRpnString(expression) << "\n";
			}
			else if (command == ":macro") {
				std::string rest;
				std::getline(stream, rest);
				rest = trim(rest);

				size_t assign_pos = rest.find('=');
				if (assign_pos == std::string::npos) {
					throw std::runtime_error(
						"Usage: :macro <name>[(<parameters>)] = <expression>");
				}

				std::string signature = trim(rest.substr(0, assign_pos));
				std::string expression = trim(rest.substr(assign_pos + 1));
				translator_.defineMacro(signature, expression);
				out << "Macro defined: " << signature << "\n";
			}
			else if (command == ":macros") {
				printMacros(out);
			}
			else if (command == ":undef") {
				std::string name;
				stream >> name;
				if (name.empty())
					throw std::runtime_error("Usage: :undef <name>");
				if (translator_.undefineMacro(name))
					out << "Macro removed: " << name << "\n";
				else
					out << "Macro not found: " << name << "\n";
			}
			else if (command == ":functions") {
				printFunctions(out);
			}
			else {
				out << "Unknown command '" << command
					<< "'. Type :help for help.\n";
			}
			return true;
		}

	public:
		ConsoleSession() = default;

		explicit ConsoleSession(const OperatorTable& operators)
			: translator_(operators) {}

		const Translator& translator() const noexcept { return translator_; }
		Translator& translator() noexcept { return translator_; }

		// Обрабатывает одну строку ввода и записывает результат в out.
		// Возвращает false, если сессию нужно завершить.
		bool executeLine(const std::string& raw_line, std::ostream& out) {
			std::string line = trim(raw_line);
			if (line.empty())
				return true;

			try {
				if (line[0] == ':')
					return executeCommand(line, out);

				// Присваивание вида "x = выражение".
				size_t assign_pos = findAssignmentOperator(line);
				if (assign_pos != std::string::npos) {
					std::string name = trim(line.substr(0, assign_pos));
					std::string expression = trim(line.substr(assign_pos + 1));
					double value = translator_.assign(name, expression);
					out << name << " = " << formatNumber(value) << "\n";
				}
				else {
					double value = translator_.evaluate(line);
					out << formatNumber(value) << "\n";
				}
			}
			catch (const std::exception& e) {
				out << "Error: " << e.what() << "\n";
			}
			return true;
		}

		// Запускает цикл чтения команд из in и записи результатов в out.
		void run(std::istream& in, std::ostream& out) {
			out << "Arithmetic expression translator. Type :help for help.\n";

			std::string line;
			while (true) {
				out << "> " << std::flush;
				if (!std::getline(in, line)) {
					out << "\n";
					break;
				}
				if (!executeLine(line, out))
					break;
			}
		}
	};

} // namespace std_plus
