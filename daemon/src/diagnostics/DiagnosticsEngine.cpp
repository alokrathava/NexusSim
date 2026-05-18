#include <nexussim/diagnostics/DiagnosticsEngine.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <utility>

namespace nexussim::diagnostics {

namespace {

DiagnosticSeverity severityFromString(const std::string& s) noexcept {
  if (s == "fatal")   return DiagnosticSeverity::Fatal;
  if (s == "error")   return DiagnosticSeverity::Error;
  if (s == "warning") return DiagnosticSeverity::Warning;
  if (s == "hint")    return DiagnosticSeverity::Hint;
  return DiagnosticSeverity::Info;
}

DiagnosticCategory categoryFromString(const std::string& s) noexcept {
  if (s == "build")              return DiagnosticCategory::Build;
  if (s == "board")              return DiagnosticCategory::Board;
  if (s == "pin")                return DiagnosticCategory::Pin;
  if (s == "wiring")             return DiagnosticCategory::Wiring;
  if (s == "protocol")           return DiagnosticCategory::Protocol;
  if (s == "power")              return DiagnosticCategory::Power;
  if (s == "battery")            return DiagnosticCategory::Battery;
  if (s == "current")            return DiagnosticCategory::Current;
  if (s == "thermal")            return DiagnosticCategory::Thermal;
  if (s == "cooling")            return DiagnosticCategory::Cooling;
  if (s == "network")            return DiagnosticCategory::Network;
  if (s == "firmware_binding")   return DiagnosticCategory::FirmwareBinding;
  if (s == "simulation")         return DiagnosticCategory::Simulation;
  if (s == "physical_layout")    return DiagnosticCategory::PhysicalLayout;
  if (s == "safety")             return DiagnosticCategory::Safety;
  if (s == "manufacturing")      return DiagnosticCategory::Manufacturing;
  if (s == "component_registry") return DiagnosticCategory::ComponentRegistry;
  return DiagnosticCategory::Code;
}

} // namespace

// ── Static helpers ────────────────────────────────────────────────────────────

std::string DiagnosticsEngine::generateId(const std::string& sourceEngine,
                                           const std::string& ruleId,
                                           const std::string& message) {
  const auto h = std::hash<std::string>{}(sourceEngine + ":" + ruleId + ":" + message);
  std::ostringstream oss;
  oss << "diag-" << std::hex << h;
  return oss.str();
}

std::string DiagnosticsEngine::nowIso8601() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm tm_buf{};
#ifdef _WIN32
  gmtime_s(&tm_buf, &t);
#else
  gmtime_r(&t, &tm_buf);
#endif
  char buf[25];
  std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm_buf);
  return buf;
}

int DiagnosticsEngine::severityPriority(DiagnosticSeverity s) noexcept {
  switch (s) {
    case DiagnosticSeverity::Fatal:   return 0;
    case DiagnosticSeverity::Error:   return 1;
    case DiagnosticSeverity::Warning: return 2;
    case DiagnosticSeverity::Info:    return 3;
    case DiagnosticSeverity::Hint:    return 4;
  }
  return 5;
}

Diagnostic DiagnosticsEngine::normalize(Diagnostic d) const {
  if (d.ruleId.empty())        d.ruleId        = "UNKNOWN_DIAGNOSTIC";
  if (d.sourceEngine.empty())  d.sourceEngine  = "UnknownEngine";
  if (d.id.empty())            d.id            = generateId(d.sourceEngine, d.ruleId, d.message);
  if (d.createdAt.empty())     d.createdAt     = nowIso8601();
  return d;
}

// ── Lifecycle ─────────────────────────────────────────────────────────────────

DiagnosticsEngine::DiagnosticsEngine() = default;

std::string DiagnosticsEngine::name() const {
  return "DiagnosticsEngine";
}

core::EngineStatus DiagnosticsEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.2.0",
      .message = "Diagnostics Engine ready. Aggregates problems from all engines."
  };
}

// ── Persistence ───────────────────────────────────────────────────────────────

