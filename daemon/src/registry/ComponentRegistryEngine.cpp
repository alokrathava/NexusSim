#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace nexussim::registry {

namespace {

// ---------------------------------------------------------------------------
// String helpers
// ---------------------------------------------------------------------------

std::string toLower(std::string s) {
  for (char& c : s) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return s;
}

bool icontains(const std::string& haystack, const std::string& needle) {
  if (needle.empty()) {
    return true;
  }
  const std::string lh = toLower(haystack);
  const std::string ln = toLower(needle);
  return lh.find(ln) != std::string::npos;
}

bool istartsWith(const std::string& s, const std::string& prefix) {
  if (prefix.empty()) {
    return true;
  }
  const std::string ls = toLower(s);
  const std::string lp = toLower(prefix);
  return ls.size() >= lp.size() &&
         ls.compare(0, lp.size(), lp) == 0;
}

// ---------------------------------------------------------------------------
// Diagnostic builder helper
// ---------------------------------------------------------------------------

diagnostics::Diagnostic makeDiag(
    diagnostics::DiagnosticSeverity severity,
    const std::string& id,
    const std::string& ruleId,
    const std::string& message,
    const std::string& reason = {},
    const std::string& suggestedFix = {}) {
  diagnostics::Diagnostic d{};
  d.id          = id;
  d.severity    = severity;
  d.category    = diagnostics::DiagnosticCategory::ComponentRegistry;
  d.ruleId      = ruleId;
  d.message     = message;
  d.reason      = reason;
  d.suggestedFix = suggestedFix;
  return d;
}

// ---------------------------------------------------------------------------
// JSON parsing helpers (all return default on missing/wrong-type keys)
// ---------------------------------------------------------------------------

ComponentPin parsePin(const nlohmann::json& j) {
  ComponentPin pin;
  pin.id         = j.value("id",         "");
  pin.name       = j.value("name",       "");
  pin.type       = j.value("type",       "gpio");
  pin.voltage    = j.value("voltage",    0.0);
  pin.maxCurrent = j.value("maxCurrent", 0.0);
  pin.tolerance  = j.value("tolerance",  "");
  return pin;
}

ComponentElectrical parseElectrical(const nlohmann::json& j) {
  ComponentElectrical e;
  e.operatingVoltage  = j.value("operatingVoltage",  0.0);
  e.maxCurrent        = j.value("maxCurrent",        0.0);
  e.quiescentCurrent  = j.value("quiescentCurrent",  0.0);
  e.peakCurrent       = j.value("peakCurrent",       0.0);
  e.powerConsumption  = j.value("powerConsumption",  0.0);
  return e;
}

ComponentPhysical parsePhysical(const nlohmann::json& j) {
  ComponentPhysical p;
  p.mass    = j.value("mass",    0.0);
  p.mounting = j.value("mounting", "");
  if (j.contains("dimensions") && j["dimensions"].is_object()) {
    const auto& d = j["dimensions"];
    p.dimensions.length = d.value("length", 0.0);
    p.dimensions.width  = d.value("width",  0.0);
    p.dimensions.height = d.value("height", 0.0);
  }
  return p;
}

ComponentThermal parseThermal(const nlohmann::json& j) {
  ComponentThermal t;
  t.thermalResistance = j.value("thermalResistance", 0.0);
  t.dissipation       = j.value("dissipation",       0.0);
  if (j.contains("operatingTemperature") &&
      j["operatingTemperature"].is_object()) {
    const auto& ot = j["operatingTemperature"];
    t.opTempMin = ot.value("min", -40.0);
    t.opTempMax = ot.value("max",  85.0);
  }
  return t;
}

// Parse a single component definition JSON object into a ComponentDefinition.
// Does not validate – use validateJson() for schema checks.
ComponentDefinition parseDefinition(const nlohmann::json& j) {
  ComponentDefinition def;
  def.id              = j.value("id",              "");
  def.name            = j.value("name",            "");
  def.category        = j.value("category",        "");
  def.description     = j.value("description",     "");
  def.simulationLevel = j.value("simulationLevel", "stub");

  if (j.contains("tags") && j["tags"].is_array()) {
    for (const auto& tag : j["tags"]) {
      if (tag.is_string()) {
        def.tags.push_back(tag.get<std::string>());
      }
    }
  }

  if (j.contains("pins") && j["pins"].is_array()) {
    for (const auto& p : j["pins"]) {
      if (p.is_object()) {
        def.pins.push_back(parsePin(p));
      }
    }
  }

  if (j.contains("electrical") && j["electrical"].is_object()) {
    def.electrical = parseElectrical(j["electrical"]);
  }
  if (j.contains("physical") && j["physical"].is_object()) {
    def.physical = parsePhysical(j["physical"]);
  }
  if (j.contains("thermal") && j["thermal"].is_object()) {
    def.thermal = parseThermal(j["thermal"]);
  }

  if (j.contains("validation") && j["validation"].is_object()) {
    def.validationStatus = j["validation"].value("status", "community");
    if (j["validation"].contains("issues") &&
        j["validation"]["issues"].is_array()) {
      for (const auto& issue : j["validation"]["issues"]) {
        if (issue.is_string()) {
          def.validationIssues.push_back(issue.get<std::string>());
        }
      }
    }
  } else {
    def.validationStatus = "community";
  }

  return def;
}

// ---------------------------------------------------------------------------
// Schema validation
// ---------------------------------------------------------------------------

void validateDefinitionFields(const ComponentDefinition& def,
                              ComponentValidationResult& out) {
  if (def.id.empty()) {
    out.errors.push_back("Required field 'id' is empty.");
  }
  if (def.name.empty()) {
    out.errors.push_back("Required field 'name' is empty.");
  }
  if (def.category.empty()) {
    out.errors.push_back("Required field 'category' is empty.");
  }

  // simulationLevel must be one of known values
  const std::string sl = def.simulationLevel;
  if (sl != "functional" && sl != "behavioral" && sl != "stub") {
    out.warnings.push_back(
        "simulationLevel '" + sl +
        "' is not a recognised value (expected: functional, behavioral, stub).");
  }

  // Electrical values must be non-negative
  if (def.electrical.operatingVoltage < 0.0) {
    out.errors.push_back(
        "electrical.operatingVoltage must be >= 0; got " +
        std::to_string(def.electrical.operatingVoltage));
  }
  if (def.electrical.maxCurrent < 0.0) {
    out.errors.push_back(
        "electrical.maxCurrent must be >= 0; got " +
        std::to_string(def.electrical.maxCurrent));
  }
  if (def.electrical.peakCurrent < 0.0) {
    out.errors.push_back(
        "electrical.peakCurrent must be >= 0; got " +
        std::to_string(def.electrical.peakCurrent));
  }

  // Physical values must be non-negative
  if (def.physical.dimensions.length < 0.0 ||
      def.physical.dimensions.width  < 0.0 ||
      def.physical.dimensions.height < 0.0) {
    out.errors.push_back("physical.dimensions values must be >= 0.");
  }
  if (def.physical.mass < 0.0) {
    out.errors.push_back(
        "physical.mass must be >= 0; got " + std::to_string(def.physical.mass));
  }

  // Pin checks
  for (const auto& pin : def.pins) {
    if (pin.id.empty()) {
      out.errors.push_back("A pin in component '" + def.id + "' has an empty id.");
    }
    if (pin.voltage < 0.0) {
      out.errors.push_back("Pin '" + pin.id + "': voltage must be >= 0.");
    }
    if (pin.maxCurrent < 0.0) {
      out.errors.push_back("Pin '" + pin.id + "': maxCurrent must be >= 0.");
    }
  }

  if (!out.errors.empty()) {
    out.valid = false;
  }
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// ComponentRegistryEngine implementation
// ---------------------------------------------------------------------------

ComponentRegistryEngine::ComponentRegistryEngine() = default;

std::string ComponentRegistryEngine::name() const {
  return "ComponentRegistryEngine";
}

core::EngineStatus ComponentRegistryEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Component Registry Engine ready. Manages hardware component definitions.",
  };
}

