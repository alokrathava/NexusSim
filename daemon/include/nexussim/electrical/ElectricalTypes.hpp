#pragma once

#include <optional>
#include <string>
#include <vector>

namespace nexussim::electrical {

struct ElectricalPinRef {
  std::string instanceId;
  std::string pin;
};

struct ElectricalNet {
  std::string netId;
  std::string name;
  std::string type;  // "signal", "power", "ground"
  std::vector<ElectricalPinRef> connections;
};

struct ElectricalComponentInstance {
  std::string instanceId;
  std::string componentId;
  std::string displayName;
};

struct AddElectricalComponentRequest {
  std::string instanceId;
  std::string componentId;
  std::string displayName;
};

struct ConnectPinsRequest {
  std::string netId;    // If empty, a net ID is auto-generated.
  std::string netName;
  std::string netType;  // "signal", "power", or "ground". Defaults to "signal".
  ElectricalPinRef from;
  ElectricalPinRef to;
};

struct DisconnectPinsRequest {
  std::string netId;
  ElectricalPinRef pinRef;
};

enum class ElectricalDiagnosticSeverity {
  Info,
  Warning,
  Error
};

struct ElectricalDiagnostic {
  ElectricalDiagnosticSeverity severity{ElectricalDiagnosticSeverity::Info};
  std::string code;
  std::string message;
  std::optional<std::string> instanceId;
  std::optional<std::string> netId;
};

// ── Result types ─────────────────────────────────────────────────────────────

struct ElectricalLoadResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;

  static ElectricalLoadResult ok() {
    ElectricalLoadResult r;
    r.success = true;
    return r;
  }
  static ElectricalLoadResult err(std::string code, std::string msg) {
    ElectricalLoadResult r;
    r.errorCode    = std::move(code);
    r.errorMessage = std::move(msg);
    return r;
  }
};

struct ElectricalMutationResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;

  static ElectricalMutationResult ok() {
    ElectricalMutationResult r;
    r.success = true;
    return r;
  }
  static ElectricalMutationResult err(std::string code, std::string msg) {
    ElectricalMutationResult r;
    r.errorCode    = std::move(code);
    r.errorMessage = std::move(msg);
    return r;
  }
};

struct ElectricalValidationResult {
  bool valid{true};
  std::vector<ElectricalDiagnostic> diagnostics;
};

struct ElectricalSaveResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;

  static ElectricalSaveResult ok() {
    ElectricalSaveResult r;
    r.success = true;
    return r;
  }
  static ElectricalSaveResult err(std::string code, std::string msg) {
    ElectricalSaveResult r;
    r.errorCode    = std::move(code);
    r.errorMessage = std::move(msg);
    return r;
  }
};

} // namespace nexussim::electrical
