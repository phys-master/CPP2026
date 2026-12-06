#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <typename T>
concept PairElement = std::equality_comparable<T> &&
    requires(std::ostream& output, const T& value) {
      { output << value } -> std::same_as<std::ostream&>;
    };

template <PairElement First, PairElement Second>
class Pair {
 public:
  First first;
  Second second;

  template <typename F, typename S>
    requires std::constructible_from<First, F&&> &&
             std::constructible_from<Second, S&&>
  Pair(F&& first_value, S&& second_value)
      : first(std::forward<F>(first_value)),
        second(std::forward<S>(second_value)) {}

  bool operator==(const Pair& other) const {
    return first == other.first && second == other.second;
  }

  friend std::ostream& operator<<(std::ostream& output, const Pair& pair) {
    return output << '(' << pair.first << ", " << pair.second << ')';
  }

  Pair<Second, First> Swapped() const
    requires std::constructible_from<First, const First&> &&
             std::constructible_from<Second, const Second&>
  {
    return {second, first};
  }
};

using RoomEntry = Pair<std::string, int>;
using CourseEntry = Pair<int, std::string>;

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

template <typename Entry>
void PrintJournal(const std::vector<Entry>& journal) {
  const char* separator = "";
  for (const Entry& entry : journal) {
    std::cout << separator << entry;
    separator = " ";
  }
  std::cout << '\n';
}

template <typename Entry>
bool PrintEquality(const std::vector<Entry>& journal, int i, int j) {
  if (i < 0 || j < 0) {
    return false;
  }
  const auto left = static_cast<std::size_t>(i);
  const auto right = static_cast<std::size_t>(j);
  if (left >= journal.size() || right >= journal.size()) {
    return false;
  }
  std::cout << (journal[left] == journal[right] ? "equal\n" : "not equal\n");
  return true;
}

bool PutRoom(std::istream& input, std::vector<RoomEntry>& rooms) {
  std::string name;
  int room_number = 0;
  if (!(input >> name) || !ReadInteger(input, room_number) || !AtEnd(input)) {
    return false;
  }
  rooms.emplace_back(std::move(name), room_number);
  return true;
}

bool PutCourse(std::istream& input, std::vector<CourseEntry>& courses) {
  int slot = 0;
  std::string title;
  if (!ReadInteger(input, slot) || !std::getline(input >> std::ws, title)) {
    return false;
  }
  title.resize(title.find_last_not_of(" \t\r\n\f\v") + 1);
  courses.emplace_back(slot, std::move(title));
  return true;
}

bool FindRoom(std::istream& input, const std::vector<RoomEntry>& rooms) {
  std::string name;
  if (!(input >> name) || !AtEnd(input)) {
    return false;
  }
  const auto match =
      std::find_if(rooms.begin(), rooms.end(), [&name](const RoomEntry& entry) {
        return entry.first == name;
      });
  if (match == rooms.end()) {
    return false;
  }
  std::cout << *match << '\n';
  return true;
}

bool RunCommand(const std::string& command, std::istream& input,
                std::vector<RoomEntry>& rooms, std::vector<CourseEntry>& courses) {
  std::string journal;
  if (!(input >> journal) || (journal != "room" && journal != "course")) {
    return false;
  }

  if (command == "put") {
    return journal == "room" ? PutRoom(input, rooms) : PutCourse(input, courses);
  }
  if (command == "print" && AtEnd(input)) {
    if (journal == "room") {
      PrintJournal(rooms);
    } else {
      PrintJournal(courses);
    }
    return true;
  }
  if (command == "find" && journal == "room") {
    return FindRoom(input, rooms);
  }
  if (command == "eq") {
    int i = 0;
    int j = 0;
    if (!ReadInteger(input, i) || !ReadInteger(input, j) || !AtEnd(input)) {
      return false;
    }
    return journal == "room" ? PrintEquality(rooms, i, j)
                             : PrintEquality(courses, i, j);
  }
  return false;
}

int main() {
  std::vector<RoomEntry> rooms;
  std::vector<CourseEntry> courses;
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
    if (!RunCommand(command, input, rooms, courses)) {
      std::cout << "error\n";
    }
  }
}
