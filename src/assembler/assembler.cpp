#include "assembler.hpp"

#include "common/types.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

constexpr std::size_t MEMORY_SIZE = assembler::compiler::memory_image{}.size();

enum class mode {
  implied,
  accumulator,
  immediate,
  zero_page,
  zero_page_x,
  zero_page_y,
  absolute,
  absolute_x,
  absolute_y,
  indirect,
  indirect_x,
  indirect_y,
  relative
};

struct opcode {
  std::string_view mnemonic;
  mode addressing;
  types::byte value;
};

constexpr opcode OPCODES[] = {
  {"ADC", mode::immediate, 0x69}, {"ADC", mode::zero_page, 0x65},
  {"ADC", mode::zero_page_x, 0x75}, {"ADC", mode::absolute, 0x6D},
  {"ADC", mode::absolute_x, 0x7D}, {"ADC", mode::absolute_y, 0x79},
  {"ADC", mode::indirect_x, 0x61}, {"ADC", mode::indirect_y, 0x71},
  {"AND", mode::immediate, 0x29}, {"AND", mode::zero_page, 0x25},
  {"AND", mode::zero_page_x, 0x35}, {"AND", mode::absolute, 0x2D},
  {"AND", mode::absolute_x, 0x3D}, {"AND", mode::absolute_y, 0x39},
  {"AND", mode::indirect_x, 0x21}, {"AND", mode::indirect_y, 0x31},
  {"ASL", mode::accumulator, 0x0A}, {"ASL", mode::zero_page, 0x06},
  {"ASL", mode::zero_page_x, 0x16}, {"ASL", mode::absolute, 0x0E},
  {"ASL", mode::absolute_x, 0x1E},
  {"BCC", mode::relative, 0x90}, {"BCS", mode::relative, 0xB0},
  {"BEQ", mode::relative, 0xF0}, {"BIT", mode::zero_page, 0x24},
  {"BIT", mode::absolute, 0x2C}, {"BMI", mode::relative, 0x30},
  {"BNE", mode::relative, 0xD0}, {"BPL", mode::relative, 0x10},
  {"BRK", mode::implied, 0x00}, {"BVC", mode::relative, 0x50},
  {"BVS", mode::relative, 0x70}, {"CLC", mode::implied, 0x18},
  {"CLD", mode::implied, 0xD8}, {"CLI", mode::implied, 0x58},
  {"CLV", mode::implied, 0xB8}, {"CMP", mode::immediate, 0xC9},
  {"CMP", mode::zero_page, 0xC5}, {"CMP", mode::zero_page_x, 0xD5},
  {"CMP", mode::absolute, 0xCD}, {"CMP", mode::absolute_x, 0xDD},
  {"CMP", mode::absolute_y, 0xD9}, {"CMP", mode::indirect_x, 0xC1},
  {"CMP", mode::indirect_y, 0xD1}, {"CPX", mode::immediate, 0xE0},
  {"CPX", mode::zero_page, 0xE4}, {"CPX", mode::absolute, 0xEC},
  {"CPY", mode::immediate, 0xC0}, {"CPY", mode::zero_page, 0xC4},
  {"CPY", mode::absolute, 0xCC}, {"DEC", mode::zero_page, 0xC6},
  {"DEC", mode::zero_page_x, 0xD6}, {"DEC", mode::absolute, 0xCE},
  {"DEC", mode::absolute_x, 0xDE}, {"DEX", mode::implied, 0xCA},
  {"DEY", mode::implied, 0x88}, {"EOR", mode::immediate, 0x49},
  {"EOR", mode::zero_page, 0x45}, {"EOR", mode::zero_page_x, 0x55},
  {"EOR", mode::absolute, 0x4D}, {"EOR", mode::absolute_x, 0x5D},
  {"EOR", mode::absolute_y, 0x59}, {"EOR", mode::indirect_x, 0x41},
  {"EOR", mode::indirect_y, 0x51}, {"INC", mode::zero_page, 0xE6},
  {"INC", mode::zero_page_x, 0xF6}, {"INC", mode::absolute, 0xEE},
  {"INC", mode::absolute_x, 0xFE}, {"INX", mode::implied, 0xE8},
  {"INY", mode::implied, 0xC8}, {"JMP", mode::absolute, 0x4C},
  {"JMP", mode::indirect, 0x6C}, {"JSR", mode::absolute, 0x20},
  {"LDA", mode::immediate, 0xA9}, {"LDA", mode::zero_page, 0xA5},
  {"LDA", mode::zero_page_x, 0xB5}, {"LDA", mode::absolute, 0xAD},
  {"LDA", mode::absolute_x, 0xBD}, {"LDA", mode::absolute_y, 0xB9},
  {"LDA", mode::indirect_x, 0xA1}, {"LDA", mode::indirect_y, 0xB1},
  {"LDX", mode::immediate, 0xA2}, {"LDX", mode::zero_page, 0xA6},
  {"LDX", mode::zero_page_y, 0xB6}, {"LDX", mode::absolute, 0xAE},
  {"LDX", mode::absolute_y, 0xBE}, {"LDY", mode::immediate, 0xA0},
  {"LDY", mode::zero_page, 0xA4}, {"LDY", mode::zero_page_x, 0xB4},
  {"LDY", mode::absolute, 0xAC}, {"LDY", mode::absolute_x, 0xBC},
  {"LSR", mode::accumulator, 0x4A}, {"LSR", mode::zero_page, 0x46},
  {"LSR", mode::zero_page_x, 0x56}, {"LSR", mode::absolute, 0x4E},
  {"LSR", mode::absolute_x, 0x5E}, {"NOP", mode::implied, 0xEA},
  {"ORA", mode::immediate, 0x09}, {"ORA", mode::zero_page, 0x05},
  {"ORA", mode::zero_page_x, 0x15}, {"ORA", mode::absolute, 0x0D},
  {"ORA", mode::absolute_x, 0x1D}, {"ORA", mode::absolute_y, 0x19},
  {"ORA", mode::indirect_x, 0x01}, {"ORA", mode::indirect_y, 0x11},
  {"PHA", mode::implied, 0x48}, {"PHP", mode::implied, 0x08},
  {"PLA", mode::implied, 0x68}, {"PLP", mode::implied, 0x28},
  {"ROL", mode::accumulator, 0x2A}, {"ROL", mode::zero_page, 0x26},
  {"ROL", mode::zero_page_x, 0x36}, {"ROL", mode::absolute, 0x2E},
  {"ROL", mode::absolute_x, 0x3E}, {"ROR", mode::accumulator, 0x6A},
  {"ROR", mode::zero_page, 0x66}, {"ROR", mode::zero_page_x, 0x76},
  {"ROR", mode::absolute, 0x6E}, {"ROR", mode::absolute_x, 0x7E},
  {"RTI", mode::implied, 0x40}, {"RTS", mode::implied, 0x60},
  {"SBC", mode::immediate, 0xE9}, {"SBC", mode::zero_page, 0xE5},
  {"SBC", mode::zero_page_x, 0xF5}, {"SBC", mode::absolute, 0xED},
  {"SBC", mode::absolute_x, 0xFD}, {"SBC", mode::absolute_y, 0xF9},
  {"SBC", mode::indirect_x, 0xE1}, {"SBC", mode::indirect_y, 0xF1},
  {"SEC", mode::implied, 0x38}, {"SED", mode::implied, 0xF8},
  {"SEI", mode::implied, 0x78}, {"STA", mode::zero_page, 0x85},
  {"STA", mode::zero_page_x, 0x95}, {"STA", mode::absolute, 0x8D},
  {"STA", mode::absolute_x, 0x9D}, {"STA", mode::absolute_y, 0x99},
  {"STA", mode::indirect_x, 0x81}, {"STA", mode::indirect_y, 0x91},
  {"STX", mode::zero_page, 0x86}, {"STX", mode::zero_page_y, 0x96},
  {"STX", mode::absolute, 0x8E}, {"STY", mode::zero_page, 0x84},
  {"STY", mode::zero_page_x, 0x94}, {"STY", mode::absolute, 0x8C},
  {"TAX", mode::implied, 0xAA}, {"TAY", mode::implied, 0xA8},
  {"TSX", mode::implied, 0xBA}, {"TXA", mode::implied, 0x8A},
  {"TXS", mode::implied, 0x9A}, {"TYA", mode::implied, 0x98}
};

