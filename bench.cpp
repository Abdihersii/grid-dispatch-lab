#include "core.hpp"
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <vector>

using Clock=std::chrono::steady_clock;

template<class Workload>
void measure(const char* label,Workload workload){
 constexpr int runs=9;std::vector<double> milliseconds;milliseconds.reserve(runs);std::int64_t checksum=0;
 for(int i=0;i<runs;++i){const auto start=Clock::now();checksum+=workload();const auto end=Clock::now();milliseconds.push_back(std::chrono::duration<double,std::milli>(end-start).count());}
 std::sort(milliseconds.begin(),milliseconds.end());std::cout<<label<<" median_ms="<<milliseconds[milliseconds.size()/2]<<" runs="<<runs<<" checksum="<<checksum<<'\n';
}

int main(){
 SimulationPlan flat;flat.units.reserve(256);flat.periods.reserve(1000);
 for(std::int64_t i=0;i<256;++i)flat.units.push_back({1000,(i*37)%10000});
 for(std::int64_t t=0;t<1000;++t)flat.periods.push_back({20000+(t%500),0});
 // The reference aggregates a dispatch result and cost per period. The time
 // series API also materializes full per-period reports, so this is an
 // end-to-end path comparison, not an isolated sorting benchmark.
 measure("manual_dispatch_cost_loop_reference",[&]{std::int64_t checksum=0;for(const auto& period:flat.periods){const auto result=dispatch(period.demand,flat.units);std::int64_t cost=0;for(std::size_t i=0;i<flat.units.size();++i)cost+=result.output[i]*flat.units[i].cost;checksum+=period.demand-result.unmet+cost;}return checksum;});
 measure("time_series_full_report",[&]{const auto result=simulate(flat);return result.summary.total_generation+result.summary.total_operating_cost;});
 SimulationPlan renewable=flat;renewable.storage={50000,10000,2000,1500,90,90};
 for(std::size_t i=0;i<renewable.periods.size();++i)renewable.periods[i].renewable_available=static_cast<std::int64_t>(i%7)*1500;
 measure("renewables_and_storage_full_report",[&]{const auto result=simulate(renewable);return result.summary.total_generation+result.summary.total_operating_cost;});
 std::vector<NamedScenario> scenarios;scenarios.reserve(4);scenarios.push_back({"baseline",flat});
 for(std::int64_t scenario=1;scenario<4;++scenario){
  auto plan=flat;plan.storage=renewable.storage;
  for(std::size_t i=0;i<plan.periods.size();++i)plan.periods[i].renewable_available=static_cast<std::int64_t>((i+static_cast<std::size_t>(scenario))%7)*scenario*500;
  scenarios.push_back({"renewable-"+std::to_string(scenario),std::move(plan)});
 }
 measure("four_scenario_comparison",[&]{const auto result=compare_scenarios(scenarios);std::int64_t checksum=0;for(const auto& row:result.scenarios)checksum+=row.summary.total_generation+row.summary.total_operating_cost+row.delta_operating_cost;return checksum;});
}