void ComponentRegistryEngine::clear() noexcept {
  store_.clear();
  insertionOrder_.clear();
}

std::size_t ComponentRegistryEngine::componentCount() const noexcept {
  return store_.size();
}

std::vector<ComponentDefinition> ComponentRegistryEngine::listAllComponents() const {
  std::vector<ComponentDefinition> out;
  out.reserve(insertionOrder_.size());
  for (const auto& id : insertionOrder_) {
    const auto it = store_.find(id);
    if (it != store_.end()) {
      out.push_back(it->second);
    }
  }
  return out;
}

ComponentLookupResult ComponentRegistryEngine::getComponentById(
    const std::string& componentId) const {
  const auto it = store_.find(componentId);
  if (it == store_.end()) {
    return ComponentLookupResult{
        false, std::nullopt,
        "Component not found: '" + componentId +
            "'. Check the id and ensure the registry is loaded."};
  }
  return ComponentLookupResult{true, it->second, {}};
}

ComponentSearchResult ComponentRegistryEngine::searchComponents(
    const ComponentSearchQuery& query) const {
  ComponentSearchResult result;
  for (const auto& id : insertionOrder_) {
    const auto it = store_.find(id);
    if (it == store_.end()) {
      continue;
    }
    const ComponentDefinition& def = it->second;

    if (!query.categoryPrefix.empty() &&
        !istartsWith(def.category, query.categoryPrefix)) {
      continue;
    }
    if (!query.nameContains.empty() &&
        !icontains(def.name, query.nameContains)) {
      continue;
    }
    if (!query.tag.empty()) {
      const bool hasTag = std::any_of(def.tags.begin(), def.tags.end(),
                                      [&](const std::string& t) {
                                        return t == query.tag;
                                      });
      if (!hasTag) {
        continue;
      }
    }
    if (!query.pinType.empty()) {
      const bool hasPin =
          std::any_of(def.pins.begin(), def.pins.end(),
                      [&](const ComponentPin& p) {
                        return p.type == query.pinType;
                      });
      if (!hasPin) {
        continue;
      }
    }

    result.components.push_back(def);
  }
  result.totalCount = result.components.size();
  return result;
}

