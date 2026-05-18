#include <nexussim/power/PowerAnalyzer.hpp>

namespace nexussim::power {

PowerAnalysisResult PowerAnalyzer::analyze(
    const std::vector<PowerSource>& sources,
    const std::vector<PowerConsumer>& consumers) const {
  PowerAnalysisResult result;
  result.typicalCurrentA         = sumTypicalCurrent(consumers);
  result.peakCurrentA            = sumPeakCurrent(consumers);
  result.estimatedRuntimeMinutes = estimateRuntime(sources, result.typicalCurrentA);
  return result;
}

double PowerAnalyzer::sumTypicalCurrent(
    const std::vector<PowerConsumer>& consumers) noexcept {
  double total = 0.0;
  for (const auto& c : consumers) total += c.typicalCurrentA;
  return total;
}

double PowerAnalyzer::sumPeakCurrent(
    const std::vector<PowerConsumer>& consumers) noexcept {
  double total = 0.0;
  for (const auto& c : consumers) total += c.peakCurrentA;
  return total;
}

double PowerAnalyzer::estimateRuntime(const std::vector<PowerSource>& sources,
                                       double typicalCurrentA) noexcept {
  if (typicalCurrentA <= 0.0) return -1.0;

  // Use the battery with the highest capacity for the estimate.
  double bestCapacityMah = 0.0;
  for (const auto& src : sources) {
    if (src.type == PowerSourceType::Battery && src.battery.has_value()) {
      if (src.battery->capacityMah > bestCapacityMah) {
        bestCapacityMah = src.battery->capacityMah;
      }
    }
  }
  if (bestCapacityMah <= 0.0) return -1.0;

  // runtime_minutes = (capacity_mah / 1000.0 / current_a) * 60
  return (bestCapacityMah / 1000.0 / typicalCurrentA) * 60.0;
}

} // namespace nexussim::power
