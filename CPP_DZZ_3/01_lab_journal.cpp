#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

class LabError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

class ParseError : public LabError {
 public:
  using LabError::LabError;
};

class RangeError : public LabError {
 public:
  using LabError::LabError;
};

class StateError : public LabError {
 public:
  using LabError::LabError;
};

struct LabRecord {
  int id;
  int score;
};

std::ostream& operator<<(std::ostream& output, const LabRecord& record) {
  return output << record.id << ':' << record.score;
}

int ReadInteger(std::istream& input) {
  std::string token;
  if (!(input >> token)) {
    throw ParseError("missing arguments");
  }

  std::istringstream number(token);
  int value = 0;
  if (!(number >> value) || !number.eof()) {
    throw ParseError("expected an integer");
  }
  return value;
}

void RequireEnd(std::istream& input) {
  if (!(input >> std::ws).eof()) {
    throw ParseError("unexpected arguments");
  }
}

void PrintJournal(const std::vector<LabRecord>& journal) {
  if (journal.empty()) {
    std::cout << "(empty)\n";
    return;
  }

  const char* separator = "";
  for (const LabRecord& record : journal) {
    std::cout << separator << record;
    separator = " ";
  }
  std::cout << '\n';
}

void PrintBest(const std::vector<LabRecord>& journal) {
  const auto best = std::max_element(
      journal.begin(), journal.end(),
      [](const LabRecord& left, const LabRecord& right) {
        return left.score < right.score;
      });
  if (best == journal.end()) {
    throw StateError("empty journal");
  }
  std::cout << *best << '\n';
}

bool RunCommand(std::istream& input, std::vector<LabRecord>& journal) {
  std::string command;
  if (!(input >> command)) {
    return true;
  }

  if (command == "add") {
    const int id = ReadInteger(input);
    const int score = ReadInteger(input);
    RequireEnd(input);
    if (score < 0 || score > 10) {
      throw RangeError("score out of range");
    }
    journal.push_back({id, score});
  } else if (command == "undo") {
    RequireEnd(input);
    if (journal.empty()) {
      throw StateError("nothing to undo");
    }
    journal.pop_back();
  } else if (command == "list") {
    RequireEnd(input);
    PrintJournal(journal);
  } else if (command == "best") {
    RequireEnd(input);
    PrintBest(journal);
  } else if (command == "stop") {
    RequireEnd(input);
    return false;
  } else {
    throw ParseError("unknown command");
  }
  return true;
}

int main() {
  std::vector<LabRecord> journal;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    try {
      if (!RunCommand(input, journal)) {
        break;
      }
    } catch (const LabError& error) {
      std::cout << "error: " << error.what() << '\n';
    }
  }
}
