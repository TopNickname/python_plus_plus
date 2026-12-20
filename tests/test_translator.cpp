#include <gtest/gtest.h>
#include "my_lib/ConsoleSession.h"
#include "my_lib/Hash.h"
#include "my_lib/Translator.h"

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>

using std_plus::Associativity;
using std_plus::ConsoleSession;
using std_plus::HashSet;
using std_plus::HashTable;
using std_plus::OperatorTable;
using std_plus::Token;
using std_plus::Translator;
using std_plus::VectorN;

TEST(TranslatorTest, BasicArithmetic) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("42"), 42.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1.5 + 2.5"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate(".5 + .25"), 0.75);
    EXPECT_DOUBLE_EQ(translator.evaluate("1e2 + 25"), 125.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 + 3 * 4"), 14.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(2 + 3) * 4"), 20.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 - 3 - 2"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("8 / 4 / 2"), 1.0);
}

TEST(TranslatorTest, UnaryOperators) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("-5"), -5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("+5"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("--5"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 * -3"), -6.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("-(2 + 3)"), -5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 - -3"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("-2 * -3 + +4"), 10.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 / -2"), -5.0);
}

TEST(TranslatorTest, Variables) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("x + 1"), std::runtime_error);
    translator.setVariable("x", 4.0);
    translator.setVariable("y", 2.5);

    EXPECT_TRUE(translator.hasVariable("x"));
    EXPECT_FALSE(translator.hasVariable("z"));
    EXPECT_DOUBLE_EQ(translator.getVariable("x"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("x + y * 2"), 9.0);

    EXPECT_DOUBLE_EQ(translator.assign("x", "x + 1"), 5.0);
    EXPECT_DOUBLE_EQ(translator.getVariable("x"), 5.0);
    EXPECT_EQ(translator.variables().size(), 2u);

    EXPECT_THROW(translator.getVariable("z"), std::runtime_error);
    EXPECT_THROW(translator.setVariable("2bad", 1.0), std::invalid_argument);
    EXPECT_THROW(translator.assign("bad name", "1"), std::invalid_argument);

    translator.clearVariables();
    EXPECT_TRUE(translator.variables().empty());
    EXPECT_THROW(translator.evaluate("x"), std::runtime_error);
}

TEST(TranslatorTest, RpnOutput) {
    Translator translator;

    EXPECT_EQ(translator.toRpnString("2 + 3 * 4"), "2 3 4 * +");
    EXPECT_EQ(translator.toRpnString("(2 + 3) * 4"), "2 3 + 4 *");
    EXPECT_EQ(translator.toRpnString("-2 + 3"), "2 u- 3 +");
    EXPECT_EQ(translator.toRpnString("2 * -3"), "2 3 u- *");
    EXPECT_EQ(translator.toRpnString("--5"), "5 u- u-");
    EXPECT_EQ(translator.toRpnString("x + 1"), "x 1 +");
}

TEST(TranslatorTest, Tokenize) {
    Translator translator;
    VectorN<Token> tokens = translator.tokenize("x1 + 2.5");

    ASSERT_EQ(tokens.size(), 3u);
    EXPECT_TRUE(tokens[0].isIdentifier());
    EXPECT_EQ(tokens[0].lexeme(), "x1");
    EXPECT_TRUE(tokens[1].isOperator());
    EXPECT_EQ(tokens[1].lexeme(), "+");
    EXPECT_TRUE(tokens[2].isNumber());
    EXPECT_DOUBLE_EQ(tokens[2].value(), 2.5);
}

