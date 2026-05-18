#pragma once

#include <nexussim/power/PowerTypes.hpp>

#include <vector>

namespace nexussim::power {

// Computes power analysis metrics from power graph data.
// All methods are pure/const — no state mutation.
class PowerAnalyzer {
public:
  PowerAnalysisResult analyze(
      const std::vector<PowerSource>& sources,
      const std::vector<PowerConsumer>& consumers) const;

private:
  static double sumTypicalCurrent(const std::vector<PowerConsumer>& consumers) noexcept;
  static double sumPeakCurrent(const std::vector<PowerConsumer>& consumers) noexcept;
  // Returns -1 if no battery with capacity data exists, or if load is zero.
  static double estimateRuntime(const std::vector<PowerSource>& sources,
                                double typicalCurrentA) noexcept;
};

} // namespace nexussim::power