DiagnosticsLoadResult DiagnosticsEngine::loadProject(
    const std::filesystem::path& projectRoot) {
  DiagnosticsLoadResult result;
  const auto diagPath = projectRoot / "simulation" / "diagnostics.json";

  std::error_code ec;
  if (!std::filesystem::exists(diagPath, ec)) {
    result.success = true;
    return result;
  }

  std::ifstream f(diagPath);
  if (!f.is_open()) {
    result.errorCode    = "DIAG_OPEN_FAILED";
    result.errorMessage = "Cannot open: " + diagPath.string();
    return result;
  }

  nlohmann::json j;
  try {
    f >> j;
  } catch (const nlohmann::json::exception& ex) {
    result.errorCode    = "DIAG_PARSE_FAILED";
    result.errorMessage = std::string("JSON parse error: ") + ex.what();
    return result;
  }

  diagnostics_.clear();
  const auto& arr = j.value("diagnostics", nlohmann::json::array());
  for (const auto& item : arr) {
    Diagnostic d;
    d.id            = item.value("id", "");
    d.severity      = severityFromString(item.value("severity", "info"));
    d.category      = categoryFromString(item.value("category", "code"));
    d.message       = item.value("message", "");
    d.reason        = item.value("reason", "");
    d.suggestedFix  = item.value("hint", "");
    d.ruleId        = item.value("code", "");
    d.sourceEngine  = item.value("sourceEngine", "");
    d.createdAt     = item.value("createdAt", "");

    if (item.contains("affectedNodes") && item["affectedNodes"].is_array()) {
      for (const auto& n : item["affectedNodes"]) {
        d.affectedNodes.push_back(n.get<std::string>());
      }
    }
    if (item.contains("affectedConnections") && item["affectedConnections"].is_array()) {
      for (const auto& c : item["affectedConnections"]) {
        d.affectedConnections.push_back(c.get<std::string>());
      }
    }
    if (item.contains("affectedFiles") && item["affectedFiles"].is_array()) {
      for (const auto& f2 : item["affectedFiles"]) {
        d.affectedFiles.push_back(f2.get<std::string>());
      }
    }

    d = normalize(std::move(d));
    add(std::move(d));
    ++result.loadedCount;
  }

  result.success = true;
  return result;
}

DiagnosticSaveResult DiagnosticsEngine::save(
    const std::filesystem::path& projectRoot) {
  DiagnosticSaveResult result;
  const auto simDir   = projectRoot / "simulation";
  const auto diagPath = simDir / "diagnostics.json";

  std::error_code ec;
  std::filesystem::create_directories(simDir, ec);
  if (ec) {
    result.errorCode    = "DIAG_MKDIR_FAILED";
    result.errorMessage = "Cannot create directory: " + simDir.string();
    return result;
  }

  nlohmann::json arr = nlohmann::json::array();
  for (const auto& d : diagnostics_) {
    nlohmann::json item;
    item["id"]            = d.id;
    item["severity"]      = diagnosticSeverityToString(d.severity);
    item["category"]      = diagnosticCategoryToString(d.category);
    item["code"]          = d.ruleId;
    item["message"]       = d.message;
    item["reason"]        = d.reason;
    item["hint"]          = d.suggestedFix;
    item["sourceEngine"]  = d.sourceEngine;
    item["createdAt"]     = d.createdAt;
    item["affectedNodes"] = d.affectedNodes;
    item["affectedConnections"] = d.affectedConnections;
    item["affectedFiles"] = d.affectedFiles;
    arr.push_back(std::move(item));
  }

  nlohmann::json root;
  root["schemaVersion"] = "0.1.0";
  root["diagnostics"]   = std::move(arr);

  std::ofstream f(diagPath);
  if (!f.is_open()) {
    result.errorCode    = "DIAG_WRITE_FAILED";
    result.errorMessage = "Cannot write: " + diagPath.string();
    return result;
  }
  f << root.dump(2);
  if (!f) {
    result.errorCode    = "DIAG_WRITE_ERROR";
    result.errorMessage = "Write error: " + diagPath.string();
    return result;
  }

  result.success   = true;
  result.savedPath = diagPath;
  return result;
}

// ── Normalized add ────────────────────────────────────────────────────────────

DiagnosticAddResult DiagnosticsEngine::addDiagnostic(Diagnostic diagnostic) {
  DiagnosticAddResult result;
  diagnostic = normalize(std::move(diagnostic));
  result.assignedId = diagnostic.id;

  // content-dedup: id was derived from (sourceEngine:ruleId:message)
  const auto existing = std::find_if(
      diagnostics_.begin(), diagnostics_.end(),
      [&](const Diagnostic& d) { return d.id == diagnostic.id; });
  if (existing != diagnostics_.end()) {
    result.added = false;
    return result;
  }

  diagnostics_.push_back(std::move(diagnostic));
  result.added = true;
  return result;
}

std::size_t DiagnosticsEngine::addDiagnostics(std::vector<Diagnostic> diagnostics) {
  std::size_t added = 0;
  for (auto& d : diagnostics) {
    if (addDiagnostic(std::move(d)).added) {
      ++added;
    }
  }
  return added;
}

// ── Legacy mutators ───────────────────────────────────────────────────────────