ComponentValidationResult ComponentRegistryEngine::validateComponentJson(
    const std::string& jsonString) const {
  ComponentValidationResult result;
  result.valid = true;

  nlohmann::json j;
  try {
    j = nlohmann::json::parse(jsonString);
  } catch (const nlohmann::json::exception& e) {
    result.valid = false;
    result.errors.push_back(
        std::string("JSON parse error: ") + e.what());
    return result;
  }

  if (!j.is_object()) {
    result.valid = false;
    result.errors.push_back("Component JSON must be an object, not " +
                            std::string(j.type_name()));
    return result;
  }

  const ComponentDefinition def = parseDefinition(j);
  validateDefinitionFields(def, result);
  return result;
}

std::optional<ComponentDefinition> ComponentRegistryEngine::parseAndValidate(
    const std::string& rawJson,
    std::vector<diagnostics::Diagnostic>& diags,
    const std::string& sourceHint) const {
  nlohmann::json j;
  try {
    j = nlohmann::json::parse(rawJson);
  } catch (const nlohmann::json::exception& e) {
    diags.push_back(makeDiag(
        diagnostics::DiagnosticSeverity::Error,
        "registry.parse." + sourceHint,
        "registry.parse_error",
        "Failed to parse component JSON from '" + sourceHint + "'.",
        e.what(),
        "Ensure the file contains valid JSON."));
    return std::nullopt;
  }
  if (!j.is_object()) {
    diags.push_back(makeDiag(
        diagnostics::DiagnosticSeverity::Error,
        "registry.type." + sourceHint,
        "registry.invalid_type",
        "Component definition must be a JSON object, not '" +
            std::string(j.type_name()) + "' in '" + sourceHint + "'."));
    return std::nullopt;
  }

  ComponentDefinition def = parseDefinition(j);
  ComponentValidationResult vr;
  vr.valid = true;
  validateDefinitionFields(def, vr);

  for (const auto& err : vr.errors) {
    diags.push_back(makeDiag(
        diagnostics::DiagnosticSeverity::Error,
        "registry.invalid." + def.id,
        "registry.schema_error",
        "Invalid component '" + def.id + "' (source: " + sourceHint + "): " + err));
  }
  for (const auto& warn : vr.warnings) {
    diags.push_back(makeDiag(
        diagnostics::DiagnosticSeverity::Warning,
        "registry.warn." + def.id,
        "registry.schema_warning",
        "Component '" + def.id + "' (source: " + sourceHint + "): " + warn));
  }

  if (!vr.errors.empty()) {
    return std::nullopt;
  }
  return def;
}

