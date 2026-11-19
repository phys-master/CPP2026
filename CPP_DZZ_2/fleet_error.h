#ifndef PHYSCAT_FLEET_ERROR_H_
#define PHYSCAT_FLEET_ERROR_H_

#include <stdexcept>

class FleetError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

class InspectionRejected : public FleetError {
 public:
  using FleetError::FleetError;
};

class CommandError : public FleetError {
 public:
  using FleetError::FleetError;
};

#endif
