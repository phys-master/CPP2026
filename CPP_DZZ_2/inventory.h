#ifndef PHYSCAT_INVENTORY_H_
#define PHYSCAT_INVENTORY_H_

#include <iosfwd>
#include <memory>
#include <string>

enum class ItemKind { Scooter, Bike, EBike, Helmet, Dock, Car };

struct ModelSpec {
  ItemKind kind;
  std::string name;
  std::string brand;
  std::string model_name;
};

class InventoryItem {
 public:
  virtual ~InventoryItem() = default;
  virtual const std::string& GetId() const = 0;
  virtual const std::string& GetName() const = 0;
  virtual std::string GetDescription() const = 0;
};

std::ostream& operator<<(std::ostream& output, const InventoryItem& item);
bool operator<(const InventoryItem& left, const InventoryItem& right);

class EnergyConsumer {
 public:
  virtual ~EnergyConsumer() = default;
  virtual double dailyEnergy() const = 0;
};

class EnergyTotal {
  long double value_{0};

 public:
  EnergyTotal& operator+=(const EnergyConsumer& consumer);
  long double GetValue() const;
};

class Transport : public InventoryItem {
  std::string id_;
  std::shared_ptr<const ModelSpec> model_;
  int score_;

 protected:
  Transport(std::string id, std::shared_ptr<const ModelSpec> model, int score);

 public:
  const std::string& GetId() const override;
  const std::string& GetName() const override;
  int GetScore() const;
  const ModelSpec& GetModelSpec() const;
};

class Scooter : public Transport, public EnergyConsumer {
  double energy_;

 public:
  Scooter(std::string id, std::shared_ptr<const ModelSpec> model, double energy,
          int score);
  double dailyEnergy() const override;
  std::string GetDescription() const override;
};

class Bike : public Transport {
 public:
  Bike(std::string id, std::shared_ptr<const ModelSpec> model, int score);
  std::string GetDescription() const override;
};

class EBike : public Transport, public EnergyConsumer {
  double energy_;

 public:
  EBike(std::string id, std::shared_ptr<const ModelSpec> model, double energy,
        int score);
  double dailyEnergy() const override;
  std::string GetDescription() const override;
};

class Helmet : public InventoryItem {
  std::string id_;
  std::shared_ptr<const ModelSpec> model_;

 public:
  Helmet(std::string id, std::shared_ptr<const ModelSpec> model);
  const std::string& GetId() const override;
  const std::string& GetName() const override;
  std::string GetDescription() const override;
};

class Dock : public InventoryItem, public EnergyConsumer {
  std::string id_;
  std::shared_ptr<const ModelSpec> model_;
  double energy_;

 public:
  Dock(std::string id, std::shared_ptr<const ModelSpec> model, double energy);
  const std::string& GetId() const override;
  const std::string& GetName() const override;
  double dailyEnergy() const override;
  std::string GetDescription() const override;
};

class Car : public Transport {
 public:
  Car(std::string id, std::shared_ptr<const ModelSpec> model, int score);
  const std::string& GetBrand() const;
  const std::string& GetModelName() const;
  std::string GetDescription() const override;
};

#endif