struct source_location {
  std::filesystem::path file;
  std::size_t line = 0;
};

struct statement {
  enum class kind { origin, define, byte_data, word_data, text_data, instruction };
  kind type;
  source_location location;
  std::string name;
  std::string operand;
};

struct definition {
  std::string expression;
  source_location location;
};

class assembly_error final : public std::runtime_error {
public:
  assembly_error(source_location const& location, std::string const& message)
    : std::runtime_error(location.file.string() + ":" +
                         std::to_string(location.line) + ": " + message) {}
};

std::string trim(std::string_view text) {
  const auto first = text.find_first_not_of(" \t\r\n");
  if (first == std::string_view::npos) return {};
  const auto last = text.find_last_not_of(" \t\r\n");
  return std::string(text.substr(first, last - first + 1));
}

std::string uppercase(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
    return static_cast<char>(std::toupper(ch));
  });
  return text;
}

std::string strip_comment(std::string_view line) {
  char quote = '\0';
  bool escaped = false;
  for (std::size_t index = 0; index < line.size(); ++index) {
    const char ch = line[index];
    if (escaped) {
      escaped = false;
    } else if (ch == '\\' && quote != '\0') {
      escaped = true;
    } else if ((ch == '\'' || ch == '"') && (quote == '\0' || quote == ch)) {
      quote = quote == '\0' ? ch : '\0';
    } else if (ch == ';' && quote == '\0') {
      return std::string(line.substr(0, index));
    }
  }
  return std::string(line);
}

