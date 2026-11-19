#ifndef PHYSCAT_REGISTRY_H_
#define PHYSCAT_REGISTRY_H_

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class Registry {
 public:
  struct Entry {
    T value;
    std::shared_ptr<const std::string> lifetime;
  };

 private:
  std::vector<Entry> entries_;

 public:
  void Add(const std::string& id, T value) {
    entries_.push_back({std::move(value),
                        std::make_shared<const std::string>(id)});
  }

  const Entry* Find(const std::string& id) const {
    auto entry = std::find_if(entries_.begin(), entries_.end(),
                              [&id](const Entry& item) {
                                return *item.lifetime == id;
                              });
    return entry == entries_.end() ? nullptr : &*entry;
  }

  bool Remove(const std::string& id) {
    auto entry = std::find_if(entries_.begin(), entries_.end(),
                              [&id](const Entry& item) {
                                return *item.lifetime == id;
                              });
    if (entry == entries_.end()) {
      return false;
    }
    entries_.erase(entry);
    return true;
  }

  std::size_t Size() const { return entries_.size(); }
  auto begin() const { return entries_.begin(); }
  auto end() const { return entries_.end(); }
};

#endif
