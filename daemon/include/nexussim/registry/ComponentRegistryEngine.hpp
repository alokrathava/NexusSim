#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/core/Result.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexussim::registry {

// Matches the pin object in the existing component JSON schema.
struct ComponentPin {
  std::string id;
  std::string name;
  std::string type;         // gpio, pwm, adc, uart, i2c, spi, can, power, ground
  double voltage{0.0};
  double maxCurrent{0.0};
  std::string tolerance;
};

// Matches the electrical{} object in the existing component JSON schema.
struct ComponentElectrical {
  double operatingVoltage{0.0};
  double maxCurrent{0.0};
  double quiescentCurrent{0.0};
  double peakCurrent{0.0};
  double powerConsumption{0.0};
};

struct ComponentDimensions {
  double length{0.0};
  double width{0.0};
  double height{0.0};
};

// Matches the physical{} object in the existing component JSON schema.
struct ComponentPhysical {
  ComponentDimensions dimensions;
  double mass{0.0};
  std::string mounting;
};

// Matches the thermal{} object in the existing component JSON schema.
struct ComponentThermal {
  double opTempMin{-40.0};
  double opTempMax{85.0};
  double thermalResistance{0.0};
  double dissipation{0.0};
};

// Complete component definition. Schema is the authoritative NexusSim
// component format (compatible with packages/component-registry JSON files).
struct ComponentDefinition {
  std::string id;
  std::string name;
  std::string category;
  std::string description;
  std::string simulationLevel;  // "functional", "behavioral", or "stub"
  std::vector<std::string> tags;
  std::vector<ComponentPin> pins;
  ComponentElectrical electrical;
  ComponentPhysical physical;
  ComponentThermal thermal;
  std::string validationStatus;           // "official", "community", or "custom"
  std::vector<std::string> validationIssues;
};

// Query object for searchComponents(). Empty fields are ignored (match all).
struct ComponentSearchQuery {
  std::string categoryPrefix;   // component.category starts with this (case-insensitive)
  std::string pinType;          // at least one pin.type equals this
  std::string tag;              // tags contains this value
  std::string nameContains;     // component.name contains this (case-insensitive)
};

struct ComponentSearchResult {
  std::vector<ComponentDefinition> components;
  std::size_t totalCount{0};
};

struct ComponentLookupResult {
  bool found{false};
  std::optional<ComponentDefinition> component;
  std::string errorMessage;
};

// Returned by load operations.
struct ComponentRegistryResult {
  bool success{false};
  std::size_t loadedCount{0};
  std::size_t skippedCount{0};    // duplicates or invalid entries skipped
  std::vector<diagnostics::Diagnostic> diagnostics;
  std::string errorCode;
  std::string errorMessage;
};

// Returned by validateComponentJson().
struct ComponentValidationResult {
  bool valid{false};
  std::vector<std::string> errors;
  std::vector<std::string> warnings;
};

// Authoritative Component Registry Engine for NexusSim.
//
// Owns the in-memory component definition store. Supports loading from:
//   1. A single JSON file containing an array of component definitions.
//   2. A directory of per-component JSON files (packages/component-registry format).
//   3. A project-local override file (components/local-components.json).
//
// Downstream engines (Electrical, Physical, Simulation) call getComponentById()
// to resolve metadata for components placed in the hardware graph.
class ComponentRegistryEngine {
public:
  ComponentRegistryEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Load components from a JSON file containing a JSON array of component
  // definition objects. Existing IDs are skipped (not replaced).
  ComponentRegistryResult loadFromFile(const std::filesystem::path& filePath);

  // Load components from a directory. Every *.json file directly inside the
  // directory is read as a single component definition object.
  // Compatible with the packages/component-registry directory layout.
  ComponentRegistryResult loadFromDirectory(const std::filesystem::path& dirPath);

  // Load project-local component overrides from
  // <projectRoot>/components/local-components.json.
  // The file format is {"schemaVersion":"...", "components":[...]}.
  ComponentRegistryResult loadProjectComponents(
      const std::filesystem::path& projectRoot);

  // Remove all loaded components.
  void clear() noexcept;

  // Lookup a component by id. Case-sensitive.
  ComponentLookupResult getComponentById(const std::string& componentId) const;

  // Filter components by the fields in the query. Empty fields are ignored.
  ComponentSearchResult searchComponents(const ComponentSearchQuery& query) const;

  // Validate a raw JSON string against the component definition schema.
  // Does not add anything to the store; useful for pre-load validation.
  ComponentValidationResult validateComponentJson(const std::string& jsonString) const;

  // Return all currently loaded definitions in insertion order.
  std::vector<ComponentDefinition> listAllComponents() const;

  std::size_t componentCount() const noexcept;

private:
  std::optional<ComponentDefinition> parseAndValidate(
      const std::string& rawJson,
      std::vector<diagnostics::Diagnostic>& diags,
      const std::string& sourceHint) const;

  // Ordered insertion list for deterministic listAllComponents().
  std::vector<std::string> insertionOrder_;
  std::unordered_map<std::string, ComponentDefinition> store_;
};

} // namespace nexussim::registry