std::size_t find_outside_quotes(std::string_view text, char needle) {
  char quote = '\0';
  bool escaped = false;
  int parentheses = 0;
  for (std::size_t index = 0; index < text.size(); ++index) {
    const char ch = text[index];
    if (escaped) {
      escaped = false;
    } else if (ch == '\\' && quote != '\0') {
      escaped = true;
    } else if ((ch == '\'' || ch == '"') && (quote == '\0' || quote == ch)) {
      quote = quote == '\0' ? ch : '\0';
    } else if (quote == '\0') {
      if (ch == '(') ++parentheses;
      else if (ch == ')') --parentheses;
      else if (ch == needle && parentheses == 0) return index;
    }
  }
  return std::string_view::npos;
}

std::vector<std::string> split_values(std::string_view text,
                                      source_location const& location) {
  std::vector<std::string> values;
  if (trim(text).empty()) return values;
  for (;;) {
    const auto comma = find_outside_quotes(text, ',');
    const auto value = trim(comma == std::string_view::npos
                              ? text : text.substr(0, comma));
    if (value.empty()) throw assembly_error(location, "Expected a value.");
    values.push_back(value);
    if (comma == std::string_view::npos) break;
    text.remove_prefix(comma + 1);
    if (trim(text).empty()) {
      throw assembly_error(location, "Expected a value after ','.");
    }
  }
  return values;
}

int escape_character(char ch) {
  switch (ch) {
    case 'n': return '\n';
    case 'r': return '\r';
    case 't': return '\t';
    case '0': return '\0';
    case '\\': return '\\';
    case '\'': return '\'';
    case '"': return '"';
    default: return -1;
  }
}

bool parse_quoted(std::string_view expression, char quote,
                  std::vector<types::byte>& bytes) {
  if (expression.size() < 2 || expression.front() != quote ||
      expression.back() != quote) return false;
  for (std::size_t index = 1; index + 1 < expression.size(); ++index) {
    unsigned char value = static_cast<unsigned char>(expression[index]);
    if (expression[index] == '\\') {
      if (++index + 1 >= expression.size()) return false;
      const int escaped = escape_character(expression[index]);
      if (escaped < 0) return false;
      value = static_cast<unsigned char>(escaped);
    }
    bytes.push_back(value);
  }
  return true;
}

