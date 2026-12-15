#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
struct Unit{std::int64_t capacity,cost;};
struct Dispatch{std::vector<std::int64_t> output;std::int64_t unmet;};

namespace grid_detail {
inline std::vector<std::size_t> merit_order(const std::vector<Unit>& units){
 std::vector<std::size_t> order;order.reserve(units.size());
 for(std::size_t i=0;i<units.size();++i){if(units[i].capacity<0||units[i].cost<0)throw std::invalid_argument("negative unit input");order.push_back(i);}
 std::stable_sort(order.begin(),order.end(),[&](auto a,auto b){return units[a].cost<units[b].cost;});return order;
}
inline Dispatch dispatch_ordered(std::int64_t demand,const std::vector<Unit>& units,const std::vector<std::size_t>& order){
 Dispatch result{std::vector<std::int64_t>(units.size()),demand};
 for(const auto i:order){const auto amount=std::min(result.unmet,units[i].capacity);result.output[i]=amount;result.unmet-=amount;}
 return result;
}
inline std::int64_t add(std::int64_t a,std::int64_t b){
 if(a<0||b<0||b>std::numeric_limits<std::int64_t>::max()-a)throw std::overflow_error("energy or cost total overflow");
 return a+b;
}
inline std::int64_t multiply(std::int64_t a,std::int64_t b){
 if(a<0||b<0||(a!=0&&b>std::numeric_limits<std::int64_t>::max()/a))throw std::overflow_error("energy or cost product overflow");
 return a*b;
}
inline std::int64_t percent_floor(std::int64_t value,std::int64_t percent){
 return (value/100)*percent+((value%100)*percent)/100;
}
inline std::int64_t percent_ceil(std::int64_t value,std::int64_t numerator,std::int64_t denominator){
 const auto divisor=std::gcd(numerator,denominator);numerator/=divisor;denominator/=divisor;
 const auto quotient=value/denominator,remainder=value%denominator;
 const auto whole=multiply(quotient,numerator);const auto tail=(remainder*numerator+denominator-1)/denominator;
 return add(whole,tail);
}
}

inline Dispatch dispatch(std::int64_t demand,const std::vector<Unit>& units){
 if(demand<0)throw std::invalid_argument("negative demand");
 const auto order=grid_detail::merit_order(units);return grid_detail::dispatch_ordered(demand,units,order);
}

struct StorageSpec{
 std::int64_t capacity=0;
 std::int64_t initial_energy=0;
 std::int64_t charge_limit=0;
 std::int64_t discharge_limit=0;
 std::int64_t charge_efficiency_percent=100;
 std::int64_t discharge_efficiency_percent=100;
};
struct PeriodInput{std::int64_t demand=0;std::int64_t renewable_available=0;};
struct SimulationPlan{std::vector<Unit> units;StorageSpec storage;std::vector<PeriodInput> periods;};
struct PeriodReport{
 std::int64_t demand=0,renewable_available=0,renewable_to_load=0,renewable_used=0;
 std::int64_t charge_input=0,discharge_output=0,stored_energy=0,curtailed_renewable=0;
 std::int64_t charge_loss=0,discharge_loss=0;
 std::int64_t firm_generation=0,total_generation=0,unmet_demand=0,operating_cost=0;
 std::vector<std::int64_t> firm_output;
};
struct SimulationSummary{
 std::int64_t total_demand=0,total_renewable_available=0,total_renewable_to_load=0,total_renewable_used=0;
 std::int64_t total_charge_input=0,total_discharge_output=0,total_firm_generation=0;
 std::int64_t total_generation=0,total_curtailed_renewable=0,total_unmet_demand=0,total_operating_cost=0;
 std::int64_t total_charge_loss=0,total_discharge_loss=0,total_storage_loss=0;
 std::int64_t final_stored_energy=0;
};
struct SimulationReport{std::vector<PeriodReport> periods;SimulationSummary summary;};

struct NamedScenario{std::string name;SimulationPlan plan;};
struct ScenarioResult{
 std::string name;
 SimulationSummary summary;
 std::int64_t delta_demand=0,delta_generation=0,delta_renewable_used=0;
 std::int64_t delta_firm_generation=0,delta_unmet_demand=0,delta_curtailed_renewable=0;
 std::int64_t delta_operating_cost=0,delta_final_stored_energy=0;
};
struct ScenarioComparison{std::string baseline;std::vector<ScenarioResult> scenarios;};

