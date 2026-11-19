#ifndef PHYSCAT_FLEET_H_
#define PHYSCAT_FLEET_H_

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "inventory.h"
#include "registry.h"

struct FleetReport {
  std::size_t count;
  long double daily_energy;
};

class Fleet {
  Registry<std::unique_ptr<InventoryItem>> items_;
  std::map<std::tuple<ItemKind, std::string, std::string>,
           std::weak_ptr<const ModelSpec>>
      models_;
  std::weak_ptr<const std::string> focus_;

  void ValidateIdentity(const std::string& id, const std::string& name) const;
  void ValidateTransport(const std::string& id, const std::string& name,
                         int score) const;
  static void ValidateEnergy(double energy);
  static void ValidateLicense(const std::string& series,
                              const std::string& number);
  static bool IsNovice(const InventoryItem& item);
  std::shared_ptr<const ModelSpec> GetModel(ItemKind kind,
                                            const std::string& name,
                                            const std::string& model_name = "");

 public:
  void AddScooter(const std::string& id, const std::string& name, double energy,
                  int score);
  void AddBike(const std::string& id, const std::string& name, int score);
  void AddEBike(const std::string& id, const std::string& name, double energy,
                int score);
  void AddHelmet(const std::string& id, const std::string& name);
  void AddDock(const std::string& id, const std::string& name, double energy);
  void AddCar(const std::string& id, const std::string& brand,
              const std::string& model_name, int score);
  const Car* RentCar(const std::string& id, const std::string& series,
                     const std::string& number) const;
  std::vector<const InventoryItem*> GetItems() const;
  std::vector<const InventoryItem*> GetNovice() const;
  std::size_t CountNovice() const;
  long double TotalDailyEnergy() const;
  FleetReport GetReport() const;
  void SetFocus(const std::string& id);
  const InventoryItem* ShowFocus() const;
  void Remove(const std::string& id);
};

#endif
