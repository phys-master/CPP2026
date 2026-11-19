#include "fleet.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

#include "fleet_error.h"

void Fleet::ValidateIdentity(const std::string& id,
                             const std::string& name) const {
  if (id.empty()) {
    throw CommandError("id must not be empty");
  }
  if (name.empty()) {
    throw CommandError("name must not be empty");
  }
  if (items_.Find(id) != nullptr) {
    throw CommandError("duplicate id: " + id);
  }
}

void Fleet::ValidateTransport(const std::string& id, const std::string& name,
                              int score) const {
  ValidateIdentity(id, name);
  if (score < 1 || score > 10) {
    throw CommandError("score must be between 1 and 10");
  }
  std::string normalized = name;
  std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                 [](unsigned char ch) {
                   return char(std::tolower(ch));
                 });
  if (normalized.find("broken") != std::string::npos) {
    throw InspectionRejected("inspection rejected: " + name);
  }
}

void Fleet::ValidateEnergy(double energy) {
  if (!std::isfinite(energy) || energy < 0) {
    throw CommandError("energy must be finite and nonnegative");
  }
}

void Fleet::ValidateLicense(const std::string& series,
                            const std::string& number) {
  auto valid_digits = [](const std::string& value, std::size_t length) {
    return value.size() == length &&
           std::all_of(value.begin(), value.end(),
                       [](char ch) { return ch >= '0' && ch <= '9'; });
  };
  if (!valid_digits(series, 4)) {
    throw CommandError("license series must contain exactly 4 digits");
  }
  if (!valid_digits(number, 6)) {
    throw CommandError("license number must contain exactly 6 digits");
  }
}

bool Fleet::IsNovice(const InventoryItem& item) {
  const auto* transport = dynamic_cast<const Transport*>(&item);
  return transport != nullptr && transport->GetScore() >= 6;
}

std::shared_ptr<const ModelSpec> Fleet::GetModel(ItemKind kind,
                                                 const std::string& name,
                                                 const std::string& model_name) {
  auto& cached = models_[{kind, name, model_name}];
  auto model = cached.lock();
  if (!model) {
    ModelSpec spec{kind, name, "", ""};
    if (kind == ItemKind::Car) {
      spec.name = name + " " + model_name;
      spec.brand = name;
      spec.model_name = model_name;
    }
    model = std::make_shared<const ModelSpec>(std::move(spec));
    cached = model;
  }
  return model;
}

void Fleet::AddScooter(const std::string& id, const std::string& name,
                       double energy, int score) {
  ValidateTransport(id, name, score);
  ValidateEnergy(energy);
  items_.Add(id, std::make_unique<Scooter>(
                     id, GetModel(ItemKind::Scooter, name), energy, score));
}

void Fleet::AddBike(const std::string& id, const std::string& name, int score) {
  ValidateTransport(id, name, score);
  items_.Add(id,
             std::make_unique<Bike>(id, GetModel(ItemKind::Bike, name), score));
}

void Fleet::AddEBike(const std::string& id, const std::string& name,
                     double energy, int score) {
  ValidateTransport(id, name, score);
  ValidateEnergy(energy);
  items_.Add(id, std::make_unique<EBike>(
                     id, GetModel(ItemKind::EBike, name), energy, score));
}

void Fleet::AddHelmet(const std::string& id, const std::string& name) {
  ValidateIdentity(id, name);
  items_.Add(id,
             std::make_unique<Helmet>(id, GetModel(ItemKind::Helmet, name)));
}

void Fleet::AddDock(const std::string& id, const std::string& name,
                    double energy) {
  ValidateIdentity(id, name);
  ValidateEnergy(energy);
  items_.Add(id, std::make_unique<Dock>(
                     id, GetModel(ItemKind::Dock, name), energy));
}

void Fleet::AddCar(const std::string& id, const std::string& brand,
                   const std::string& model_name, int score) {
  if (brand.empty() || model_name.empty()) {
    throw CommandError("brand and model must not be empty");
  }
  ValidateTransport(id, brand + " " + model_name, score);
  items_.Add(id, std::make_unique<Car>(
                     id, GetModel(ItemKind::Car, brand, model_name), score));
}

const Car* Fleet::RentCar(const std::string& id, const std::string& series,
                          const std::string& number) const {
  const auto* entry = items_.Find(id);
  if (entry == nullptr) {
    throw CommandError("unknown id: " + id);
  }
  const auto* car = dynamic_cast<const Car*>(entry->value.get());
  if (car == nullptr) {
    throw CommandError("only cars can be rented");
  }
  ValidateLicense(series, number);
  return car;
}

std::vector<const InventoryItem*> Fleet::GetItems() const {
  std::vector<const InventoryItem*> result;
  result.reserve(items_.Size());
  for (const auto& entry : items_) {
    result.push_back(entry.value.get());
  }
  std::sort(result.begin(), result.end(),
            [](const InventoryItem* left, const InventoryItem* right) {
              return *left < *right;
            });
  return result;
}

std::vector<const InventoryItem*> Fleet::GetNovice() const {
  auto result = GetItems();
  result.erase(std::remove_if(result.begin(), result.end(),
                              [](const InventoryItem* item) {
                                return !IsNovice(*item);
                              }),
               result.end());
  return result;
}

std::size_t Fleet::CountNovice() const {
  return std::size_t(std::count_if(
      items_.begin(), items_.end(),
      [](const auto& entry) { return IsNovice(*entry.value); }));
}

long double Fleet::TotalDailyEnergy() const {
  EnergyTotal total;
  for (const auto& entry : items_) {
    const InventoryItem& item = *entry.value;
    const auto* consumer = dynamic_cast<const EnergyConsumer*>(&item);
    if (consumer != nullptr) {
      total += *consumer;
    }
  }
  return total.GetValue();
}

FleetReport Fleet::GetReport() const {
  return {items_.Size(), TotalDailyEnergy()};
}

void Fleet::SetFocus(const std::string& id) {
  const auto* entry = items_.Find(id);
  if (entry == nullptr) {
    throw CommandError("unknown id: " + id);
  }
  focus_ = entry->lifetime;
}

const InventoryItem* Fleet::ShowFocus() const {
  auto lifetime = focus_.lock();
  if (!lifetime) {
    return nullptr;
  }
  const auto* entry = items_.Find(*lifetime);
  return entry->value.get();
}

void Fleet::Remove(const std::string& id) {
  if (!items_.Remove(id)) {
    throw CommandError("unknown id: " + id);
  }
}
