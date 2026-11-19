#include "inventory.h"

#include <ostream>
#include <sstream>
#include <utility>

std::ostream& operator<<(std::ostream& output, const InventoryItem& item) {
  return output << item.GetId() << ' ' << item.GetName();
}

bool operator<(const InventoryItem& left, const InventoryItem& right) {
  return left.GetId() < right.GetId();
}

EnergyTotal& EnergyTotal::operator+=(const EnergyConsumer& consumer) {
  value_ += consumer.dailyEnergy();
  return *this;
}

long double EnergyTotal::GetValue() const { return value_; }

Transport::Transport(std::string id, std::shared_ptr<const ModelSpec> model,
                     int score)
    : id_(std::move(id)), model_(std::move(model)), score_(score) {}

const std::string& Transport::GetId() const { return id_; }

const std::string& Transport::GetName() const { return model_->name; }

int Transport::GetScore() const { return score_; }

const ModelSpec& Transport::GetModelSpec() const { return *model_; }

Scooter::Scooter(std::string id, std::shared_ptr<const ModelSpec> model,
                 double energy, int score)
    : Transport(std::move(id), std::move(model), score), energy_(energy) {}

double Scooter::dailyEnergy() const { return energy_; }

std::string Scooter::GetDescription() const {
  std::ostringstream output;
  output << "scooter: energy=" << energy_ << ", score=" << GetScore();
  return output.str();
}

Bike::Bike(std::string id, std::shared_ptr<const ModelSpec> model, int score)
    : Transport(std::move(id), std::move(model), score) {}

std::string Bike::GetDescription() const {
  return "bike: score=" + std::to_string(GetScore());
}

EBike::EBike(std::string id, std::shared_ptr<const ModelSpec> model,
             double energy, int score)
    : Transport(std::move(id), std::move(model), score), energy_(energy) {}

double EBike::dailyEnergy() const { return energy_; }

std::string EBike::GetDescription() const {
  std::ostringstream output;
  output << "ebike: energy=" << energy_ << ", score=" << GetScore();
  return output.str();
}

Helmet::Helmet(std::string id, std::shared_ptr<const ModelSpec> model)
    : id_(std::move(id)), model_(std::move(model)) {}

const std::string& Helmet::GetId() const { return id_; }

const std::string& Helmet::GetName() const { return model_->name; }

std::string Helmet::GetDescription() const { return "helmet"; }

Dock::Dock(std::string id, std::shared_ptr<const ModelSpec> model, double energy)
    : id_(std::move(id)), model_(std::move(model)), energy_(energy) {}

const std::string& Dock::GetId() const { return id_; }

const std::string& Dock::GetName() const { return model_->name; }

double Dock::dailyEnergy() const { return energy_; }

std::string Dock::GetDescription() const {
  std::ostringstream output;
  output << "dock: energy=" << energy_;
  return output.str();
}

Car::Car(std::string id, std::shared_ptr<const ModelSpec> model, int score)
    : Transport(std::move(id), std::move(model), score) {}

const std::string& Car::GetBrand() const { return GetModelSpec().brand; }

const std::string& Car::GetModelName() const { return GetModelSpec().model_name; }

std::string Car::GetDescription() const {
  std::ostringstream output;
  output << "car: brand=" << GetBrand() << ", model=" << GetModelName()
         << ", score=" << GetScore();
  return output.str();
}
