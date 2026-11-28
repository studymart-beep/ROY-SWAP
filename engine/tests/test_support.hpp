#ifndef ROY_ENGINE_TEST_SUPPORT_HPP
#define ROY_ENGINE_TEST_SUPPORT_HPP

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace roy::test {

struct TestCase {
  const char* name;
  void (*function)();
};

inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> tests;
  return tests;
}

struct Registrar {
  Registrar(const char* name, void (*function)()) {
    registry().push_back(TestCase{name, function});
  }
};

class AssertionError final : public std::runtime_error {
 public:
  explicit AssertionError(const std::string& message) : std::runtime_error(message) {}
};

inline void require(bool condition, const char* expression,
                    const char* file, int line) {
  if (!condition) {
    std::ostringstream message;
    message << file << ':' << line << ": assertion failed: " << expression;
    throw AssertionError(message.str());
  }
}

template <typename Left, typename Right>
void require_equal(const Left& left, const Right& right,
                   const char* left_expression, const char* right_expression,
                   const char* file, int line) {
  if (!(left == right)) {
    std::ostringstream message;
    message << file << ':' << line << ": expected " << left_expression
            << " == " << right_expression;
    throw AssertionError(message.str());
  }
}

inline int run_all(int argc, char** argv) {
  std::string filter;
  if (argc > 1) {
    filter = argv[1];
  }

  int passed = 0;
  int failed = 0;
  for (const TestCase& test : registry()) {
    if (!filter.empty() && std::string(test.name).find(filter) == std::string::npos) {
      continue;
    }

    try {
      test.function();
      std::cout << "[PASS] " << test.name << '\n';
      ++passed;
    } catch (const std::exception& exception) {
      std::cerr << "[FAIL] " << test.name << ": " << exception.what() << '\n';
      ++failed;
    } catch (...) {
      std::cerr << "[FAIL] " << test.name << ": unknown exception\n";
      ++failed;
    }
  }

  std::cout << "Tests run: " << (passed + failed) << ", passed: " << passed
            << ", failed: " << failed << '\n';
  return failed == 0 ? 0 : 1;
}

}  // namespace roy::test

#define ROY_REQUIRE(condition) \
  ::roy::test::require((condition), #condition, __FILE__, __LINE__)

#define ROY_REQUIRE_EQ(left, right) \
  ::roy::test::require_equal((left), (right), #left, #right, __FILE__, __LINE__)

#define ROY_TEST(name)                                                       \
  void name();                                                               \
  static ::roy::test::Registrar registrar_##name(#name, &name);              \
  void name()

#endif  // ROY_ENGINE_TEST_SUPPORT_HPP
