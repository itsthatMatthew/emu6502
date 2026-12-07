#include "assembler.hpp"
#include "common/addressing.hpp"
#include "common/types.hpp"
#include <algorithm>
#include <functional>
#include <istream>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

using namespace std;

struct org {
  types::word address;
};
struct symbol {
  vector<types::byte> value;
};
struct label {
  string name;
};
struct instruction {
  string mnemonic;
  addressing_modes addressing_mode;
  optional<types::word> operand;
};

struct source_location {
  string file;
  size_t line;
};

struct token : std::variant<org, symbol, label, instruction> {
  source_location sl;
};

static types::word to_word(string str) {
  size_t pos = 0;
  switch (str[0])
  {
  case '$': return stoul(str, &pos, 16);
  case '%': return stoul(str, &pos, 2);
  case '\'': return str[1];
  default: return stoul(str, &pos);
  }
}

static vector<types::byte> byte_stream(vector<string> tokens) {
  
}

static map<string, function<token(vector<string>)>> directives = {
  { ".org", [](vector<string> tokens) { return token{ org{ to_word(tokens[1]) } }; } },
  { ".byte", [](vector<string> tokens) { return token{ symbol{  } }; } },
  { ".word", [](vector<string> tokens) { return token{ symbol{  } }; } },
  { ".text", [](vector<string> tokens) { return token{ symbol{  } }; } }
};

static std::vector<std::string> tokenize_line(std::string line) {
  line = line.substr(line.find_first_not_of(" \t"));
  line = line.substr(0, line.find_first_of(';'));
  line = line.substr(0, line.find_last_of(" \t"));

  std::vector<std::string> tokens;
  std::string::size_type first_whitespace = 0;
  while ((first_whitespace = std::min(line.find(' '), line.find('\t'))) != std::string::npos)
  {
    if (first_whitespace == 0) {
        line = line.substr(1);
    }
    else {
        tokens.push_back(line.substr(0, first_whitespace));
        line = line.substr(first_whitespace);
    }
  }

  if (first_whitespace == std::string::npos) {
      tokens.push_back(line);
  }

  return tokens;
}

std::optional<std::string> assembler::assemble(std::istream& is, std::ostream& os)
{
  std::vector<token> tokens;
  types::word address = 0;
  std::vector<label> labels;
  
  std::string line;
  while (std::getline(is, line)) {
    auto line_tokens = tokenize_line(line);

    if (line_tokens.size() == 0) continue;

    if (line_tokens[0][0] == '.') {
      tokens.push_back(directives[line_tokens[0]](line_tokens));
    }
  }
}