bool parse_integer(std::string_view expression, std::int64_t& result) {
  std::string text = trim(expression);
  if (text.empty()) return false;

  bool negative = false;
  if (text.front() == '+' || text.front() == '-') {
    negative = text.front() == '-';
    text.erase(text.begin());
    if (text.empty()) return false;
  }

  int base = 10;
  if (text.front() == '$') {
    base = 16;
    text.erase(text.begin());
  } else if (text.front() == '%') {
    base = 2;
    text.erase(text.begin());
  } else if (text.size() > 2 && text[0] == '0' &&
             (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.erase(0, 2);
  }
  if (text.empty()) return false;

  std::uint64_t value = 0;
  for (unsigned char ch : text) {
    unsigned digit;
    if (ch >= '0' && ch <= '9') digit = ch - '0';
    else if (ch >= 'a' && ch <= 'f') digit = ch - 'a' + 10;
    else if (ch >= 'A' && ch <= 'F') digit = ch - 'A' + 10;
    else return false;
    if (digit >= static_cast<unsigned>(base) ||
        value > (static_cast<std::uint64_t>(INT64_MAX) - digit) /
                  static_cast<unsigned>(base)) return false;
    value = value * static_cast<unsigned>(base) + digit;
  }

  if (negative) {
    if (value > static_cast<std::uint64_t>(INT64_MAX)) return false;
    result = -static_cast<std::int64_t>(value);
  } else {
    if (value > static_cast<std::uint64_t>(INT64_MAX)) return false;
    result = static_cast<std::int64_t>(value);
  }
  return true;
}

bool resolve_value(std::string_view expression,
                   std::map<std::string, std::uint32_t> const& labels,
                   std::map<std::string, definition> const& definitions,
                   std::vector<std::string>& resolving,
                   std::int64_t& result) {
  const std::string normalized = trim(expression);
  std::vector<types::byte> character;
  if (parse_quoted(normalized, '\'', character)) {
    if (character.size() != 1) return false;
    result = character.front();
    return true;
  }
  if (parse_integer(normalized, result)) return true;

  if (const auto label = labels.find(normalized); label != labels.end()) {
    result = label->second;
    return true;
  }
  const auto constant = definitions.find(normalized);
  if (constant == definitions.end()) return false;
  if (std::find(resolving.begin(), resolving.end(), normalized) != resolving.end()) {
    throw assembly_error(constant->second.location,
                         "Cyclic .define involving '" + normalized + "'.");
  }
  resolving.push_back(normalized);
  const bool resolved = resolve_value(constant->second.expression, labels,
                                      definitions, resolving, result);
  resolving.pop_back();
  return resolved;
}

std::int64_t require_value(std::string const& expression,
                           source_location const& location,
                           std::map<std::string, std::uint32_t> const& labels,
                           std::map<std::string, definition> const& definitions,
                           bool allow_unresolved,
                           bool& unresolved) {
  std::vector<std::string> resolving;
  std::int64_t value = 0;
  if (resolve_value(expression, labels, definitions, resolving, value)) return value;
  if (allow_unresolved) {
    unresolved = true;
    return 0;
  }
  throw assembly_error(location, "Unknown symbol or invalid literal '" +
                                 trim(expression) + "'.");
}

bool parse_string(std::string_view expression, std::vector<types::byte>& bytes) {
  bytes.clear();
  return parse_quoted(expression, '"', bytes);
}

bool valid_byte(std::int64_t value) {
  return value >= -128 && value <= 0xFF;
}

bool valid_word(std::int64_t value) {
  return value >= -32768 && value <= 0xFFFF;
}

std::vector<types::byte> string_bytes(std::string_view expression,
                                     source_location const& location) {
  std::vector<types::byte> result;
  if (!parse_string(expression, result)) {
    throw assembly_error(location, "Expected a quoted string.");
  }
  return result;
}

std::string canonical_path(std::filesystem::path const& path) {
  std::error_code error;
  const auto absolute = std::filesystem::absolute(path, error);
  return (error ? path : absolute).lexically_normal().string();
}

class assembly {
public:
  explicit assembly(std::filesystem::path input) : m_input(std::move(input)) {}

  std::vector<types::byte> compile() {
    std::vector<statement> statements;
    std::vector<std::string> include_stack;
    load_file(m_input, statements, include_stack);
    collect_definitions(statements);

    std::map<std::string, std::uint32_t> labels;
    for (unsigned pass = 0; pass < 16; ++pass) {
      const auto next_labels = layout(statements, labels);
      if (next_labels == labels) {
        labels = next_labels;
        return emit(statements, labels);
      }
      labels = next_labels;
    }
    throw assembly_error({m_input, 1},
                         "Addressing modes did not stabilize; check forward labels.");
  }

private:
  struct parsed_operand {
    mode addressing;
    std::string expression;
    bool has_value;
  };

  std::filesystem::path m_input;
  std::map<std::string, definition> m_definitions;

  static std::string read_word(std::string& line) {
    line = trim(line);
    if (line.empty()) return {};
    const auto end = line.find_first_of(" \t");
    const std::string word = line.substr(0, end);
    line = end == std::string::npos ? std::string{} : trim(line.substr(end));
    return word;
  }

  void load_file(std::filesystem::path const& path,
                 std::vector<statement>& statements,
                 std::vector<std::string>& include_stack) {
    const auto resolved_path = path.is_absolute()
      ? path : std::filesystem::absolute(path);
    const auto key = canonical_path(resolved_path);
    if (std::find(include_stack.begin(), include_stack.end(), key) !=
        include_stack.end()) {
      throw assembly_error({resolved_path, 1}, "Recursive .include detected.");
    }

    std::ifstream input(resolved_path);
    if (!input) {
      throw assembly_error({resolved_path, 1}, "Unable to open source file.");
    }
    include_stack.push_back(key);

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
      ++line_number;
      line = trim(strip_comment(line));
      if (line.empty()) continue;
      const source_location location{resolved_path, line_number};

      std::string directive_line = line;
      const auto first = read_word(directive_line);
      if (uppercase(first) == ".INCLUDE") {
        std::vector<types::byte> path_bytes;
        if (!parse_string(directive_line, path_bytes) || path_bytes.empty()) {
          throw assembly_error(location,
                               ".include expects one non-empty quoted path.");
        }
        std::string include_name(path_bytes.begin(), path_bytes.end());
        load_file(resolved_path.parent_path() / include_name, statements,
                  include_stack);
        continue;
      }

      parse_line(std::move(line), location, statements);
    }
    if (input.bad()) {
      throw assembly_error({resolved_path, line_number},
                           "Error while reading source file.");
    }
    include_stack.pop_back();
  }

  void parse_line(std::string line, source_location const& location,
                  std::vector<statement>& statements) {
    for (;;) {
      const auto colon = find_outside_quotes(line, ':');
      if (colon == std::string::npos) break;
      const auto whitespace = line.find_first_of(" \t");
      if (whitespace != std::string::npos && whitespace < colon) break;
      const std::string name = trim(std::string_view(line).substr(0, colon));
      if (!valid_identifier(name)) {
        throw assembly_error(location, "Invalid label '" + name + "'.");
      }
      statements.push_back({statement::kind::define, location, name, {}});
      line = trim(std::string_view(line).substr(colon + 1));
      if (line.empty()) return;
    }

    std::string rest = line;
    const std::string first = read_word(rest);
    const std::string directive = uppercase(first);
    if (directive == ".ORG") {
      if (rest.empty()) throw assembly_error(location, ".org expects an address.");
      statements.push_back({statement::kind::origin, location, {}, rest});
    } else if (directive == ".DEFINE") {
      std::string name = read_word(rest);
      if (!name.empty() && name.back() == ',') {
        name.pop_back();
      }
      if (!rest.empty() && rest.front() == ',') {
        rest = trim(std::string_view(rest).substr(1));
      }
      if (!valid_identifier(name) || rest.empty()) {
        throw assembly_error(location, ".define expects NAME and a value.");
      }
      statements.push_back({statement::kind::define, location, name, rest});
    } else if (directive == ".BYTE" || directive == ".WORD" ||
               directive == ".TEXT") {
      if (rest.empty()) {
        throw assembly_error(location, first + " expects at least one value.");
      }
      const auto kind = directive == ".BYTE" ? statement::kind::byte_data :
                        directive == ".WORD" ? statement::kind::word_data :
                                                statement::kind::text_data;
      statements.push_back({kind, location, {}, rest});
    } else if (!first.empty() && first.front() == '.') {
      throw assembly_error(location, "Unknown directive '" + first + "'.");
    } else {
      statements.push_back({statement::kind::instruction, location,
                            uppercase(first), rest});
    }
  }

  static bool valid_identifier(std::string const& name) {
    if (name.empty() ||
        !(std::isalpha(static_cast<unsigned char>(name.front())) ||
          name.front() == '_')) return false;
    return std::all_of(name.begin() + 1, name.end(), [](unsigned char ch) {
      return std::isalnum(ch) || ch == '_';
    });
  }

  void collect_definitions(std::vector<statement> const& statements) {
    std::set<std::string> labels;
    for (const auto& current : statements) {
      if (current.type == statement::kind::define && current.operand.empty()) {
        labels.insert(current.name);
      }
    }
    for (const auto& current : statements) {
      if (current.type != statement::kind::define || current.operand.empty()) {
        continue;
      }
      if (!valid_identifier(current.name)) {
        throw assembly_error(current.location, "Invalid symbol name '" +
                                               current.name + "'.");
      }
      if (m_definitions.contains(current.name)) {
        throw assembly_error(current.location, "Duplicate .define '" +
                                               current.name + "'.");
      }
      if (labels.contains(current.name)) {
        throw assembly_error(current.location, "Symbol '" + current.name +
                                               "' is both a label and a .define.");
      }
      m_definitions.emplace(current.name,
                            definition{current.operand, current.location});
    }
  }

  std::vector<std::string> values(std::string const& text,
                                 source_location const& location) const {
    return split_values(text, location);
  }

  parsed_operand parse_operand(std::string operand,
                               source_location const& location) const {
    operand = trim(operand);
    if (operand.empty()) return {mode::implied, {}, false};
    if (operand.front() == '#') {
      const auto expression = trim(std::string_view(operand).substr(1));
      if (expression.empty()) {
        throw assembly_error(location, "Immediate addressing needs a value.");
      }
      return {mode::immediate, expression, true};
    }
    if (uppercase(operand) == "A") {
      return {mode::accumulator, {}, false};
    }

    if (operand.front() == '(' && operand.back() == ')' ) {
      const std::string inside = trim(std::string_view(operand).substr(
        1, operand.size() - 2));
      const auto comma = find_outside_quotes(inside, ',');
      if (comma == std::string::npos) return {mode::indirect, inside, true};
      const auto expression = trim(std::string_view(inside).substr(0, comma));
      const auto index = uppercase(trim(std::string_view(inside).substr(comma + 1)));
      if (index != "X") {
        throw assembly_error(location, "Expected ,X in indexed-indirect operand.");
      }
      return {mode::indirect_x, expression, true};
    }

    if (operand.back() == 'Y' || operand.back() == 'y') {
      const auto comma = find_outside_quotes(operand, ',');
      if (comma != std::string::npos) {
        const auto before = trim(std::string_view(operand).substr(0, comma));
        if (!before.empty() && before.back() == ')') {
          if (before.front() != '(') {
            throw assembly_error(location, "Malformed indirect-indexed operand.");
          }
          return {mode::indirect_y,
                  trim(std::string_view(before).substr(1, before.size() - 2)),
                  true};
        }
      }
    }

    const auto comma = find_outside_quotes(operand, ',');
    if (comma != std::string::npos) {
      const std::string expression =
        trim(std::string_view(operand).substr(0, comma));
      const std::string index =
        uppercase(trim(std::string_view(operand).substr(comma + 1)));
      if (index == "X") return {mode::absolute_x, expression, true};
      if (index == "Y") return {mode::absolute_y, expression, true};
      throw assembly_error(location, "Expected ,X or ,Y index register.");
    }
    return {mode::absolute, operand, true};
  }

  bool has_opcode(std::string const& mnemonic, mode addressing) const {
    return std::any_of(std::begin(OPCODES), std::end(OPCODES),
      [&](opcode const& candidate) {
        return candidate.mnemonic == mnemonic &&
               candidate.addressing == addressing;
      });
  }

  opcode find_opcode(std::string const& mnemonic, mode addressing,
                     source_location const& location) const {
    const auto found = std::find_if(std::begin(OPCODES), std::end(OPCODES),
      [&](opcode const& candidate) {
        return candidate.mnemonic == mnemonic &&
               candidate.addressing == addressing;
      });
    if (found == std::end(OPCODES)) {
      throw assembly_error(location, "Unsupported addressing mode for " +
                                     mnemonic + ".");
    }
    return *found;
  }

  mode select_mode(statement const& current,
                   std::map<std::string, std::uint32_t> const& labels,
                   bool allow_unresolved, bool& unresolved) const {
    auto operand = parse_operand(current.operand, current.location);
    if (!operand.has_value) {
      if (has_opcode(current.name, mode::implied)) return mode::implied;
      if (has_opcode(current.name, mode::accumulator)) return mode::accumulator;
      throw assembly_error(current.location,
                           "Instruction " + current.name + " needs an operand.");
    }
    if (has_opcode(current.name, mode::relative)) {
      if (operand.addressing != mode::absolute) {
        throw assembly_error(current.location,
                             "Branch instructions require a direct target address.");
      }
      return mode::relative;
    }
    if (operand.addressing == mode::immediate ||
        operand.addressing == mode::indirect ||
        operand.addressing == mode::indirect_x ||
        operand.addressing == mode::indirect_y) {
      return operand.addressing;
    }
    if (operand.addressing == mode::absolute_x ||
        operand.addressing == mode::absolute_y) {
      std::int64_t value = require_value(operand.expression, current.location,
        labels, m_definitions, allow_unresolved, unresolved);
      const mode zero_page = operand.addressing == mode::absolute_x
        ? mode::zero_page_x : mode::zero_page_y;
      const mode absolute = operand.addressing;
      if (unresolved) return absolute;
      if (valid_byte(value) && has_opcode(current.name, zero_page)) {
        return zero_page;
      }
      return absolute;
    }

    std::int64_t value = require_value(operand.expression, current.location,
      labels, m_definitions, allow_unresolved, unresolved);
    if (unresolved || !valid_byte(value)) return mode::absolute;
    if (has_opcode(current.name, mode::zero_page)) return mode::zero_page;
    return mode::absolute;
  }

  std::map<std::string, std::uint32_t> layout(
      std::vector<statement> const& statements,
      std::map<std::string, std::uint32_t> const& previous_labels) const {
    std::map<std::string, std::uint32_t> labels;
    std::set<std::string> names;
    std::uint32_t address = 0;
    for (const auto& current : statements) {
      if (current.type == statement::kind::define) {
        if (!current.operand.empty()) continue;
        if (!names.insert(current.name).second) {
          throw assembly_error(current.location, "Duplicate label '" +
                                                 current.name + "'.");
        }
        labels[current.name] = address;
        continue;
      }
      if (current.type == statement::kind::origin) {
        bool unresolved = false;
        const auto origin = require_value(current.operand, current.location,
          labels, m_definitions, false, unresolved);
        if (origin < 0 || origin >= static_cast<std::int64_t>(MEMORY_SIZE)) {
          throw assembly_error(current.location,
                               ".org address must be in 0x0000-0xFFFF.");
        }
        address = static_cast<std::uint32_t>(origin);
      } else if (current.type == statement::kind::byte_data) {
        for (const auto& value : values(current.operand, current.location)) {
          std::vector<types::byte> text;
          if (!parse_string(value, text)) {
            bool unresolved = false;
            (void)require_value(value, current.location, previous_labels,
                                m_definitions, true, unresolved);
            ++address;
          } else {
            address += static_cast<std::uint32_t>(text.size());
          }
        }
      } else if (current.type == statement::kind::word_data) {
        address += static_cast<std::uint32_t>(
          values(current.operand, current.location).size() * 2);
      } else if (current.type == statement::kind::text_data) {
        for (const auto& value : values(current.operand, current.location)) {
          std::vector<types::byte> text;
          if (!parse_string(value, text)) {
            throw assembly_error(current.location, ".text expects quoted strings.");
          }
          address += static_cast<std::uint32_t>(text.size());
        }
      } else if (current.type == statement::kind::instruction) {
        bool unresolved = false;
        const auto addressing = select_mode(current, previous_labels, true,
                                             unresolved);
        address += addressing == mode::implied || addressing == mode::accumulator
          ? 1u
          : addressing == mode::absolute || addressing == mode::absolute_x ||
            addressing == mode::absolute_y || addressing == mode::indirect
            ? 3u : 2u;
      }
      if (address > MEMORY_SIZE) {
        throw assembly_error(current.location,
                             "Output exceeds the 64 KiB address space.");
      }
    }
    return labels;
  }

  std::vector<types::byte> emit(
      std::vector<statement> const& statements,
      std::map<std::string, std::uint32_t> const& labels) const {
    std::vector<types::byte> memory(MEMORY_SIZE, 0);
    std::uint32_t address = 0;
    for (const auto& current : statements) {
      if (current.type == statement::kind::define) continue;
      if (current.type == statement::kind::origin) {
        bool unresolved = false;
        address = static_cast<std::uint32_t>(require_value(current.operand,
          current.location, labels, m_definitions, false, unresolved));
      } else if (current.type == statement::kind::byte_data) {
        for (const auto& value : values(current.operand, current.location)) {
          std::vector<types::byte> text;
          if (parse_string(value, text)) {
            for (const auto byte : text) memory.at(address++) = byte;
          } else {
            bool unresolved = false;
            const auto number = require_value(value, current.location, labels,
              m_definitions, false, unresolved);
            if (!valid_byte(number)) {
              throw assembly_error(current.location, ".byte value is out of range.");
            }
            memory.at(address++) = static_cast<types::byte>(number);
          }
        }
      } else if (current.type == statement::kind::word_data) {
        for (const auto& value : values(current.operand, current.location)) {
          bool unresolved = false;
          const auto number = require_value(value, current.location, labels,
            m_definitions, false, unresolved);
          if (!valid_word(number)) {
            throw assembly_error(current.location, ".word value is out of range.");
          }
          memory.at(address++) = static_cast<types::byte>(number);
          memory.at(address++) = static_cast<types::byte>(number >> 8);
        }
      } else if (current.type == statement::kind::text_data) {
        for (const auto& value : values(current.operand, current.location)) {
          const auto text = string_bytes(value, current.location);
          for (const auto byte : text) memory.at(address++) = byte;
        }
      } else if (current.type == statement::kind::instruction) {
        bool unresolved = false;
        const auto addressing = select_mode(current, labels, false, unresolved);
        const auto selected = find_opcode(current.name, addressing,
                                          current.location);
        memory.at(address++) = selected.value;
        if (addressing == mode::implied || addressing == mode::accumulator) {
          continue;
        }

        auto operand = parse_operand(current.operand, current.location);
        std::int64_t value = require_value(operand.expression, current.location,
          labels, m_definitions, false, unresolved);
        if (addressing == mode::relative) {
          const auto offset = value - static_cast<std::int64_t>(address + 1);
          if (offset < -128 || offset > 127) {
            throw assembly_error(current.location,
                                 "Branch target is outside the -128..127 byte range.");
          }
          memory.at(address++) = static_cast<types::byte>(offset);
        } else if (addressing == mode::immediate ||
                   addressing == mode::zero_page ||
                   addressing == mode::zero_page_x ||
                   addressing == mode::zero_page_y ||
                   addressing == mode::indirect_x ||
                   addressing == mode::indirect_y) {
          if (!valid_byte(value)) {
            throw assembly_error(current.location,
                                 "8-bit operand is out of range.");
          }
          memory.at(address++) = static_cast<types::byte>(value);
        } else {
          if (!valid_word(value)) {
            throw assembly_error(current.location,
                                 "16-bit operand is out of range.");
          }
          memory.at(address++) = static_cast<types::byte>(value);
          memory.at(address++) = static_cast<types::byte>(value >> 8);
        }
      }
    }
    return memory;
  }
};

} // namespace

