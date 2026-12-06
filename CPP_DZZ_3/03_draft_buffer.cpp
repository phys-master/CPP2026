#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

class Draft {
 public:
  Draft() noexcept = default;

  ~Draft() { delete[] data_; }

  Draft(const Draft& other) {
    if (other.size_ != 0) {
      data_ = new char[other.size_];
      std::copy_n(other.data_, other.size_, data_);
      size_ = other.size_;
      capacity_ = other.size_;
    }
  }

  Draft& operator=(const Draft& other) {
    Draft copy(other);
    Swap(copy);
    return *this;
  }

  Draft(Draft&& other) noexcept { Swap(other); }

  Draft& operator=(Draft&& other) noexcept {
    Draft moved(std::move(other));
    Swap(moved);
    return *this;
  }

  void append(const std::string& text) {
    if (text.empty()) {
      return;
    }
    if (text.size() > std::numeric_limits<std::size_t>::max() - size_) {
      throw std::length_error("draft is too large");
    }
    const std::size_t new_size = size_ + text.size();
    if (new_size > capacity_) {
      Reserve(new_size);
    }
    std::copy(text.begin(), text.end(), data_ + size_);
    size_ = new_size;
  }

  void clear() noexcept { size_ = 0; }

  friend std::ostream& operator<<(std::ostream& output, const Draft& draft) {
    if (draft.size_ == 0) {
      return output << "(empty)";
    }
    return output << std::string_view(draft.data_, draft.size_);
  }

 private:
  void Swap(Draft& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
  }

  void Reserve(std::size_t required) {
    const std::size_t max_capacity = std::numeric_limits<std::size_t>::max();
    const std::size_t new_capacity = capacity_ <= max_capacity / 2
        ? std::max(required, 2 * capacity_)
        : required;
    char* new_data = new char[new_capacity];
    if (size_ != 0) {
      std::copy_n(data_, size_, new_data);
    }
    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
  }

  char* data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};

bool AtEnd(std::istream& input) {
  return (input >> std::ws).eof();
}

bool RunCommand(const std::string& command, std::istream& input,
                std::map<std::string, Draft>& drafts) {
  std::string name;
  if (!(input >> name)) {
    return false;
  }

  if (command == "new" && AtEnd(input)) {
    drafts.try_emplace(name).first->second.clear();
    return true;
  }

  const auto destination = drafts.find(name);
  if (destination == drafts.end()) {
    return false;
  }

  if (command == "append") {
    std::string text;
    if (!(input >> text) || !AtEnd(input)) {
      return false;
    }
    destination->second.append(text);
    return true;
  }
  if (command == "show" && AtEnd(input)) {
    std::cout << destination->second << '\n';
    return true;
  }
  if (command == "copy" || command == "move") {
    std::string source_name;
    if (!(input >> source_name) || !AtEnd(input)) {
      return false;
    }
    const auto source = drafts.find(source_name);
    if (source == drafts.end()) {
      return false;
    }
    if (command == "copy") {
      destination->second = source->second;
    } else {
      destination->second = std::move(source->second);
    }
    return true;
  }
  return false;
}

int main() {
  std::map<std::string, Draft> drafts;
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
    if (!RunCommand(command, input, drafts)) {
      std::cout << "error\n";
    }
  }
}
