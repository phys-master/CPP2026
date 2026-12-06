#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

class PrinterGuard {
 public:
  explicit PrinterGuard(std::string name) : name_(std::move(name)) {
    if (active_count_ != 0) {
      throw std::logic_error("printer is already busy");
    }
    std::cout << "acquired " << name_ << '\n';
    ++active_count_;
  }

  ~PrinterGuard() noexcept {
    --active_count_;
    try {
      std::cout << "released " << name_ << '\n';
    } catch (...) {
    }
  }

  PrinterGuard(const PrinterGuard&) = delete;
  PrinterGuard& operator=(const PrinterGuard&) = delete;
  PrinterGuard(PrinterGuard&&) = delete;
  PrinterGuard& operator=(PrinterGuard&&) = delete;

  void use() const {
    if (active_count_ != 0) {
      std::cout << "using " << name_ << '\n';
    }
  }

  void rename(std::string name) { name_ = std::move(name); }

  static int ActiveCount() noexcept { return active_count_; }

 private:
  inline static int active_count_ = 0;
  std::string name_;
};

void PrintPrinterState() {
  const int count = PrinterGuard::ActiveCount();
  if (count == 0) {
    std::cout << "free\n";
  } else {
    std::cout << "busy:" << count << '\n';
  }
}

int main() {
  const std::string name = "lab-printer";
  {
    PrinterGuard printer(name);
    printer.use();
  }
  PrintPrinterState();

  try {
    {
      PrinterGuard printer(name);
      throw std::runtime_error("simulated failure");
    }
  } catch (const std::exception& error) {
    std::cout << "error: " << error.what() << '\n';
  }
  PrintPrinterState();
}