inline constexpr std::size_t max_scenario_count=16;
inline constexpr std::size_t max_scenario_periods=100000;
inline constexpr std::size_t max_scenario_unit_periods=5000000;
inline constexpr std::size_t max_simulation_units=100000;
inline constexpr std::size_t max_simulation_periods=100000;

class ScenarioInputBudget{
 std::size_t aggregate_periods_=0,aggregate_unit_periods_=0;
public:
 std::size_t aggregate_periods()const noexcept{return aggregate_periods_;}
 std::size_t aggregate_unit_periods()const noexcept{return aggregate_unit_periods_;}
 void reserve_plan(std::size_t unit_count,std::size_t period_count){
  if(unit_count>max_simulation_units||period_count>max_simulation_periods)throw std::invalid_argument("scenario input limit exceeded");
  if(unit_count>0&&period_count>max_scenario_unit_periods/unit_count)throw std::invalid_argument("scenario result limit exceeded");
  if(period_count>max_scenario_periods-aggregate_periods_)throw std::invalid_argument("aggregate scenario period limit exceeded");
  const auto work=unit_count*period_count;
  if(work>max_scenario_unit_periods-aggregate_unit_periods_)throw std::invalid_argument("aggregate scenario result limit exceeded");
  aggregate_periods_+=period_count;aggregate_unit_periods_+=work;
 }
};

inline bool valid_scenario_name(const std::string& name){
 if(name.empty()||name.size()>64)return false;
 for(const unsigned char c:name){
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;
 }
 return true;
}

inline std::int64_t signed_delta(std::int64_t candidate,std::int64_t baseline){
 return candidate>=baseline?candidate-baseline:-(baseline-candidate);
}

inline SimulationReport simulate(const SimulationPlan& plan){
 if(plan.periods.size()>100000||(!plan.units.empty()&&plan.periods.size()>5000000/plan.units.size()))throw std::invalid_argument("simulation result limit exceeded");
 const auto order=grid_detail::merit_order(plan.units);const auto& storage=plan.storage;
 if(storage.capacity<0||storage.initial_energy<0||storage.initial_energy>storage.capacity||storage.charge_limit<0||storage.discharge_limit<0||storage.charge_efficiency_percent<1||storage.charge_efficiency_percent>100||storage.discharge_efficiency_percent<1||storage.discharge_efficiency_percent>100)throw std::invalid_argument("invalid storage specification");
 SimulationReport report;report.periods.reserve(plan.periods.size());std::int64_t stored=storage.initial_energy;report.summary.final_stored_energy=stored;
 for(const auto& input:plan.periods){
  if(input.demand<0||input.renewable_available<0)throw std::invalid_argument("negative period input");
  PeriodReport row;row.demand=input.demand;row.renewable_available=input.renewable_available;
  row.renewable_to_load=std::min(input.demand,input.renewable_available);
  auto residual=input.demand-row.renewable_to_load;
  if(input.renewable_available>input.demand){
   const auto surplus=input.renewable_available-input.demand;const auto room=storage.capacity-stored;
   row.charge_input=std::min(surplus,storage.charge_limit);
   auto stored_delta=grid_detail::percent_floor(row.charge_input,storage.charge_efficiency_percent);
   if(stored_delta>room){const auto max_input=grid_detail::percent_ceil(room+1,100,storage.charge_efficiency_percent)-1;row.charge_input=std::min(row.charge_input,max_input);stored_delta=grid_detail::percent_floor(row.charge_input,storage.charge_efficiency_percent);}
   if(stored_delta==0)row.charge_input=0;
   row.charge_loss=row.charge_input-stored_delta;
   stored=grid_detail::add(stored,stored_delta);
  }else if(residual>0){
   const auto deliverable=grid_detail::percent_floor(stored,storage.discharge_efficiency_percent);
   row.discharge_output=std::min({residual,storage.discharge_limit,deliverable});
   if(row.discharge_output>0){const auto energy_removed=grid_detail::percent_ceil(row.discharge_output,100,storage.discharge_efficiency_percent);row.discharge_loss=energy_removed-row.discharge_output;stored-=energy_removed;residual-=row.discharge_output;}
  }
  const auto firm=grid_detail::dispatch_ordered(residual,plan.units,order);row.firm_output=firm.output;row.unmet_demand=firm.unmet;
  for(std::size_t i=0;i<plan.units.size();++i){row.firm_generation=grid_detail::add(row.firm_generation,row.firm_output[i]);row.operating_cost=grid_detail::add(row.operating_cost,grid_detail::multiply(row.firm_output[i],plan.units[i].cost));}
  row.renewable_used=grid_detail::add(row.renewable_to_load,row.charge_input);
  row.curtailed_renewable=input.renewable_available-row.renewable_used;
  row.total_generation=grid_detail::add(grid_detail::add(row.renewable_used,row.discharge_output),row.firm_generation);
  row.stored_energy=stored;
  auto& total=report.summary;
  total.total_demand=grid_detail::add(total.total_demand,row.demand);
  total.total_renewable_available=grid_detail::add(total.total_renewable_available,row.renewable_available);
  total.total_renewable_to_load=grid_detail::add(total.total_renewable_to_load,row.renewable_to_load);
  total.total_renewable_used=grid_detail::add(total.total_renewable_used,row.renewable_used);
  total.total_charge_input=grid_detail::add(total.total_charge_input,row.charge_input);
  total.total_discharge_output=grid_detail::add(total.total_discharge_output,row.discharge_output);
  total.total_firm_generation=grid_detail::add(total.total_firm_generation,row.firm_generation);
  total.total_generation=grid_detail::add(total.total_generation,row.total_generation);
  total.total_curtailed_renewable=grid_detail::add(total.total_curtailed_renewable,row.curtailed_renewable);
  total.total_unmet_demand=grid_detail::add(total.total_unmet_demand,row.unmet_demand);
  total.total_operating_cost=grid_detail::add(total.total_operating_cost,row.operating_cost);
  total.total_charge_loss=grid_detail::add(total.total_charge_loss,row.charge_loss);
  total.total_discharge_loss=grid_detail::add(total.total_discharge_loss,row.discharge_loss);
  total.total_storage_loss=grid_detail::add(total.total_storage_loss,grid_detail::add(row.charge_loss,row.discharge_loss));
  total.final_stored_energy=stored;
  report.periods.push_back(std::move(row));
 }
 return report;
}

