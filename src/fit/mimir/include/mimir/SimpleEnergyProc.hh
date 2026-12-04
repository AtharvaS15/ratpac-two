#pragma once

#include <array>
#include <mimir/FitStrategy.hh>

namespace Mimir {

class SimpleEnergy : public FitStrategy {
 public:
  bool Configure(RAT::DBLinkPtr db_link) override;
  void Execute(ParamSet& params) override;

 private:
  // Convert total charge to energy
  // with a linear fit
  double p0 = 0.0;
  double p1 = 0.0;
  // Total number of non-dichroic 8-inch PMTs
  double npmts = 0.0;
  // Total active PMTs in this run
  int active_pmts = 0;
  // Types of pmts we want to exclude for this calculation
  static constexpr std::array<int, 3> excluded_pmt_types = {1, 2, 3};
};

}  // namespace Mimir
