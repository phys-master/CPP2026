#include <algorithm>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Request {
  int id;
  int course;
  int priority;
};

class IsCourse {
 public:
  explicit IsCourse(int course) : course_(course) {}

  bool operator()(const Request& request) const {
    return request.course == course_;
  }

 private:
  int course_;
};

void FilterRequests(std::vector<Request>& requests,
                    const std::function<bool(const Request&)>& keep) {
  std::erase_if(requests, [&keep](const Request& request) {
    return !keep(request);
  });
}

bool ReadInteger(std::istream& input, int& value) {
  std::string token;
  if (!(input >> token)) {
    return false;
  }
  std::istringstream number(token);
  return (number >> value) && number.eof();
}

bool AtEnd(std::istream& input) {
  return (input >> std::ws).eof();
}

void PrintRequests(const std::vector<Request>& requests) {
  if (requests.empty()) {
    std::cout << "(empty)\n";
    return;
  }

  const char* separator = "";
  for (const Request& request : requests) {
    std::cout << separator << request.id << ':' << request.course << ':'
              << request.priority;
    separator = " ";
  }
  std::cout << '\n';
}

bool RunCommand(const std::string& command, std::istream& input,
                std::vector<Request>& requests) {
  if (command == "add") {
    Request request{};
    if (!ReadInteger(input, request.id) || !ReadInteger(input, request.course) ||
        !ReadInteger(input, request.priority) || !AtEnd(input)) {
      return false;
    }
    requests.push_back(request);
  } else if (command == "print" && AtEnd(input)) {
    PrintRequests(requests);
  } else if (command == "filter_course") {
    int course = 0;
    if (!ReadInteger(input, course) || !AtEnd(input)) {
      return false;
    }
    FilterRequests(requests, IsCourse(course));
  } else if (command == "sort_priority" && AtEnd(input)) {
    std::stable_sort(requests.begin(), requests.end(),
                     [](const Request& left, const Request& right) {
                       return left.priority > right.priority;
                     });
  } else if (command == "filter_priority") {
    int minimum = 0;
    if (!ReadInteger(input, minimum) || !AtEnd(input)) {
      return false;
    }
    FilterRequests(requests, [minimum](const Request& request) {
      return request.priority >= minimum;
    });
  } else {
    return false;
  }
  return true;
}

int main() {
  std::vector<Request> requests;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command)) {
      continue;
    }
    if (command == "quit" && AtEnd(input)) {
      break;
    }
    if (!RunCommand(command, input, requests)) {
      std::cout << "error\n";
    }
  }
}