ComponentRegistryResult ComponentRegistryEngine::loadFromFile(
    const std::filesystem::path& filePath) {
  ComponentRegistryResult result;

  std::error_code ec;
  if (!std::filesystem::exists(filePath, ec)) {
    result.errorCode    = "REGISTRY_FILE_NOT_FOUND";
    result.errorMessage = "Registry file not found: " + filePath.string();
    return result;
  }

  std::ifstream ifs(filePath);
  if (!ifs.is_open()) {
    result.errorCode    = "REGISTRY_FILE_READ_FAILED";
    result.errorMessage = "Cannot open registry file: " + filePath.string();
    return result;
  }

  nlohmann::json root;
  try {
    ifs >> root;
  } catch (const nlohmann::json::exception& e) {
    result.errorCode    = "REGISTRY_PARSE_FAILED";
    result.errorMessage = "Failed to parse registry file '" + filePath.string() +
                          "': " + e.what();
    return result;
  }

  if (!root.is_array()) {
    result.errorCode    = "REGISTRY_INVALID_FORMAT";
    result.errorMessage = "Registry file '" + filePath.string() +
                          "' must contain a JSON array of component definitions.";
    return result;
  }

  const std::string hint = filePath.filename().string();
  for (const auto& item : root) {
    if (!item.is_object()) {
      ++result.skippedCount;
      continue;
    }
    const std::string id = item.value("id", "");
    if (!id.empty() && store_.count(id)) {
      ++result.skippedCount;
      result.diagnostics.push_back(makeDiag(
          diagnostics::DiagnosticSeverity::Warning,
          "registry.duplicate." + id,
          "registry.duplicate_id",
          "Duplicate component id '" + id + "' in '" + hint +
              "'. The existing definition is kept.",
          "A component with this id is already registered.",
          "Remove the duplicate or rename the id."));
      continue;
    }

    const std::string rawItem = item.dump();
    auto def = parseAndValidate(rawItem, result.diagnostics, hint);
    if (!def.has_value()) {
      ++result.skippedCount;
      continue;
    }

    store_.emplace(def->id, *def);
    insertionOrder_.push_back(def->id);
    ++result.loadedCount;
  }

  result.success = true;
  return result;
}

