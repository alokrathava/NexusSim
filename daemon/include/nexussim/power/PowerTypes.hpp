#pragma once

#include <optional>
#include <string>
#include <vector>

namespace nexussim::power {

enum class PowerSourceType { Battery, DirectSupply, Unknown };

struct BatteryProfile {
  double nominalVoltageV{0.0};
  // Repurposes the component electrical.powerConsumption field for battery capacity.
  double capacityMah{0.0};
  double maxDischargeCurrentA{0.0};
};

struct PowerSource {
  std::string sourceId;
  std::string instanceId;
  PowerSourceType type{PowerSourceType::Unknown};
  double nominalVoltageV{0.0};
  std::optional<BatteryProfile> battery;
};

struct VoltageRail {
  std::string railId;
  double voltage{0.0};
  double maxCurrentA{0.0};
  std::string sourceId;
};

struct PowerConsumer {
  std::string instanceId;
  std::string componentId;
  double typicalCurrentA{0.0};
  double peakCurrentA{0.0};
  double operatingVoltage{0.0};
  bool isMotor{false};
  bool isMcu{false};
  bool isSbc{false};
  bool isMotorDriver{false};
};

struct Regulator {
  std::string instanceId;
  std::string componentId;
  double inputVoltage{0.0};   // not yet derivable from component schema alone; 0 = unknown
  double outputVoltage{0.0};
  double maxCurrentA{0.0};
  bool isBuck{false};         // true = buck/boost, false = linear
};

struct PowerAnalysisResult {
  double typicalCurrentA{0.0};
  double peakCurrentA{0.0};
  double estimatedRuntimeMinutes{-1.0};  // -1 = no battery or no load
};

enum class PowerDiagnosticSeverity { Info, Warning, Error };

const char* powerDiagnosticSeverityToString(PowerDiagnosticSeverity s) noexcept;

struct PowerDiagnostic {
  PowerDiagnosticSeverity severity{PowerDiagnosticSeverity::Info};
  std::string code;
  std::string message;
  std::string reason;
  std::string suggestedFix;
  std::vector<std::string> affectedNodes;
  std::string ruleId;
};

struct PowerReport {
  std::string schemaVersion{"1.0.0"};
  std::vector<PowerSource> sources;
  std::vector<VoltageRail> rails;
  std::vector<PowerConsumer> consumers;
  std::vector<Regulator> regulators;
  PowerAnalysisResult analysis;
  std::vector<PowerDiagnostic> diagnostics;
};

struct PowerLoadResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;

  static PowerLoadResult ok() {
    PowerLoadResult r;
    r.success = true;
    return r;
  }
  static PowerLoadResult err(std::string code, std::string msg) {
    PowerLoadResult r;
    r.errorCode    = std::move(code);
    r.errorMessage = std::move(msg);
    return r;
  }
};

struct PowerValidationResult {
  bool valid{true};
  std::vector<PowerDiagnostic> diagnostics;
};

} // namespace nexussim::power
