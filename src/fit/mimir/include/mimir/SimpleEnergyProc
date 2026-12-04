#pragma once

#include <array>
#include <mimir/FitStrategy.hh>

namespace Mimir {

class SimpleEnergy : public FitStrategy {
 public:
  bool Configure(RAT::DBLinkPtr db_link) override;
  void Execute(ParamSet& params) override;

 private:
  double p0 = 0.0;
  double p1 = 0.0;
  double npmts = 0.0;
  int active_pmts = 0;
  static constexpr std::array<int, 3> excluded_pmt_types = {1, 2, 3};
};

}  // namespace Mimir