ComponentRegistryResult ComponentRegistryEngine::loadFromDirectory(
    const std::filesystem::path& dirPath) {
  ComponentRegistryResult result;

  std::error_code ec;
  if (!std::filesystem::is_directory(dirPath, ec)) {
    result.errorCode    = "REGISTRY_DIR_NOT_FOUND";
    result.errorMessage = "Registry directory not found: " + dirPath.string();
    return result;
  }

  for (const auto& entry :
       std::filesystem::directory_iterator(dirPath, ec)) {
    if (ec) {
      break;
    }
    if (!entry.is_regular_file()) {
      continue;
    }
    if (entry.path().extension() != ".json") {
      continue;
    }

    std::ifstream ifs(entry.path());
    if (!ifs.is_open()) {
      result.diagnostics.push_back(makeDiag(
          diagnostics::DiagnosticSeverity::Warning,
          "registry.read." + entry.path().filename().string(),
          "registry.file_read_failed",
          "Cannot read file: " + entry.path().string()));
      ++result.skippedCount;
      continue;
    }
    std::ostringstream ss;
    ss << ifs.rdbuf();
    const std::string rawJson = ss.str();

    const std::string hint = entry.path().filename().string();

    // Peek at id before full validation to detect duplicates early.
    nlohmann::json peek;
    try {
      peek = nlohmann::json::parse(rawJson);
    } catch (...) {
      // Let parseAndValidate report the error.
    }
    if (peek.is_object()) {
      const std::string id = peek.value("id", "");
      if (!id.empty() && store_.count(id)) {
        ++result.skippedCount;
        result.diagnostics.push_back(makeDiag(
            diagnostics::DiagnosticSeverity::Warning,
            "registry.duplicate." + id,
            "registry.duplicate_id",
            "Duplicate component id '" + id + "' in '" + hint +
                "'. Existing definition kept.",
            "A component with this id is already registered.",
            "Remove the duplicate or rename the id."));
        continue;
      }
    }

    auto def = parseAndValidate(rawJson, result.diagnostics, hint);
    if (!def.has_value()) {
      ++result.skippedCount;
      continue;
    }

    store_.emplace(def->id, *def);
    insertionOrder_.push_back(def->id);
    ++result.loadedCount;
  }

  result.success = true;
  return result;
}

ComponentRegistryResult ComponentRegistryEngine::loadProjectComponents(
    const std::filesystem::path& projectRoot) {
  ComponentRegistryResult result;

  const std::filesystem::path localFile =
      projectRoot / "components" / "local-components.json";

  std::error_code ec;
  if (!std::filesystem::exists(localFile, ec)) {
    // A missing local file is not an error — the project simply has no
    // local overrides.
    result.success = true;
    return result;
  }

  std::ifstream ifs(localFile);
  if (!ifs.is_open()) {
    result.errorCode    = "REGISTRY_FILE_READ_FAILED";
    result.errorMessage = "Cannot open local-components.json: " + localFile.string();
    return result;
  }

  nlohmann::json root;
  try {
    ifs >> root;
  } catch (const nlohmann::json::exception& e) {
    result.errorCode    = "REGISTRY_PARSE_FAILED";
    result.errorMessage = "Failed to parse local-components.json: " +
                          std::string(e.what());
    return result;
  }

  if (!root.is_object() || !root.contains("components") ||
      !root["components"].is_array()) {
    result.errorCode    = "REGISTRY_INVALID_FORMAT";
    result.errorMessage = "local-components.json must have format "
                          "{\"schemaVersion\":\"...\",\"components\":[...]}.";
    return result;
  }

  const std::string hint = "local-components.json";
  for (const auto& item : root["components"]) {
    if (!item.is_object()) {
      ++result.skippedCount;
      continue;
    }
    const std::string id = item.value("id", "");
    if (!id.empty() && store_.count(id)) {
      ++result.skippedCount;
      result.diagnostics.push_back(makeDiag(
          diagnostics::DiagnosticSeverity::Warning,
          "registry.duplicate." + id,
          "registry.duplicate_id",
          "Local component id '" + id +
              "' conflicts with an already-loaded definition. "
              "Local override is skipped to protect built-in integrity.",
          "Project-local components must not reuse built-in ids.",
          "Rename the local component id or remove the conflict."));
      continue;
    }

    auto def = parseAndValidate(item.dump(), result.diagnostics, hint);
    if (!def.has_value()) {
      ++result.skippedCount;
      continue;
    }

    store_.emplace(def->id, *def);
    insertionOrder_.push_back(def->id);
    ++result.loadedCount;
  }

  result.success = true;
  return result;
}

} // namespace nexussim::registry
