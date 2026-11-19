#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "fleet.h"
#include "fleet_error.h"

namespace {

void Check(bool condition, const std::string& message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

template <typename Error, typename Function>
void ExpectError(Function function) {
  try {
    function();
  } catch (const Error&) {
    return;
  }
  throw std::runtime_error("expected exception was not thrown");
}

void TestReports() {
  Fleet fleet;
  Check(fleet.GetItems().empty(), "initial fleet is not empty");
  Check(fleet.CountNovice() == 0, "initial novice count");
  Check(fleet.TotalDailyEnergy() == 0, "initial energy");
  fleet.AddScooter("s1", "Spark", 2.5, 8);
  fleet.AddBike("b1", "City", 7);
  fleet.AddHelmet("h1", "Safe");
  fleet.AddDock("d1", "Station", 10.0);
  auto report = fleet.GetReport();
  Check(report.count == 4 && report.daily_energy == 12.5L, "sample report");
  auto items = fleet.GetItems();
  Check(items[0]->GetId() == "b1" && items[1]->GetId() == "d1" &&
            items[2]->GetId() == "h1" && items[3]->GetId() == "s1",
        "items are not sorted");
  Check(*items[0] < *items[3], "comparison operator");
  std::ostringstream output;
  output << *items[0];
  Check(output.str() == "b1 City", "output operator");
  for (const InventoryItem* item : items) {
    Check(!item->GetDescription().empty(), "empty virtual description");
  }
  fleet.AddEBike("e1", "Electric", 1.5, 6);
  fleet.AddCar("a1", "Toyota", "Corolla", 5);
  fleet.AddCar("a2", "Toyota", "Corolla", 6);
  Check(fleet.TotalDailyEnergy() == 14.0L, "ebike energy");
  Check(fleet.CountNovice() == 4 && fleet.GetNovice().size() == 4,
        "novice boundary or car rule");
  for (const InventoryItem* item : fleet.GetNovice()) {
    const auto* transport = dynamic_cast<const Transport*>(item);
    Check(transport != nullptr && transport->GetScore() >= 6,
          "novice must contain only eligible transport");
  }
  const auto* car = dynamic_cast<const Car*>(fleet.GetItems()[0]);
  Check(car != nullptr && car->GetBrand() == "Toyota" &&
            car->GetModelName() == "Corolla" &&
            car->GetName() == "Toyota Corolla",
        "car brand, model or display name");
  Check(dynamic_cast<const EnergyConsumer*>(car) == nullptr,
        "gasoline car must not consume electricity");
  Check(!car->GetDescription().empty(), "empty virtual car description");
}

void TestValidation() {
  Fleet fleet;
  fleet.AddBike("b1", "City", 1);
  ExpectError<CommandError>([&] { fleet.AddBike("b1", "Other", 7); });
  ExpectError<CommandError>([&] { fleet.AddBike("b2", "City", 11); });
  ExpectError<CommandError>([&] { fleet.AddBike("b2", "City", 0); });
  ExpectError<InspectionRejected>([&] { fleet.AddBike("b2", "BrOkEnX", 7); });
  ExpectError<InspectionRejected>([&] {
    fleet.AddScooter("s1", "broken", 1, 7);
  });
  ExpectError<InspectionRejected>([&] {
    fleet.AddEBike("e1", "BROKEN", 1, 7);
  });
  ExpectError<InspectionRejected>([&] {
    fleet.AddCar("a1", "preBROKENpost", "Corolla", 7);
  });
  ExpectError<InspectionRejected>([&] {
    fleet.AddCar("a1", "Toyota", "preBROKENpost", 7);
  });
  for (double value : {-1.0, std::numeric_limits<double>::infinity(),
                       std::numeric_limits<double>::quiet_NaN()}) {
    ExpectError<CommandError>([&] { fleet.AddDock("d1", "Dock", value); });
    ExpectError<CommandError>([&] {
      fleet.AddScooter("s1", "Spark", value, 7);
    });
    ExpectError<CommandError>([&] { fleet.AddEBike("e1", "E", value, 7); });
  }
  ExpectError<CommandError>([&] { fleet.AddCar("a1", "Toyota", "Corolla", 0); });
  ExpectError<CommandError>([&] { fleet.AddCar("a1", "Toyota", "Corolla", 11); });
  ExpectError<CommandError>([&] { fleet.AddCar("", "Toyota", "Corolla", 7); });
  ExpectError<CommandError>([&] { fleet.AddCar("a1", "", "Corolla", 7); });
  ExpectError<CommandError>([&] { fleet.AddCar("a1", "Toyota", "", 7); });
  ExpectError<CommandError>([&] { fleet.AddCar("b1", "Toyota", "Corolla", 7); });
  ExpectError<CommandError>([&] { fleet.AddHelmet("", "Helmet"); });
  Check(fleet.GetReport().count == 1 && fleet.TotalDailyEnergy() == 0,
        "rejected additions changed the fleet");
  fleet.AddBike("b2", "City", 10);
  fleet.AddDock("d1", "brokenDock", 0);
  fleet.AddHelmet("h1", "brokenHelmet");
  fleet.AddCar("a1", "Kia", "Rio", 1);
  Check(fleet.GetReport().count == 5, "valid additions after errors failed");
}

void TestFocusAndSharing() {
  Fleet fleet;
  Check(fleet.ShowFocus() == nullptr, "initial focus");
  fleet.AddScooter("s1", "Shared", 2.5, 8);
  fleet.AddScooter("s2", "Shared", 4, 5);
  fleet.AddBike("b1", "Shared", 9);
  fleet.SetFocus("s1");
  const auto* first = dynamic_cast<const Transport*>(fleet.ShowFocus());
  fleet.SetFocus("s2");
  const auto* second = dynamic_cast<const Transport*>(fleet.ShowFocus());
  Check(first != nullptr && second != nullptr, "transport conversion");
  Check(&first->GetModelSpec() == &second->GetModelSpec(),
        "same type and model do not share the specification");
  Check(first->GetScore() == 8 && second->GetScore() == 5,
        "scores must belong to individual vehicles");
  const auto* first_energy = dynamic_cast<const EnergyConsumer*>(first);
  const auto* second_energy = dynamic_cast<const EnergyConsumer*>(second);
  Check(first_energy->dailyEnergy() == 2.5 && second_energy->dailyEnergy() == 4,
        "energy must belong to individual vehicles");
  EnergyTotal total;
  total += *first_energy;
  total += *second_energy;
  Check(total.GetValue() == 6.5L, "energy accumulation operator");
  fleet.SetFocus("b1");
  const auto* bike = dynamic_cast<const Transport*>(fleet.ShowFocus());
  Check(&first->GetModelSpec() != &bike->GetModelSpec(),
        "different types must use distinct specifications");
  fleet.SetFocus("s1");
  ExpectError<CommandError>([&] { fleet.SetFocus("missing"); });
  ExpectError<CommandError>([&] { fleet.Remove("missing"); });
  Check(fleet.ShowFocus() == first, "failed commands changed focus");
  for (int i = 0; i < 50; ++i) {
    fleet.AddHelmet("h" + std::to_string(i), "Safe");
  }
  Check(fleet.ShowFocus() == first, "registry growth invalidated focus");
  fleet.Remove("b1");
  Check(fleet.ShowFocus() == first, "unrelated removal invalidated focus");
  fleet.Remove("s1");
  Check(fleet.ShowFocus() == nullptr, "removed focus did not expire");
  fleet.AddScooter("s1", "Shared", 3, 7);
  Check(fleet.ShowFocus() == nullptr, "reused id revived old focus");
  fleet.SetFocus("s1");
  Check(fleet.ShowFocus()->GetId() == "s1", "cannot focus replacement");
  Check(fleet.GetReport().count == 52, "registry deletion count");
}

void TestCarSharingAndRental() {
  Fleet fleet;
  fleet.AddCar("a1", "Toyota", "Corolla", 7);
  fleet.AddCar("a2", "Toyota", "Corolla", 5);
  fleet.AddCar("a3", "Toyota", "Camry", 8);
  fleet.AddCar("a4", "Kia", "Rio", 6);
  const Car* first = fleet.RentCar("a1", "1234", "567890");
  const Car* second = fleet.RentCar("a2", "0012", "000345");
  Check(&first->GetModelSpec() == &second->GetModelSpec(),
        "same car brand and model must share the specification");
  Check(first->GetScore() == 7 && second->GetScore() == 5,
        "car scores must belong to individual vehicles");
  Check(&first->GetModelSpec() !=
            &fleet.RentCar("a3", "1234", "567890")->GetModelSpec(),
        "different car models must have different specifications");
  Check(&first->GetModelSpec() !=
            &fleet.RentCar("a4", "1234", "567890")->GetModelSpec(),
        "different car brands must have different specifications");
  Check(fleet.RentCar("a1", "0000", "000000") == first,
        "all-zero documents are valid when only the format is checked");

  fleet.AddCar("a5", "A B", "C", 6);
  fleet.AddCar("a6", "A", "B C", 6);
  const Car* fifth = fleet.RentCar("a5", "1234", "567890");
  const Car* sixth = fleet.RentCar("a6", "1234", "567890");
  Check(fifth->GetName() == sixth->GetName() &&
            &fifth->GetModelSpec() != &sixth->GetModelSpec() &&
            fifth->GetBrand() == "A B" && sixth->GetBrand() == "A",
        "car specifications must use the separate brand and model fields");

  fleet.AddBike("b1", "Toyota Corolla", 7);
  fleet.AddScooter("s1", "Spark", 2.5, 8);
  fleet.AddEBike("e1", "Electric", 1.5, 6);
  fleet.AddHelmet("h1", "Safe");
  fleet.AddDock("d1", "Station", 10);
  for (const char* id : {"b1", "s1", "e1", "h1", "d1"}) {
    ExpectError<CommandError>([&] { fleet.RentCar(id, "1234", "567890"); });
  }

  fleet.SetFocus("a1");
  auto before = fleet.GetReport();
  for (const char* series :
       {"", "123", "12345", "12a4", "+123", "-123", "1.23", "12 4"}) {
    ExpectError<CommandError>([&] { fleet.RentCar("a1", series, "567890"); });
  }
  for (const char* number :
       {"", "12345", "1234567", "12345a", "+12345", "-12345", "123.45",
        "12 456"}) {
    ExpectError<CommandError>([&] { fleet.RentCar("a1", "1234", number); });
  }
  ExpectError<CommandError>([&] {
    fleet.RentCar("missing", "1234", "567890");
  });
  Check(fleet.GetReport().count == before.count &&
            fleet.TotalDailyEnergy() == before.daily_energy &&
            fleet.ShowFocus() == first,
        "rental or invalid documents changed the fleet or focus");

  fleet.Remove("a1");
  Check(fleet.ShowFocus() == nullptr, "removed car focus did not expire");
  ExpectError<CommandError>([&] { fleet.RentCar("a1", "1234", "567890"); });
  fleet.AddCar("a1", "Toyota", "Corolla", 10);
  const Car* replacement = fleet.RentCar("a1", "0012", "000345");
  Check(fleet.ShowFocus() == nullptr,
        "rental or reused car id revived the old focus");
  Check(&replacement->GetModelSpec() == &second->GetModelSpec(),
        "replacement car did not reuse the live shared specification");
  fleet.SetFocus("a1");
  Check(fleet.ShowFocus() == replacement, "cannot focus replacement car");
}

}  // namespace

int main() {
  static_assert(std::is_abstract_v<InventoryItem>);
  static_assert(std::is_abstract_v<Transport>);
  static_assert(std::is_abstract_v<EnergyConsumer>);
  static_assert(std::has_virtual_destructor_v<InventoryItem>);
  static_assert(std::is_base_of_v<Transport, Car>);
  try {
    TestReports();
    TestValidation();
    TestFocusAndSharing();
    TestCarSharingAndRental();
    std::cout << "All Fleet API checks passed\n";
  } catch (const std::exception& error) {
    std::cerr << "Test failed: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