std::optional<std::string> assembler::compiler::assemble(
    std::filesystem::path const& input, memory_image& memory) const {
  try {
    assembly source(input);
    const auto compiled_memory = source.compile();
    std::copy(compiled_memory.begin(), compiled_memory.end(), memory.begin());
  } catch (assembly_error const& error) {
    return error.what();
  } catch (std::filesystem::filesystem_error const& error) {
    return error.what();
  } catch (std::exception const& error) {
    return std::string("Assembly failed: ") + error.what();
  }
  return std::nullopt;
}

bool assembler::compiler::is_assembly_source(
    std::filesystem::path const& input_path) {
  auto extension = input_path.extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(),
    [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
  const bool assembly_extension =
    extension == ".asm" || extension == ".s" || extension == ".6502";

  std::ifstream input(input_path, std::ios::binary);
  if (!input) return false;

  bool text_file = true;
  bool has_assembly_syntax = false;
  std::string line;
  while (std::getline(input, line)) {
    for (unsigned char ch : line) {
      if (ch != '\t' && ch != '\r' && (ch < 0x20 || ch > 0x7E)) {
        text_file = false;
        break;
      }
    }
    if (!text_file) return false;

    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos) continue;
    const auto token_end = line.find_first_of(" \t\r", first);
    const std::string token = uppercase(line.substr(first, token_end - first));
    const bool known_mnemonic = std::any_of(std::begin(OPCODES), std::end(OPCODES),
      [&](opcode const& candidate) { return candidate.mnemonic == token; });
    if (token.front() == ';' || token.front() == '.' ||
        token.find(':') != std::string::npos || known_mnemonic) {
      has_assembly_syntax = true;
    }
  }
  if (input.bad()) return false;
  return assembly_extension || has_assembly_syntax;
}

std::optional<std::string> assembler::compiler::assemble(
    std::filesystem::path const& input, std::filesystem::path const& output) const {
  try {
    if (canonical_path(input) == canonical_path(output)) {
      return "Input and output files must be different.";
    }
    memory_image memory{};
    if (const auto error = assemble(input, memory)) return error;
    std::ofstream binary(output, std::ios::binary | std::ios::trunc);
    if (!binary) return "Unable to open output file '" + output.string() + "'.";
    binary.write(reinterpret_cast<char const*>(memory.data()),
                 static_cast<std::streamsize>(memory.size()));
    binary.flush();
    if (!binary) return "Unable to write the complete binary to '" +
                        output.string() + "'.";
  } catch (assembly_error const& error) {
    return error.what();
  } catch (std::filesystem::filesystem_error const& error) {
    return error.what();
  } catch (std::exception const& error) {
    return std::string("Assembly failed: ") + error.what();
  }
  return std::nullopt;
}
