#include <RAT/DB.hh>
#include <RAT/DS/EV.hh>
#include <RAT/DS/Run.hh>
#include <RAT/DS/RunStore.hh>
#include <RAT/FitterInputHandler.hh>
#include <RAT/Log.hh>
#include <algorithm>
#include <array>
#include <cmath>
#include <mimir/Common.hh>
#include <mimir/Factory.hh>
#include <mimir/FitStrategy.hh>

namespace Mimir {

class SimpleEnergy : public FitStrategy {
 public:
 
  bool Configure(RAT::DBLinkPtr) override {

    active_pmts = 0;
    const RAT::DS::Run* run = RAT::DS::RunStore::GetCurrentRun();
    if (!run || !run->GetPMTInfo()) return false;

    RAT::DBLinkPtr calibration = RAT::DB::Get()->GetLink("SIMPLE_ENERGY", "", run->GetID());

    //get the intercept (p0) and slope (p1), Q = p0 + p1E
    p0 = calibration->GetD("p0");
    p1 = calibration->GetD("p1");
    npmts = calibration->GetD("npmts");
    RAT::Log::Assert(std::isfinite(p0) && std::isfinite(p1) && p1 > 0 &&
                         std::isfinite(npmts) && npmts > 0,
                     "Mimir::SimpleEnergy: invalid charge calibration in SIMPLE_ENERGY");

    const auto* pmt_info = run->GetPMTInfo();
    const auto* channel_status = run->GetChannelStatus();

    //if the pmt is an excluded type skip, otherwise increment to get the total number of online pmts
    for (int id = 0; id < pmt_info->GetPMTCount(); ++id) {
      const int type = pmt_info->GetType(id);
      if (std::find(excluded_pmt_types.begin(), excluded_pmt_types.end(), type) != excluded_pmt_types.end()) continue;
      if (channel_status->GetOnlineByPMTID(id)) ++active_pmts;
    }

    return true;
  }

  void Execute(ParamSet& params) override {
    auto& energy = params.energy.components.front();
    energy.status = ParamStatus::FIXED;
    energy.fit_valid = false;
    energy.value = INVALID;
    if (active_pmts == 0) return;

    const EventInput input(*input_handler);
    RAT::DS::EV* ev = input.GetEvent();
    if (!ev) return;

    const auto pmtIDs = ev->GetAllCleanedDigitPMTIDs();
    if (pmtIDs.empty()) return;

    double total_charge = 0.0;
    for (int id : pmtIDs) {
      RAT::DS::DigitPMT* digitpmt = ev->GetOrCreateDigitPMT(id);
      const double charge = digitpmt->GetDigitizedCharge();
      if (charge == INVALID) return;
      total_charge += charge;
    }

    const double estimate = (total_charge - p0) / p1 * (npmts / active_pmts);
    if (std::isfinite(estimate)) {
      energy.value = estimate;
      energy.fit_valid = true;
    }
  }

 private:
  class EventInput : private RAT::FitterInputHandler {
   public:
    explicit EventInput(const RAT::FitterInputHandler& handler)
        : RAT::FitterInputHandler(handler) {}

    RAT::DS::EV* GetEvent() const { return ev; }
  };

  double p0 = 0.0;
  double p1 = 0.0;
  double npmts = 0.0;
  int active_pmts = 0;
  static constexpr std::array<int, 3> excluded_pmt_types = {1, 2, 3};
};

}  // namespace Mimir

MIMIR_REGISTER_TYPE(Mimir::FitStrategy, Mimir::SimpleEnergy, "SimpleEnergy")
