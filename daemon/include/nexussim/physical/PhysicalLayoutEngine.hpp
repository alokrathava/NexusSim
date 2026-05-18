#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>

#include <optional>
#include <string>
#include <vector>

namespace nexussim::physical {

enum class Layer {
  Bottom,
  Middle,
  Top,
  Front,
  Side,
  Rear
};

const char* layerToString(Layer layer) noexcept;
std::optional<Layer> parseLayer(const std::string& value) noexcept;

struct Zone {
  std::string id;
  std::string name;
  std::string description;
  Layer layer{Layer::Middle};
};

struct Vec3 {
  double x{0.0};
  double y{0.0};
  double z{0.0};
};

// Marks a placed component instance so layout rules can reason about it
// (e.g. flagging a battery placed in the top layer). The instanceId must
// match a HardwareGraphEngine node id.
enum class ComponentRole {
  Generic,
  Battery,
  Wheel,
  Motor,
  HeatSource, // regulator, motor driver, etc.
  Sensor
};

const char* componentRoleToString(ComponentRole role) noexcept;

struct Placement {
  std::string id;
  std::string componentInstanceId; // hardware graph node id
  std::string zoneId;
  ComponentRole role{ComponentRole::Generic};
  Vec3 position{};
  Vec3 rotation{};
};

// Authoritative Physical Layout / Mechanical Arrangement Engine.
//
// Owns 2D MVP layout (zones, placements). MVP validation rules: battery
// placement (must live in bottom layer for low CoG).
class PhysicalLayoutEngine {
public:
  PhysicalLayoutEngine();

  core::EngineStatus status() const;
  std::string name() const;

  bool addZone(Zone zone);
  bool addPlacement(Placement placement);
  bool removeZone(const std::string& id);
  bool removePlacement(const std::string& id);
  void clear() noexcept;

  const std::vector<Zone>& zones() const noexcept;
  const std::vector<Placement>& placements() const noexcept;

  std::optional<Zone> findZone(const std::string& id) const;
  std::optional<Placement> findPlacement(const std::string& id) const;
  std::optional<Placement> findPlacementForComponent(
      const std::string& componentInstanceId) const;
  std::optional<Zone> zoneForPlacement(const Placement& placement) const;

  // Run all MVP physical-layout validation rules and return resulting
  // diagnostics. Pure: does not mutate the engine.
  std::vector<diagnostics::Diagnostic> validate() const;

private:
  // Rule: physical_layout.battery_placement
  // Batteries should live on the Bottom layer for low CoG and safe weight
  // distribution. Warns if a battery placement is on any other layer.
  void checkBatteryPlacement(
      std::vector<diagnostics::Diagnostic>& out) const;

  std::vector<Zone> zones_;
  std::vector<Placement> placements_;
};

} // namespace nexussim::physical