void DiagnosticsEngine::add(Diagnostic diagnostic) {
  if (!diagnostic.id.empty()) {
    const auto existing = std::find_if(
        diagnostics_.begin(), diagnostics_.end(),
        [&](const Diagnostic& d) { return d.id == diagnostic.id; });
    if (existing != diagnostics_.end()) {
      return;
    }
  }
  diagnostics_.push_back(std::move(diagnostic));
}

void DiagnosticsEngine::report(Diagnostic diagnostic) {
  if (!diagnostic.id.empty()) {
    const auto existing = std::find_if(
        diagnostics_.begin(), diagnostics_.end(),
        [&](const Diagnostic& d) { return d.id == diagnostic.id; });
    if (existing != diagnostics_.end()) {
      *existing = std::move(diagnostic);
      return;
    }
  }
  diagnostics_.push_back(std::move(diagnostic));
}

void DiagnosticsEngine::clear() noexcept {
  diagnostics_.clear();
}

void DiagnosticsEngine::clearByRule(const std::string& ruleId) noexcept {
  diagnostics_.erase(
      std::remove_if(diagnostics_.begin(), diagnostics_.end(),
                     [&](const Diagnostic& d) { return d.ruleId == ruleId; }),
      diagnostics_.end());
}

DiagnosticClearResult DiagnosticsEngine::clearBySource(
    const std::string& sourceEngine) noexcept {
  DiagnosticClearResult result;
  const auto before = diagnostics_.size();
  diagnostics_.erase(
      std::remove_if(diagnostics_.begin(), diagnostics_.end(),
                     [&](const Diagnostic& d) {
                       return d.sourceEngine == sourceEngine;
                     }),
      diagnostics_.end());
  result.removed = before - diagnostics_.size();
  return result;
}

// ── Accessors ─────────────────────────────────────────────────────────────────

const std::vector<Diagnostic>& DiagnosticsEngine::diagnostics() const noexcept {
  return diagnostics_;
}

std::size_t DiagnosticsEngine::count() const noexcept {
  return diagnostics_.size();
}

std::size_t DiagnosticsEngine::countBySeverity(DiagnosticSeverity severity) const noexcept {
  return static_cast<std::size_t>(std::count_if(
      diagnostics_.begin(), diagnostics_.end(),
      [&](const Diagnostic& d) { return d.severity == severity; }));
}

std::vector<Diagnostic> DiagnosticsEngine::bySeverity(DiagnosticSeverity severity) const {
  std::vector<Diagnostic> out;
  std::copy_if(diagnostics_.begin(), diagnostics_.end(),
               std::back_inserter(out),
               [&](const Diagnostic& d) { return d.severity == severity; });
  return out;
}

std::vector<Diagnostic> DiagnosticsEngine::byCategory(DiagnosticCategory category) const {
  std::vector<Diagnostic> out;
  std::copy_if(diagnostics_.begin(), diagnostics_.end(),
               std::back_inserter(out),
               [&](const Diagnostic& d) { return d.category == category; });
  return out;
}

std::optional<Diagnostic> DiagnosticsEngine::findById(const std::string& id) const {
  const auto it = std::find_if(diagnostics_.begin(), diagnostics_.end(),
                                [&](const Diagnostic& d) { return d.id == id; });
  if (it == diagnostics_.end()) return std::nullopt;
  return *it;
}

std::vector<Diagnostic> DiagnosticsEngine::listAll() const {
  auto out = diagnostics_;
  std::stable_sort(out.begin(), out.end(), [](const Diagnostic& a, const Diagnostic& b) {
    return severityPriority(a.severity) < severityPriority(b.severity);
  });
  return out;
}

std::vector<Diagnostic> DiagnosticsEngine::listBySeverity(DiagnosticSeverity severity) const {
  std::vector<Diagnostic> out;
  for (const auto& d : listAll()) {
    if (d.severity == severity) out.push_back(d);
  }
  return out;
}

DiagnosticSummary DiagnosticsEngine::summarize() const noexcept {
  DiagnosticSummary s;
  s.total = diagnostics_.size();
  for (const auto& d : diagnostics_) {
    switch (d.severity) {
      case DiagnosticSeverity::Fatal:   ++s.fatal;    break;
      case DiagnosticSeverity::Error:   ++s.errors;   break;
      case DiagnosticSeverity::Warning: ++s.warnings; break;
      case DiagnosticSeverity::Info:    ++s.infos;    break;
      case DiagnosticSeverity::Hint:    ++s.hints;    break;
    }
  }
  s.hasBlockers = (s.fatal > 0 || s.errors > 0);
  return s;
}

bool DiagnosticsEngine::hasErrors() const noexcept {
  return countBySeverity(DiagnosticSeverity::Fatal) > 0 ||
         countBySeverity(DiagnosticSeverity::Error) > 0;
}

} // namespace nexussim::diagnostics