TEST(TranslatorTest, SyntaxErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate(""), std::runtime_error);
    EXPECT_THROW(translator.evaluate("   "), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 +"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("(2 + 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 + 3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("()"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 + * 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2(3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 @ 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1e+"), std::runtime_error);
}

TEST(TranslatorTest, DivisionByZero) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("1 / 0"), std::domain_error);
    EXPECT_THROW(translator.evaluate("1 / (2 - 2)"), std::domain_error);
}

TEST(TranslatorTest, CustomOperators) {
    // Таблица операторов расширяема: добавляем оператор целочисленного
    // деления //, которого нет среди встроенных.
    OperatorTable table;
    table.addBinary("//", 10, Associativity::Left, [](double a, double b) {
        if (b == 0.0)
            throw std::domain_error("integer division by zero");
        return std::floor(a / b);
    });

    Translator translator(table);

    EXPECT_DOUBLE_EQ(translator.evaluate("7 // 2"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("9 // 2 + 1"), 5.0);
    EXPECT_EQ(translator.toRpnString("7 // 2"), "7 2 //");
}

TEST(ConsoleSessionTest, EvaluatesAndPrintsResult) {
    ConsoleSession session;
    std::ostringstream out;

    EXPECT_TRUE(session.executeLine("2 + 3 * 4", out));
    EXPECT_EQ(out.str(), "14\n");
}

TEST(ConsoleSessionTest, AssignmentAndVariables) {
    ConsoleSession session;
    std::ostringstream out;

    EXPECT_TRUE(session.executeLine("x = 2 * (3 + 4)", out));
    EXPECT_EQ(out.str(), "x = 14\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("x + 1", out));
    EXPECT_EQ(out.str(), "15\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":rpn -2 + 3", out));
    EXPECT_EQ(out.str(), "2 u- 3 +\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":vars", out));
    EXPECT_NE(out.str().find("x = 14"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("bad +", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);
}

TEST(ConsoleSessionTest, ClearUnknownCommandAndQuit) {
    ConsoleSession session;
    std::ostringstream out;

    session.executeLine("x = 1", out);
    out.str("");
    out.clear();

    EXPECT_TRUE(session.executeLine(":clear", out));
    EXPECT_FALSE(session.translator().hasVariable("x"));
    EXPECT_EQ(out.str(), "All variables cleared.\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":vars", out));
    EXPECT_EQ(out.str(), "No variables defined.\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":unknown", out));
    EXPECT_NE(out.str().find("Unknown command"), std::string::npos);

    EXPECT_FALSE(session.executeLine(":quit", out));
}

TEST(ConsoleSessionTest, RunReadsUntilQuit) {
    std::istringstream in("2 + 3\nx = 3\nx * 2\n:quit\n2 + 2\n");
    std::ostringstream out;
    ConsoleSession session;

    session.run(in, out);
    std::string text = out.str();
    EXPECT_NE(text.find("Arithmetic expression translator"), std::string::npos);
    EXPECT_NE(text.find("x = 3"), std::string::npos);
    EXPECT_NE(text.find("6"), std::string::npos);
    // После :quit оставшаяся строка "2 + 2" не должна обрабатываться.
    EXPECT_EQ(text.rfind("4"), std::string::npos);
}

TEST(TranslatorTest, PowerAndPrecedence) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** 3"), 8.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** 3 ** 2"), 512.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(2 ** 3) ** 2"), 64.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("-2 ** 2"), -4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** -3"), 0.125);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 * 3 ** 2"), 18.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("3 ** 2 * 2"), 18.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 % 4"), 2.0);
}

TEST(TranslatorTest, BitwiseOperators) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("5 & 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("5 | 2"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("5 ^ 3"), 6.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("~5"), -6.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 << 4"), 16.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("16 >> 2"), 4.0);

    // Приоритеты как в C++: & выше ^, ^ выше |, сдвиги ниже + -.
    EXPECT_DOUBLE_EQ(translator.evaluate("1 | 2 & 4"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("5 ^ 3 & 1"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 | 2 ^ 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 + 2 & 3"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 << 2 + 1"), 8.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("8 >> 1 + 1"), 2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("~2 ** 2"), -5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** 3 ^ 1"), 9.0);
}

TEST(TranslatorTest, BitwiseErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("5 & 2.5"), std::domain_error);
    EXPECT_THROW(translator.evaluate("5 | 2.5"), std::domain_error);
    EXPECT_THROW(translator.evaluate("5 ^ 2.5"), std::domain_error);
    EXPECT_THROW(translator.evaluate("~2.5"), std::domain_error);
    EXPECT_THROW(translator.evaluate("1 << 64"), std::domain_error);
    EXPECT_THROW(translator.evaluate("1 << -1"), std::domain_error);
    EXPECT_THROW(translator.evaluate("1 >> 64"), std::domain_error);
}

TEST(TranslatorTest, BuiltInFunctions) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("sqrt(9)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("abs(-7)"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("exp(0)"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("ln(1)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("log10(1000)"), 3.0);
    EXPECT_NEAR(translator.evaluate("log(8, 2)"), 3.0, 1e-12);
    EXPECT_DOUBLE_EQ(translator.evaluate("floor(2.9)"), 2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("ceil(2.1)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("round(2.5)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("sign(-5)"), -1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("pow(2, 10)"), 1024.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("atan2(1, 1)"),
        std::atan2(1.0, 1.0));
    EXPECT_NEAR(translator.evaluate("sin(0)"), 0.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("cos(0)"), 1.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("sin(asin(0.5))"), 0.5, 1e-12);
    EXPECT_DOUBLE_EQ(translator.evaluate("clamp(10, 0, 5)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("hypot(3, 4)"), 5.0);
}

TEST(TranslatorTest, VariadicFunctions) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("max(1, 5, 3, 9, 2)"), 9.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("min(1.5, -2, 4)"), -2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(7)"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("sum(1, 2, 3, 4)"), 10.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("avg(1, 2, 3, 4)"), 2.5);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(sqrt(16), 2 ** 3, abs(-5))"), 8.0);
}

TEST(TranslatorTest, FunctionErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("sin(1, 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max()"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("foo(1)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max(1, 2"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max(1,)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1, 2"), std::runtime_error);
}

TEST(TranslatorTest, LogicalOperatorsAndIf) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("1 < 2"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 <= 2"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("3 > 4"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("3 >= 4"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 == 2"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 != 2"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 + 2 == 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 < 2 && 3 > 2"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 || 5"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("!0"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("!5"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("!(2 > 3)"), 1.0);

    EXPECT_DOUBLE_EQ(translator.evaluate("if(1, 10, 20)"), 10.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(0, 10, 20)"), 20.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(2 > 3, 1, 2)"), 2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(1, if(0, 2, 3), 4)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(if(0, 1, 5), 3)"), 5.0);

    // Ленивое вычисление: невыбранная ветвь и правый операнд
    // короткого замыкания не должны вычисляться.
    EXPECT_DOUBLE_EQ(translator.evaluate("if(0, 1 / 0, 5)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(1, 5, 1 / 0)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(0, missing, 7)"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 && (1 / 0)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 || (1 / 0)"), 1.0);
}

TEST(TranslatorTest, FunctionRpnOutput) {
    Translator translator;

    EXPECT_EQ(translator.toRpnString("max(1, 2, 3)"), "1 2 3 max/3");
    EXPECT_EQ(translator.toRpnString("if(1, 2, 3)"), "1 2 3 if/3");
    EXPECT_EQ(translator.toRpnString("2 ** 3 ** 2"), "2 3 2 ** **");
    EXPECT_EQ(translator.toRpnString("1 < 2 && 3 > 2"), "1 2 < 3 2 > &&");
}

TEST(TranslatorTest, Macros) {
    Translator translator;

    translator.defineMacro("PI", "3.141592653589793");
    EXPECT_TRUE(translator.hasMacro("PI"));
    EXPECT_NEAR(translator.evaluate("PI"), 3.141592653589793, 1e-15);

    translator.defineMacro("TAU", "2 * PI");
    EXPECT_NEAR(translator.evaluate("TAU"), 6.283185307179586, 1e-15);

    translator.defineMacro("square(x)", "x * x");
    EXPECT_DOUBLE_EQ(translator.evaluate("square(2 + 3)"), 25.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("square(square(2))"), 16.0);

    translator.defineMacro("rect_area(w, h)", "w * h");
    EXPECT_DOUBLE_EQ(translator.evaluate("rect_area(2 + 1, 4)"), 12.0);

    translator.defineMacro("hyp(a, b)", "sqrt(a ** 2 + b ** 2)");
    EXPECT_DOUBLE_EQ(translator.evaluate("hyp(3, 4)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(square(2), 3)"), 4.0);
    EXPECT_EQ(translator.macros().size(), 5u);

    translator.defineMacro("PI", "3");
    EXPECT_DOUBLE_EQ(translator.evaluate("PI"), 3.0);
    EXPECT_TRUE(translator.undefineMacro("TAU"));
    EXPECT_FALSE(translator.undefineMacro("TAU"));

    translator.clearMacros();
    EXPECT_TRUE(translator.macros().empty());
    EXPECT_THROW(translator.evaluate("PI"), std::runtime_error);
}

TEST(TranslatorTest, MacroErrors) {
    Translator translator;

    EXPECT_THROW(translator.defineMacro("bad name", "1"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f()", "1"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x, x)", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x)", ""), std::invalid_argument);

    translator.defineMacro("f(x)", "x");
    EXPECT_THROW(translator.evaluate("f(1, 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("f(1"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("f + 1"), std::runtime_error);

    translator.defineMacro("rec(x)", "rec(x)");
    EXPECT_THROW(translator.evaluate("rec(1)"), std::runtime_error);
}

TEST(ConsoleSessionTest, MacrosAndComparisons) {
    ConsoleSession session;
    std::ostringstream out;

    EXPECT_TRUE(session.executeLine(":macro square(x) = x * x", out));
    EXPECT_EQ(out.str(), "Macro defined: square(x)\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("square(4)", out));
    EXPECT_EQ(out.str(), "16\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macros", out));
    EXPECT_NE(out.str().find("square(x) = x * x"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":undef square", out));
    EXPECT_EQ(out.str(), "Macro removed: square\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("1 == 1", out));
    EXPECT_EQ(out.str(), "1\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("x = 2 == 2", out));
    EXPECT_EQ(out.str(), "x = 1\n");
}

TEST(HashTableTest, BasicOperations) {
    HashTable<std::string, double> table;

    EXPECT_TRUE(table.empty());
    table.add("a", 1.0);
    table.add("b", 2.0);
    table.add("a", 3.0);
    EXPECT_EQ(table.size(), 2u);
    EXPECT_TRUE(table.contains("a"));
    EXPECT_FALSE(table.contains("c"));
    EXPECT_DOUBLE_EQ(table.at("a"), 3.0);

    table["c"] = 4.0;
    EXPECT_EQ(table.size(), 3u);
    EXPECT_DOUBLE_EQ(table.at("c"), 4.0);

    EXPECT_TRUE(table.erase("b"));
    EXPECT_FALSE(table.erase("b"));
    EXPECT_EQ(table.size(), 2u);

    size_t seen = 0;
    double sum = 0.0;
    for (const auto& entry : table) {
        ++seen;
        sum += entry.second;
    }
    EXPECT_EQ(seen, 2u);
    EXPECT_DOUBLE_EQ(sum, 7.0);

    table.clear();
    EXPECT_TRUE(table.empty());
}

TEST(HashTableTest, RehashKeepsAllElements) {
    HashTable<std::string, double> table;

    for (int i = 0; i < 100; ++i) {
        table.add("key" + std::to_string(i), static_cast<double>(i));
    }
    EXPECT_EQ(table.size(), 100u);
    for (int i = 0; i < 100; ++i) {
        EXPECT_DOUBLE_EQ(table.at("key" + std::to_string(i)),
            static_cast<double>(i));
    }
}

TEST(HashSetTest, InsertContainsErase) {
    HashSet<int> set;

    EXPECT_TRUE(set.empty());
    EXPECT_TRUE(set.insert(10).second);
    EXPECT_FALSE(set.insert(10).second);
    set.add(20);
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains(10));
    EXPECT_FALSE(set.contains(30));
    EXPECT_NE(set.find(20), set.end());
    EXPECT_TRUE(set.erase(10));
    EXPECT_FALSE(set.erase(10));
    EXPECT_EQ(set.size(), 1u);
    set.clear();
    EXPECT_TRUE(set.empty());
}

TEST(TranslatorTest, ComplexPrecedenceAndAssociativity) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("2 + 3 * 4 ** 2 - 10 / 2"), 45.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** 3 ** 2"), 512.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** 2 ** 3"), 256.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** -3 ** 2"), 0.001953125);
    EXPECT_DOUBLE_EQ(translator.evaluate("- -2 ** 2"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(-2) ** 2"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("-2 ** 2 + (-2) ** 2"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 * (3 + 4) - (5 - 2) ** 2"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 + 2 * 3 ** 2 - 8 / 4 / 2"), 18.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("-7 % 4"), -3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 % 4 * 2 + 1"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("+ - + 3"), -3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("!0 + !5 + !!7"), 2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("~~5"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("~-1"), 0.0);
}

TEST(TranslatorTest, ComplexBitwiseExpressions) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("1 << 4 | 3 & 1 ^ 2"), 19.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("16 >> 2 == 4"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 << 3 > 7"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("5 & 3 == 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(5 & 3) == 1"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("~0 & 255"), 255.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(1 << 10) - 1 & 255"), 255.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 | 0 ^ 0 & 7"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("6 & ~1"), 6.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 ^ 2 ^ 3"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("(0.5 + 0.5) << 2"), 4.0);
}

TEST(TranslatorTest, ComplexBitwiseBoundaryErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("1e16 & 1"), std::domain_error);
    EXPECT_THROW(translator.evaluate("~exp(1000)"), std::domain_error);
    EXPECT_THROW(translator.evaluate("1 << 2.5"), std::domain_error);
    EXPECT_THROW(translator.evaluate("8 >> -1"), std::domain_error);
    EXPECT_THROW(translator.evaluate("(1 << 30) * (1 << 30) & 1"), std::domain_error);
    EXPECT_THROW(translator.evaluate("sqrt(-1) & 1"), std::domain_error);
}

TEST(TranslatorTest, ComplexBuiltInFunctions) {
    Translator translator;

    EXPECT_DOUBLE_EQ(translator.evaluate("hypot(3 * 1, sqrt(16))"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("sqrt(pow(3, 2) + pow(4, 2))"), 5.0);
    EXPECT_NEAR(translator.evaluate("log(pow(2, 10), 2)"), 10.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("log(exp(3))"), 3.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("ln(exp(2))"), 2.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("tan(atan(2))"), 2.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("cos(atan2(0, 1))"), 1.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("cbrt(27)"), 3.0, 1e-12);
    EXPECT_NEAR(translator.evaluate("sin(asin(1))"), 1.0, 1e-12);
    EXPECT_DOUBLE_EQ(translator.evaluate("tanh(0)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("sinh(0)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("cosh(0)"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("log2(1024)"), 10.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("floor(7 / 2)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("ceil(-7 / 2)"), -3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("round(-2.5)"), -3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("trunc(-2.9)"), -2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("clamp(2 ** 3, 0, 5)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("sign(-2 ** 2)"), -1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("pow(2, 3) ** 2"), 64.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(min(10, 5), max(2, 7, 3), avg(1, 2, 3))"), 7.0);
    EXPECT_NEAR(translator.evaluate("avg(sum(1, 2), max(4, 6), abs(-8))"),
        17.0 / 3.0, 1e-12);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(1, 2, 3) == 3 && min(4, 5, 6) == 4"), 1.0);
    EXPECT_NEAR(translator.evaluate("log(8, 2)"), 3.0, 1e-12);
}

TEST(TranslatorTest, ComplexFunctionErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("clamp(1, 5, 2)"), std::domain_error);
    EXPECT_THROW(translator.evaluate("clamp(1, 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("clamp(1, 2, 3, 4)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("log()"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("log(1, 2, 3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("if(1, 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("if(1, 2, 3, 4)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max(1, )"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max(, 1)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("5 % 0"), std::domain_error);
    EXPECT_THROW(translator.evaluate("5 % -0"), std::domain_error);
    EXPECT_THROW(translator.evaluate("5 % (2 - 2)"), std::domain_error);
}

TEST(TranslatorTest, ComplexLogicalAndLazyEvaluation) {
    Translator translator;
    translator.setVariable("a", 2.0);
    translator.setVariable("b", 3.0);

    EXPECT_DOUBLE_EQ(translator.evaluate("1 < 2 < 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("3 > 2 > 1"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 + 2 * 3 == 7 && 10 % 3 != 2 || 0"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("!(1 && 0) || (2 < 1)"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 && 0 || 1"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 && 1 || 0 && 0"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("a * b == 6 && a < b && b < 4"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 && 3"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 || 7"), 1.0);

    EXPECT_DOUBLE_EQ(translator.evaluate("0 && missing"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 || missing"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("0 && (1 / 0 + missing)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("1 || (missing + 1 / 0)"), 1.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(0, missing, if(1, 42, missing2))"), 42.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(1, if(0, 1 / 0, 2), missing)"), 2.0);
    EXPECT_DOUBLE_EQ(translator.evaluate(
        "max(if(0, missing, 3), if(1, 4, missing), if(2 > 1, 5, missing))"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(1, 10, 20) + if(0, 30, 40)"), 50.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("if(a < b, a ** b, missing)"), 8.0);

    EXPECT_THROW(translator.evaluate("1 && missing"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("0 || missing"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1 && (1 / 0)"), std::domain_error);
    EXPECT_THROW(translator.evaluate("0 || (1 / 0)"), std::domain_error);
}

TEST(TranslatorTest, ComplexVariablesAndAssignments) {
    Translator translator;

    translator.setVariable("x", 2.0);
    translator.setVariable("y", 3.0);
    translator.setVariable("_tmp1", 4.0);
    translator.setVariable("X", 10.0);

    EXPECT_DOUBLE_EQ(translator.evaluate("x * y + _tmp1 ** 2"), 22.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("X - x"), 8.0);
    EXPECT_DOUBLE_EQ(translator.assign("x", "x * y + 1"), 7.0);
    EXPECT_DOUBLE_EQ(translator.getVariable("x"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("x + X + _tmp1"), 21.0);
    EXPECT_DOUBLE_EQ(translator.assign("_tmp1", "if(x > y, y, x)"), 3.0);
    EXPECT_DOUBLE_EQ(translator.getVariable("_tmp1"), 3.0);

    EXPECT_THROW(translator.assign("bad name", "1 + 2"), std::invalid_argument);
    EXPECT_THROW(translator.setVariable("", 1.0), std::invalid_argument);
    EXPECT_THROW(translator.setVariable("2x", 1.0), std::invalid_argument);
    EXPECT_THROW(translator.setVariable("x-y", 1.0), std::invalid_argument);
    EXPECT_THROW(translator.evaluate("missing + 1"), std::runtime_error);
    EXPECT_THROW(translator.assign("kept", "missing"), std::runtime_error);
    EXPECT_FALSE(translator.hasVariable("kept"));
}

TEST(TranslatorTest, ComplexMacroExpansion) {
    Translator translator;

    translator.defineMacro("dist(x1, y1, x2, y2)",
        "sqrt((x2 - x1) ** 2 + (y2 - y1) ** 2)");
    translator.defineMacro("hyp(a, b)", "sqrt(a ** 2 + b ** 2)");
    translator.defineMacro("safe_div(a, b)", "if(b == 0, 0, a / b)");
    translator.defineMacro("SQUARE(x)", "x * x");
    translator.defineMacro("LATE", "1 + EARLY");
    translator.defineMacro("EARLY", "41");

    EXPECT_DOUBLE_EQ(translator.evaluate("hyp(dist(0, 0, 3, 4), 12)"), 13.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("safe_div(10, 2)"), 5.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("safe_div(10, 0)"), 0.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("SQUARE(max(1, 2))"), 4.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("SQUARE(1 + SQUARE(2))"), 25.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("SQUARE(SQUARE(2))"), 16.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("max(SQUARE(1 + 1), 2 ** 3)"), 8.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("LATE"), 42.0);

    EXPECT_EQ(translator.toRpnString("SQUARE(2 + 3)"), "2 3 + 2 3 + *");
    EXPECT_EQ(translator.toRpnString("safe_div(8, 2)"), "2 0 == 0 8 2 / if/3");
}

TEST(TranslatorTest, ComplexMacroErrors) {
    Translator translator;

    EXPECT_THROW(translator.defineMacro("", "1"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("   ", "1"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(,x)", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x,)", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x))", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x)extra", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("1f(x)", "x"), std::invalid_argument);
    EXPECT_THROW(translator.defineMacro("f(x)", "   "), std::invalid_argument);

    translator.defineMacro("pair(a, b)", "a * 10 + b");
    EXPECT_DOUBLE_EQ(translator.evaluate("pair(1 + 1, 3)"), 23.0);
    EXPECT_THROW(translator.evaluate("pair(1)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("pair(1, 2, 3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("pair(1, )"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("pair(, 2)"), std::runtime_error);

    translator.defineMacro("needs_arg(x)", "x");
    EXPECT_THROW(translator.evaluate("needs_arg()"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("needs_arg"), std::runtime_error);

    translator.defineMacro("A", "B");
    translator.defineMacro("B", "A");
    EXPECT_THROW(translator.evaluate("A"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("B"), std::runtime_error);
    EXPECT_TRUE(translator.undefineMacro("B"));
    translator.defineMacro("B", "5");
    EXPECT_DOUBLE_EQ(translator.evaluate("A"), 5.0);

    translator.defineMacro("F(x)", "G(x)");
    translator.defineMacro("G(x)", "F(x)");
    EXPECT_THROW(translator.evaluate("F(1)"), std::runtime_error);
}

TEST(TranslatorTest, ComplexRpnStrings) {
    Translator translator;
    translator.defineMacro("SQUARE(x)", "x * x");

    EXPECT_EQ(translator.toRpnString("sqrt(3 ** 2 + 4 ** 2)"),
        "3 2 ** 4 2 ** + sqrt/1");
    EXPECT_EQ(translator.toRpnString("1 << 2 + 3 & 7"), "1 2 3 + << 7 &");
    EXPECT_EQ(translator.toRpnString("2 ** -3 ** 2"), "2 3 2 ** u- **");
    EXPECT_EQ(translator.toRpnString("~-+!0"), "0 u! u+ u- u~");
    EXPECT_EQ(translator.toRpnString("max(1, 2 + 3, sqrt(4))"),
        "1 2 3 + 4 sqrt/1 max/3");
    EXPECT_EQ(translator.toRpnString("if(1 < 2, max(3, 4), 5)"),
        "1 2 < 3 4 max/2 5 if/3");
    EXPECT_EQ(translator.toRpnString("SQUARE(2 + 3)"), "2 3 + 2 3 + *");
    EXPECT_EQ(translator.toRpnString("1 + 2 * 3 == 7 || 0"),
        "1 2 3 * + 7 == 0 ||");
}

TEST(TranslatorTest, ComplexSyntaxErrors) {
    Translator translator;

    EXPECT_THROW(translator.evaluate("* 2"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 **"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("** 2"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("(2 + 3))"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("((2 + 3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max(1, , 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("(1, 2)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("max((1, 2), 3)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("x(1)"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 ^^ 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("2 & & 3"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1..2"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1e"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1e309"), std::runtime_error);
    EXPECT_THROW(translator.evaluate("1 # 2"), std::runtime_error);
    EXPECT_THROW(translator.toRpnString(""), std::runtime_error);
}

TEST(OperatorTableTest, MetadataAndLookup) {
    OperatorTable table;

    const std_plus::OperatorInfo* power = table.find("**", std_plus::Arity::Binary);
    ASSERT_NE(power, nullptr);
    EXPECT_EQ(power->symbol(), "**");
    EXPECT_EQ(power->arity(), std_plus::Arity::Binary);
    EXPECT_EQ(power->precedence(), 12);
    EXPECT_EQ(power->associativity(), Associativity::Right);
    EXPECT_TRUE(power->isBinary());
    EXPECT_FALSE(power->isUnary());

    const std_plus::OperatorInfo* minus_binary =
        table.find("-", std_plus::Arity::Binary);
    const std_plus::OperatorInfo* minus_unary =
        table.find("-", std_plus::Arity::Unary);
    ASSERT_NE(minus_binary, nullptr);
    ASSERT_NE(minus_unary, nullptr);
    EXPECT_EQ(minus_binary->precedence(), 9);
    EXPECT_EQ(minus_binary->associativity(), Associativity::Left);
    EXPECT_EQ(minus_unary->precedence(), 11);
    EXPECT_EQ(minus_binary->applyBinary(7.0, 3.0), 4.0);
    EXPECT_EQ(minus_unary->applyUnary(7.0), -7.0);
    EXPECT_THROW(minus_binary->applyUnary(1.0), std::logic_error);
    EXPECT_THROW(minus_unary->applyBinary(1.0, 2.0), std::logic_error);

    EXPECT_EQ(table.find("nope", std_plus::Arity::Unary), nullptr);
    EXPECT_TRUE(table.isKnownSymbol("**"));
    EXPECT_TRUE(table.isKnownSymbol("!"));
    EXPECT_FALSE(table.isKnownSymbol("?"));

    size_t matched = 0;
    const std_plus::OperatorInfo* op = table.matchOperator("** 2", 0, matched);
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->symbol(), "**");
    EXPECT_EQ(matched, 2u);

    op = table.matchOperator("<= 1", 0, matched);
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->symbol(), "<=");
    EXPECT_EQ(matched, 2u);

    op = table.matchOperator("<< 1", 0, matched);
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->symbol(), "<<");
    EXPECT_EQ(matched, 2u);

    matched = 123;
    EXPECT_EQ(table.matchOperator(" 1", 0, matched), nullptr);
    EXPECT_EQ(matched, 0u);
}

TEST(OperatorTableTest, CustomOperatorsPrecedenceAndOverloads) {
    OperatorTable table;
    table.addUnary("@", 11, Associativity::Right,
        [](double x) { return x * 2.0; });
    table.addBinary("@", 9, Associativity::Left,
        [](double a, double b) { return a + b * 10.0; });
    table.addBinary("//", 10, Associativity::Left, [](double a, double b) {
        if (b == 0.0)
            throw std::domain_error("zero divisor");
        return std::floor(a / b);
    });

    Translator translator(table);

    EXPECT_DOUBLE_EQ(translator.evaluate("@5"), 10.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("3 @ 4"), 43.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("@3 @ 4"), 46.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 * @3"), 12.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("@5 ** 2"), 50.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("2 ** @3"), 64.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("7 // 2"), 3.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("7 // 2 + 1"), 4.0);
    EXPECT_THROW(translator.evaluate("7 // 0"), std::domain_error);
    EXPECT_EQ(translator.toRpnString("@5"), "5 u@");
    EXPECT_EQ(translator.toRpnString("@3 @ 4"), "3 u@ 4 @");
    EXPECT_EQ(translator.toRpnString("7 // 2 + 1"), "7 2 // 1 +");
}

TEST(OperatorTableTest, ReplacementAndInvalidInfo) {
    OperatorTable table;
    size_t before = table.size();
    table.addBinary("+", 9, Associativity::Left,
        [](double a, double b) { return a - b; });
    EXPECT_EQ(table.size(), before);

    Translator translator(table);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 + 3"), 7.0);
    EXPECT_DOUBLE_EQ(translator.evaluate("10 + 3 + 2"), 5.0);

    auto identity = [](double x) { return x; };
    auto add = [](double a, double b) { return a + b; };
    EXPECT_THROW(table.addUnary("", 1, Associativity::Right, identity),
        std::invalid_argument);
    EXPECT_THROW(table.addBinary("x", 1, Associativity::Left, nullptr),
        std::invalid_argument);
    EXPECT_THROW(std_plus::OperatorInfo::unary("", 1, Associativity::Right, identity),
        std::invalid_argument);
    EXPECT_THROW(std_plus::OperatorInfo::unary("x", 1, Associativity::Right, nullptr),
        std::invalid_argument);
    EXPECT_THROW(std_plus::OperatorInfo::binary("", 1, Associativity::Left, add),
        std::invalid_argument);
    EXPECT_THROW(std_plus::OperatorInfo::binary("x", 1, Associativity::Left, nullptr),
        std::invalid_argument);
}

TEST(FunctionTableTest, InfoValidationAndMetadata) {
    auto add_one = [](const VectorN<double>& a) { return a[0] + 1.0; };
    auto sum_fn = [](const VectorN<double>& a) {
        double result = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            result += a[i];
        return result;
    };

    std_plus::FunctionInfo fixed = std_plus::FunctionInfo::fixed("inc", 1, add_one);
    EXPECT_EQ(fixed.name(), "inc");
    EXPECT_EQ(fixed.minArgs(), 1u);
    EXPECT_EQ(fixed.maxArgs(), 1u);
    EXPECT_FALSE(fixed.isUnlimited());
    EXPECT_TRUE(fixed.accepts(1));
    EXPECT_FALSE(fixed.accepts(0));
    EXPECT_FALSE(fixed.accepts(2));
    EXPECT_DOUBLE_EQ(fixed.apply(VectorN<double>{ 41.0 }), 42.0);
    EXPECT_THROW(fixed.apply(VectorN<double>{ 1.0, 2.0 }), std::invalid_argument);

    std_plus::FunctionInfo variadic =
        std_plus::FunctionInfo::variadic("total", 1, sum_fn);
    EXPECT_TRUE(variadic.isUnlimited());
    EXPECT_EQ(variadic.minArgs(), 1u);
    EXPECT_TRUE(variadic.accepts(1));
    EXPECT_TRUE(variadic.accepts(5));
    EXPECT_FALSE(variadic.accepts(0));
    EXPECT_DOUBLE_EQ(variadic.apply(VectorN<double>{ 1.0, 2.0, 3.0 }), 6.0);

    std_plus::FunctionInfo ranged =
        std_plus::FunctionInfo::ranged("between", 1, 2, sum_fn);
    EXPECT_FALSE(ranged.isUnlimited());
    EXPECT_EQ(ranged.minArgs(), 1u);
    EXPECT_EQ(ranged.maxArgs(), 2u);
    EXPECT_TRUE(ranged.accepts(1));
    EXPECT_TRUE(ranged.accepts(2));
    EXPECT_FALSE(ranged.accepts(3));
    EXPECT_FALSE(ranged.accepts(0));

    EXPECT_THROW(std_plus::FunctionInfo::fixed("", 1, add_one), std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::fixed("x", 1, nullptr), std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::variadic("", 1, add_one),
        std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::variadic("x", 1, nullptr),
        std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::ranged("", 1, 2, add_one),
        std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::ranged("x", 1, 2, nullptr),
        std::invalid_argument);
    EXPECT_THROW(std_plus::FunctionInfo::ranged("x", 3, 2, add_one),
        std::invalid_argument);
}

TEST(FunctionTableTest, DefaultsAndCustomRegistration) {
    std_plus::FunctionTable table;

    const std_plus::FunctionInfo* sin_info = table.find("sin");
    ASSERT_NE(sin_info, nullptr);
    EXPECT_EQ(sin_info->minArgs(), 1u);
    EXPECT_EQ(sin_info->maxArgs(), 1u);
    EXPECT_FALSE(sin_info->isUnlimited());

    const std_plus::FunctionInfo* log_info = table.find("log");
    ASSERT_NE(log_info, nullptr);
    EXPECT_EQ(log_info->minArgs(), 1u);
    EXPECT_EQ(log_info->maxArgs(), 2u);
    EXPECT_FALSE(log_info->isUnlimited());

    const std_plus::FunctionInfo* max_info = table.find("max");
    ASSERT_NE(max_info, nullptr);
    EXPECT_TRUE(max_info->isUnlimited());
    EXPECT_EQ(max_info->minArgs(), 1u);

    const std_plus::FunctionInfo* if_info = table.find("if");
    ASSERT_NE(if_info, nullptr);
    EXPECT_EQ(if_info->minArgs(), 3u);
    EXPECT_EQ(if_info->maxArgs(), 3u);
    EXPECT_EQ(table.find("missing"), nullptr);

    table.addFixed("inc", 1, [](const VectorN<double>& a) { return a[0] + 1.0; });
    ASSERT_NE(table.find("inc"), nullptr);
    EXPECT_DOUBLE_EQ(table.find("inc")->apply(VectorN<double>{ 41.0 }), 42.0);

    size_t before = table.size();
    table.addFixed("inc", 1, [](const VectorN<double>& a) { return a[0] + 2.0; });
    EXPECT_EQ(table.size(), before);
    EXPECT_DOUBLE_EQ(table.find("inc")->apply(VectorN<double>{ 41.0 }), 43.0);

    table.addRanged("between", 1, 2, [](const VectorN<double>& a) {
        return a[0] + (a.size() == 2 ? a[1] : 0.0);
    });
    ASSERT_NE(table.find("between"), nullptr);
    EXPECT_TRUE(table.find("between")->accepts(2));
    EXPECT_FALSE(table.find("between")->accepts(3));
    EXPECT_DOUBLE_EQ(table.find("between")->apply(VectorN<double>{ 1.0, 2.0 }), 3.0);

    table.addVariadic("total", 1, [](const VectorN<double>& a) {
        double result = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            result += a[i];
        return result;
    });
    ASSERT_NE(table.find("total"), nullptr);
    EXPECT_TRUE(table.find("total")->isUnlimited());
    EXPECT_DOUBLE_EQ(table.find("total")->apply(
        VectorN<double>{ 1.0, 2.0, 3.0, 4.0 }), 10.0);
}

TEST(TokenTest, FactoriesFormattingAndEquality) {
    Token number = Token::makeNumber(2.5, "2.5");
    EXPECT_TRUE(number.isNumber());
    EXPECT_FALSE(number.isIdentifier());
    EXPECT_DOUBLE_EQ(number.value(), 2.5);
    EXPECT_EQ(number.lexeme(), "2.5");
    EXPECT_EQ(number.toString(), "2.5");

    Token identifier = Token::makeIdentifier("alpha_1");
    EXPECT_TRUE(identifier.isIdentifier());
    EXPECT_EQ(identifier.lexeme(), "alpha_1");
    EXPECT_EQ(identifier.toString(), "alpha_1");

    Token unary = Token::makeOperator("-", std_plus::Arity::Unary);
    Token binary = Token::makeOperator("-", std_plus::Arity::Binary);
    EXPECT_TRUE(unary.isOperator());
    EXPECT_TRUE(unary.isUnaryOperator());
    EXPECT_FALSE(unary.isBinaryOperator());
    EXPECT_TRUE(binary.isBinaryOperator());
    EXPECT_FALSE(binary.isUnaryOperator());
    EXPECT_EQ(unary.toString(), "u-");
    EXPECT_EQ(binary.toString(), "-");
    EXPECT_NE(unary, binary);

    Token plain = Token::makeOperator("?");
    EXPECT_TRUE(plain.isOperator());
    EXPECT_FALSE(plain.isUnaryOperator());
    EXPECT_FALSE(plain.isBinaryOperator());
    EXPECT_EQ(plain.toString(), "?");

    Token function = Token::makeFunction("max", 3);
    EXPECT_TRUE(function.isFunction());
    EXPECT_EQ(function.argCount(), 3u);
    EXPECT_EQ(function.toString(), "max/3");
    EXPECT_NE(function, Token::makeFunction("max", 2));

    EXPECT_TRUE(Token::makeLeftParen().isLeftParen());
    EXPECT_TRUE(Token::makeRightParen().isRightParen());
    EXPECT_TRUE(Token::makeComma().isComma());
    EXPECT_EQ(Token::makeLeftParen().toString(), "(");
    EXPECT_EQ(Token::makeRightParen().toString(), ")");
    EXPECT_EQ(Token::makeComma().toString(), ",");

    std::ostringstream os;
    os << unary << " " << function;
    EXPECT_EQ(os.str(), "u- max/3");

    EXPECT_EQ(Token::makeNumber(2.0, "2"), Token::makeNumber(2.0, "2"));
    EXPECT_NE(Token::makeNumber(2.0, "2"), Token::makeNumber(2.0, "2.0"));
    EXPECT_NE(Token::makeNumber(2.0, "2"), Token::makeNumber(3.0, "2"));
    EXPECT_NE(Token::makeIdentifier("x"), Token::makeNumber(0.0, "x"));
    EXPECT_NE(Token::makeOperator("-", std_plus::Arity::Unary),
        Token::makeOperator("+", std_plus::Arity::Unary));
    EXPECT_EQ(Token::makeOperator("-", std_plus::Arity::Binary),
        Token::makeOperator("-", std_plus::Arity::Binary));
    EXPECT_EQ(Token::makeComma(), Token::makeComma());
}

TEST(ConsoleSessionTest, ComparisonAssignmentAndFormatting) {
    ConsoleSession session;
    std::ostringstream out;

    EXPECT_TRUE(session.executeLine("x = 5 <= 5", out));
    EXPECT_EQ(out.str(), "x = 1\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("y = 2 != 3 && max(1, 2) == 2", out));
    EXPECT_EQ(out.str(), "y = 1\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("z = if(0, 1 / 0, 7)", out));
    EXPECT_EQ(out.str(), "z = 7\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("5 <= 5", out));
    EXPECT_EQ(out.str(), "1\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("x = -0", out));
    EXPECT_EQ(out.str(), "x = 0\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("y = 0.1 + 0.2", out));
    EXPECT_EQ(out.str(), "y = 0.3\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("1 / 3", out));
    EXPECT_EQ(out.str(), "0.333333333333333\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("x = missing + 1", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);
    EXPECT_DOUBLE_EQ(session.translator().getVariable("x"), 0.0);
    EXPECT_DOUBLE_EQ(session.translator().getVariable("y"), 0.30000000000000004);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("kept = 1 +", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);
    EXPECT_FALSE(session.translator().hasVariable("kept"));

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("2 + 3 * 4", out));
    EXPECT_EQ(out.str(), "14\n");
}

TEST(ConsoleSessionTest, HelpFunctionsRpnAndMacroCommands) {
    ConsoleSession session;
    std::ostringstream out;

    EXPECT_TRUE(session.executeLine(":help", out));
    EXPECT_NE(out.str().find("Commands:"), std::string::npos);
    EXPECT_NE(out.str().find(":macro"), std::string::npos);
    EXPECT_NE(out.str().find("if(condition"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":functions", out));
    EXPECT_NE(out.str().find("sin"), std::string::npos);
    EXPECT_NE(out.str().find("max"), std::string::npos);
    EXPECT_NE(out.str().find("if"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":rpn 2 ** -3 ** 2", out));
    EXPECT_EQ(out.str(), "2 3 2 ** u- **\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macro eq(x) = if(x == 1, 10, 20)", out));
    EXPECT_EQ(out.str(), "Macro defined: eq(x)\n");
    EXPECT_DOUBLE_EQ(session.translator().evaluate("eq(1)"), 10.0);
    EXPECT_DOUBLE_EQ(session.translator().evaluate("eq(2)"), 20.0);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macros", out));
    EXPECT_NE(out.str().find("eq(x) = if"), std::string::npos);
    EXPECT_NE(out.str().find("=="), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":undef eq", out));
    EXPECT_EQ(out.str(), "Macro removed: eq\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":undef eq", out));
    EXPECT_EQ(out.str(), "Macro not found: eq\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macros", out));
    EXPECT_EQ(out.str(), "No macros defined.\n");

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":undef", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);
    EXPECT_NE(out.str().find("Usage: :undef"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macro missing_equals", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);
    EXPECT_NE(out.str().find("Usage: :macro"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":macro bad() = 1", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":rpn", out));
    EXPECT_NE(out.str().find("Error:"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine(":unknown", out));
    EXPECT_NE(out.str().find("Unknown command"), std::string::npos);

    out.str("");
    out.clear();
    EXPECT_TRUE(session.executeLine("2 + 3", out));
    EXPECT_EQ(out.str(), "5\n");

    EXPECT_FALSE(session.executeLine(":exit", out));
    EXPECT_FALSE(session.executeLine(":quit", out));
}

TEST(ConsoleSessionTest, RunRecoversFromErrorsAndStopsAtQuit) {
    std::istringstream in(
        "\n"
        "2 + 3 * 4\n"
        "bad +\n"
        "x = 5 <= 5\n"
        ":rpn x ** 2 + 1\n"
        ":macro double(v) = v * 2\n"
        "double(x) + 100\n"
        ":quit\n"
        "987654\n");
    std::ostringstream out;
    ConsoleSession session;

    session.run(in, out);
    std::string text = out.str();
    EXPECT_NE(text.find("Arithmetic expression translator"), std::string::npos);
    EXPECT_NE(text.find("14\n"), std::string::npos);
    EXPECT_NE(text.find("Error:"), std::string::npos);
    EXPECT_NE(text.find("x = 1"), std::string::npos);
    EXPECT_NE(text.find("x 2 ** 1 +\n"), std::string::npos);
    EXPECT_NE(text.find("Macro defined: double(v)"), std::string::npos);
    EXPECT_NE(text.find("102\n"), std::string::npos);
    EXPECT_EQ(text.find("987654"), std::string::npos);
    EXPECT_NE(text.find('>'), std::string::npos);
}

TEST(HashTableTest, CollisionsIterationConstAndErrors) {
    HashTable<int, std::string> table;
    EXPECT_THROW((HashTable<int, std::string>(0)), std::invalid_argument);
    EXPECT_EQ(table.bucket_count(), 8u);
    EXPECT_EQ(table.size(), 0u);
    EXPECT_EQ(table.begin(), table.end());

    int first = -1;
    int second = -1;
    for (int i = 0; i < 100 && second < 0; ++i) {
        for (int j = i + 1; j < 100; ++j) {
            if (HashTable<int, std::string>::HashFunction(i, 0) % table.bucket_count() ==
                HashTable<int, std::string>::HashFunction(j, 0) % table.bucket_count()) {
                first = i;
                second = j;
                break;
            }
        }
    }
    ASSERT_GE(first, 0);
    ASSERT_GT(second, first);

    table.add(first, "first");
    table.add(second, "second");
    EXPECT_EQ(table.size(), 2u);
    EXPECT_TRUE(table.contains(first));
    EXPECT_TRUE(table.contains(second));
    EXPECT_EQ(table.at(first), "first");
    EXPECT_EQ(table.at(second), "second");

    table[first] = "updated";
    EXPECT_EQ(table.size(), 2u);
    EXPECT_EQ(table.at(first), "updated");

    HashTable<int, int> defaults;
    EXPECT_EQ(defaults[7], 0);
    defaults[7] = 9;
    EXPECT_EQ(defaults.at(7), 9);
    EXPECT_EQ(defaults.size(), 1u);

    const HashTable<int, std::string>& const_table = table;
    size_t seen = 0;
    bool saw_first = false;
    bool saw_second = false;
    for (const auto& entry : const_table) {
        ++seen;
        if (entry.first == first) {
            saw_first = true;
            EXPECT_EQ(entry.second, "updated");
        }
        if (entry.first == second) {
            saw_second = true;
            EXPECT_EQ(entry.second, "second");
        }
    }
    EXPECT_EQ(seen, 2u);
    EXPECT_TRUE(saw_first);
    EXPECT_TRUE(saw_second);
    EXPECT_EQ(const_table.cbegin(), const_table.begin());

    EXPECT_EQ((HashTable<int, std::string>::HashFunction(42, 0)),
        (HashTable<int, std::string>::HashFunction(42, 0)));
    EXPECT_NE((HashTable<std::string, std::string>::HashFunction("abc", 0)),
        (HashTable<std::string, std::string>::HashFunction("abd", 0)));

    EXPECT_TRUE(table.erase(first));
    EXPECT_FALSE(table.erase(first));
    EXPECT_EQ(table.size(), 1u);
    EXPECT_FALSE(table.contains(first));
    EXPECT_THROW(table.at(first), std::out_of_range);

    seen = 0;
    const HashTable<int, std::string>& remaining = table;
    for (const auto& entry : remaining) {
        ++seen;
        EXPECT_EQ(entry.first, second);
        EXPECT_EQ(entry.second, "second");
    }
    EXPECT_EQ(seen, 1u);

    table.clear();
    EXPECT_TRUE(table.empty());
    EXPECT_EQ(table.begin(), table.end());
}

TEST(HashSetTest, RehashFindIterationAndErrors) {
    EXPECT_THROW(HashSet<int>(0), std::invalid_argument);

    HashSet<int> set(2);
    EXPECT_EQ(set.bucket_count(), 2u);
    for (int i = 0; i < 40; ++i) {
        auto result = set.insert(i * 3);
        EXPECT_TRUE(result.second);
        EXPECT_EQ(*result.first, i * 3);
    }
    EXPECT_EQ(set.size(), 40u);
    EXPECT_GE(set.bucket_count(), 40u);

    auto duplicate = set.insert(9);
    EXPECT_FALSE(duplicate.second);
    EXPECT_EQ(*duplicate.first, 9);
    EXPECT_EQ(set.size(), 40u);

    for (int i = 0; i < 40; ++i) {
        EXPECT_TRUE(set.contains(i * 3));
        auto it = set.find(i * 3);
        ASSERT_NE(it, set.end());
        EXPECT_EQ(*it, i * 3);
    }
    EXPECT_EQ(set.find(1), set.end());

    size_t seen = 0;
    const HashSet<int>& const_set = set;
    for (const auto& value : const_set) {
        ++seen;
        EXPECT_EQ(value % 3, 0);
    }
    EXPECT_EQ(seen, 40u);
    EXPECT_EQ(const_set.cbegin(), const_set.begin());

    EXPECT_TRUE(set.erase(0));
    EXPECT_EQ(set.size(), 39u);
    set.add(100);
    EXPECT_TRUE(set.contains(100));
    EXPECT_EQ(set.size(), 40u);
    EXPECT_TRUE(set.erase(100));
    for (int i = 1; i < 40; ++i) {
        EXPECT_TRUE(set.erase(i * 3));
    }
    EXPECT_TRUE(set.empty());
    EXPECT_EQ(set.begin(), set.end());
    set.clear();
    EXPECT_TRUE(set.empty());
}