inline ScenarioComparison compare_scenarios(const std::vector<NamedScenario>& scenarios){
 if(scenarios.size()<2||scenarios.size()>max_scenario_count)throw std::invalid_argument("scenario count must be between 2 and 16");
 std::unordered_set<std::string> names;
 names.reserve(scenarios.size());
 const auto horizon=scenarios.front().plan.periods.size();
 ScenarioInputBudget budget;
 for(const auto& scenario:scenarios){
  if(!valid_scenario_name(scenario.name)||!names.insert(scenario.name).second)throw std::invalid_argument("scenario names must be unique and use letters, digits, dot, underscore, or hyphen");
  if(scenario.plan.periods.size()!=horizon)throw std::invalid_argument("scenarios must use the same period count");
  budget.reserve_plan(scenario.plan.units.size(),scenario.plan.periods.size());
 }
 ScenarioComparison comparison;comparison.baseline=scenarios.front().name;comparison.scenarios.reserve(scenarios.size());
 SimulationSummary baseline{};
 for(std::size_t i=0;i<scenarios.size();++i){
  const auto report=simulate(scenarios[i].plan);
  const auto& summary=report.summary;
  if(i==0)baseline=summary;
  ScenarioResult row;row.name=scenarios[i].name;row.summary=summary;
  row.delta_demand=signed_delta(summary.total_demand,baseline.total_demand);
  row.delta_generation=signed_delta(summary.total_generation,baseline.total_generation);
  row.delta_renewable_used=signed_delta(summary.total_renewable_used,baseline.total_renewable_used);
  row.delta_firm_generation=signed_delta(summary.total_firm_generation,baseline.total_firm_generation);
  row.delta_unmet_demand=signed_delta(summary.total_unmet_demand,baseline.total_unmet_demand);
  row.delta_curtailed_renewable=signed_delta(summary.total_curtailed_renewable,baseline.total_curtailed_renewable);
  row.delta_operating_cost=signed_delta(summary.total_operating_cost,baseline.total_operating_cost);
  row.delta_final_stored_energy=signed_delta(summary.final_stored_energy,baseline.final_stored_energy);
  comparison.scenarios.push_back(std::move(row));
 }
 return comparison;
}
