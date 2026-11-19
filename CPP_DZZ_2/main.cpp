#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "fleet.h"
#include "fleet_error.h"

namespace {

std::vector<std::string> Tokenize(const std::string& line) {
  std::istringstream input(line);
  std::vector<std::string> tokens;
  while (input >> std::ws && !input.eof()) {
    std::string token;
    if (!(input >> std::quoted(token))) {
      throw CommandError("invalid or unclosed quoted argument");
    }
    tokens.push_back(std::move(token));
  }
  return tokens;
}

void RequireCount(const std::vector<std::string>& tokens, std::size_t count) {
  if (tokens.size() != count) {
    throw CommandError("wrong number of arguments");
  }
}

template <typename T>
T ParseNumber(const std::string& text, const std::string& field) {
  std::istringstream input(text);
  input.imbue(std::locale::classic());
  T value{};
  input >> std::noskipws >> value;
  if (input.fail() || !input.eof()) {
    throw CommandError("invalid " + field + ": " + text);
  }
  return value;
}

void Add(const std::vector<std::string>& tokens, Fleet& fleet) {
  if (tokens.size() < 2) {
    throw CommandError("missing item type");
  }
  const std::string& type = tokens[1];
  if (type == "scooter" || type == "ebike") {
    RequireCount(tokens, 6);
    double energy = ParseNumber<double>(tokens[4], "energy");
    int score = ParseNumber<int>(tokens[5], "score");
    if (type == "scooter") {
      fleet.AddScooter(tokens[2], tokens[3], energy, score);
    } else {
      fleet.AddEBike(tokens[2], tokens[3], energy, score);
    }
  } else if (type == "bike") {
    RequireCount(tokens, 5);
    fleet.AddBike(tokens[2], tokens[3], ParseNumber<int>(tokens[4], "score"));
  } else if (type == "helmet") {
    RequireCount(tokens, 4);
    fleet.AddHelmet(tokens[2], tokens[3]);
  } else if (type == "dock") {
    RequireCount(tokens, 5);
    fleet.AddDock(tokens[2], tokens[3], ParseNumber<double>(tokens[4], "energy"));
  } else if (type == "car") {
    RequireCount(tokens, 6);
    fleet.AddCar(tokens[2], tokens[3], tokens[4],
                 ParseNumber<int>(tokens[5], "score"));
  } else {
    throw CommandError("unknown item type: " + type);
  }
}

void PrintItems(const std::vector<const InventoryItem*>& items) {
  for (const InventoryItem* item : items) {
    std::cout << *item << '\n';
  }
}

bool Execute(const std::vector<std::string>& tokens, Fleet& fleet) {
  if (tokens.empty()) {
    return true;
  }
  const std::string& command = tokens[0];
  if (command == "add") {
    Add(tokens, fleet);
  } else if (command == "rent") {
    RequireCount(tokens, 4);
    const Car* car = fleet.RentCar(tokens[1], tokens[2], tokens[3]);
    std::cout << "rented: " << *car << '\n';
  } else if (command == "focus" || command == "remove") {
    RequireCount(tokens, 2);
    if (command == "focus") {
      fleet.SetFocus(tokens[1]);
    } else {
      fleet.Remove(tokens[1]);
    }
  } else if (command == "list") {
    RequireCount(tokens, 1);
    PrintItems(fleet.GetItems());
  } else if (command == "novice") {
    RequireCount(tokens, 1);
    PrintItems(fleet.GetNovice());
  } else if (command == "count_novice") {
    RequireCount(tokens, 1);
    std::cout << fleet.CountNovice() << '\n';
  } else if (command == "energy") {
    RequireCount(tokens, 1);
    std::cout << std::fixed << std::setprecision(1)
              << fleet.TotalDailyEnergy() << '\n';
  } else if (command == "report") {
    RequireCount(tokens, 1);
    FleetReport report = fleet.GetReport();
    std::cout << "items: " << report.count << ", energy: " << std::fixed
              << std::setprecision(1) << report.daily_energy << '\n';
  } else if (command == "show_focus") {
    RequireCount(tokens, 1);
    const InventoryItem* item = fleet.ShowFocus();
    if (item != nullptr) {
      std::cout << *item << '\n';
    } else {
      std::cout << "expired\n";
    }
  } else if (command == "quit") {
    RequireCount(tokens, 1);
    return false;
  } else {
    throw CommandError("unknown command: " + command);
  }
  return true;
}

}  // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  std::cout.imbue(std::locale::classic());
  Fleet fleet;
  std::string line;
  while (std::getline(std::cin, line)) {
    try {
      if (!Execute(Tokenize(line), fleet)) {
        break;
      }
    } catch (const FleetError& error) {
      std::cout << "error: " << error.what() << '\n';
    }
  }
  return 0;
}
