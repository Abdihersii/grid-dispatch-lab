#include "core.hpp"
#include "input.hpp"
#include <cassert>
#include <limits>
#include <sstream>
#include <string>
int main(){
 auto r=dispatch(80,{{30,2},{70,1}});assert((r.output==std::vector<std::int64_t>{10,70}));assert(r.unmet==0);auto s=dispatch(100,{{10,1}});assert(s.unmet==90);bool failed=false;try{dispatch(-1,{});}catch(const std::invalid_argument&){failed=true;}assert(failed);auto z=dispatch(0,{});assert(z.unmet==0);

 SimulationPlan plan;
 plan.units={{100,2}};
 plan.storage={20,0,5,7,100,100};
 plan.periods={{5,12},{10,0},{150,0}};
 const auto result=simulate(plan);
 assert(result.periods.size()==3);
 assert(result.periods[0].renewable_to_load==5);assert(result.periods[0].charge_input==5);
 assert(result.periods[0].stored_energy==5);assert(result.periods[0].curtailed_renewable==2);
 assert(result.periods[0].operating_cost==0);
 assert(result.periods[1].discharge_output==5);assert(result.periods[1].firm_generation==5);
 assert(result.periods[1].stored_energy==0);assert(result.periods[1].operating_cost==10);
 assert(result.periods[2].unmet_demand==50);assert(result.periods[2].firm_generation==100);
 assert(result.summary.total_demand==165);assert(result.summary.total_unmet_demand==50);
 assert(result.summary.total_operating_cost==210);
 for(const auto& row:result.periods){
  assert(row.renewable_used+row.curtailed_renewable==row.renewable_available);
  assert(row.total_generation==row.demand-row.unmet_demand+row.charge_input);
  assert(row.stored_energy>=0&&row.stored_energy<=plan.storage.capacity);
 }

 SimulationPlan efficiency;
 efficiency.units={{10,3}};efficiency.storage={10,0,5,5,50,50};efficiency.periods={{0,5},{2,0}};
 const auto lossy=simulate(efficiency);
 assert(lossy.periods[0].stored_energy==2);assert(lossy.periods[1].discharge_output==1);
 assert(lossy.periods[1].firm_generation==1);assert(lossy.periods[1].stored_energy==0);
 assert(lossy.periods[0].charge_loss==3);assert(lossy.periods[1].discharge_loss==1);
 assert(lossy.summary.total_generation==7);
 assert(lossy.summary.total_storage_loss==4);

 SimulationPlan limits;
 limits.units={{10,1}};limits.storage={3,0,10,1,100,100};limits.periods={{0,10},{5,0}};
 const auto constrained=simulate(limits);
 assert(constrained.periods[0].charge_input==3);assert(constrained.periods[0].curtailed_renewable==7);
 assert(constrained.periods[1].discharge_output==1);assert(constrained.periods[1].firm_generation==4);
 assert(constrained.periods[1].stored_energy==2);

 bool invalid=false;try{auto bad=plan;bad.storage.charge_efficiency_percent=0;(void)simulate(bad);}catch(const std::invalid_argument&){invalid=true;}assert(invalid);
 bool negative=false;try{auto bad=plan;bad.periods[0].demand=-1;(void)simulate(bad);}catch(const std::invalid_argument&){negative=true;}assert(negative);
 bool overflow=false;try{SimulationPlan bad;bad.units={{std::numeric_limits<std::int64_t>::max(),2}};bad.periods={{std::numeric_limits<std::int64_t>::max(),0}};(void)simulate(bad);}catch(const std::overflow_error&){overflow=true;}assert(overflow);
 SimulationPlan empty;empty.storage={3,2,1,1,100,100};assert(simulate(empty).summary.final_stored_energy==2);
 bool limited=false;try{SimulationPlan large;large.units.resize(1000);large.periods.resize(5001);(void)simulate(large);}catch(const std::invalid_argument&){limited=true;}assert(limited);

 SimulationPlan baseline;baseline.units={{100,2}};baseline.periods={{10,0},{10,0}};
 SimulationPlan renewable=baseline;renewable.periods={{10,10},{10,10}};
 SimulationPlan high_demand=baseline;high_demand.periods={{15,0},{15,0}};
 const auto scenarios=compare_scenarios({{"baseline",baseline},{"solar-case",renewable},{"high-demand",high_demand}});
 assert(scenarios.baseline=="baseline"&&scenarios.scenarios.size()==3);
 assert(scenarios.scenarios[0].delta_demand==0&&scenarios.scenarios[0].delta_operating_cost==0);
 assert(scenarios.scenarios[1].summary.total_renewable_used==20);
 assert(scenarios.scenarios[1].delta_generation==0&&scenarios.scenarios[1].delta_renewable_used==20);
 assert(scenarios.scenarios[1].delta_firm_generation==-20&&scenarios.scenarios[1].delta_operating_cost==-40);
 assert(scenarios.scenarios[2].delta_demand==10&&scenarios.scenarios[2].delta_generation==10);
 assert(scenarios.scenarios[2].delta_firm_generation==10&&scenarios.scenarios[2].delta_operating_cost==20);
 SimulationPlan full_range;full_range.units={{std::numeric_limits<std::int64_t>::max(),0}};full_range.periods={{std::numeric_limits<std::int64_t>::max(),0}};
 SimulationPlan zero_range;zero_range.units={{0,0}};zero_range.periods={{0,0}};
 const auto negative_extreme=compare_scenarios({{"max-output",full_range},{"zero-output",zero_range}});
 assert(negative_extreme.scenarios[1].delta_demand==std::numeric_limits<std::int64_t>::min()+1);
 assert(negative_extreme.scenarios[1].delta_generation==std::numeric_limits<std::int64_t>::min()+1);
 auto rejects_scenarios=[](const std::vector<NamedScenario>& inputs){try{(void)compare_scenarios(inputs);}catch(const std::invalid_argument&){return true;}return false;};
 assert(rejects_scenarios({{"only",baseline}}));
 assert(rejects_scenarios({{"same",baseline},{"same",renewable}}));
 assert(rejects_scenarios({{"bad,name",baseline},{"other",renewable}}));
 auto different_horizon=renewable;different_horizon.periods.pop_back();
 assert(rejects_scenarios({{"baseline",baseline},{"short",different_horizon}}));
 SimulationPlan long_horizon=baseline;long_horizon.periods.resize(50001);
 assert(rejects_scenarios({{"long-a",long_horizon},{"long-b",long_horizon}}));
 SimulationPlan broad; broad.units.resize(100);broad.periods.resize(25001);
 assert(rejects_scenarios({{"work-a",broad},{"work-b",broad}}));

 ScenarioInputBudget period_budget;period_budget.reserve_plan(1,50000);
 std::istringstream too_many_periods("1 50001");SimulationPlan rejected_period_plan;
 bool period_rejected=false;try{(void)read_plan(too_many_periods,rejected_period_plan,period_budget);}catch(const std::invalid_argument&){period_rejected=true;}
 assert(period_rejected&&rejected_period_plan.units.empty()&&rejected_period_plan.periods.empty());
 assert(period_budget.aggregate_periods()==50000&&period_budget.aggregate_unit_periods()==50000);
 ScenarioInputBudget work_budget;work_budget.reserve_plan(100,25000);
 std::istringstream too_much_work("100 25001");SimulationPlan rejected_work_plan;
 bool work_rejected=false;try{(void)read_plan(too_much_work,rejected_work_plan,work_budget);}catch(const std::invalid_argument&){work_rejected=true;}
 assert(work_rejected&&rejected_work_plan.units.empty()&&rejected_work_plan.periods.empty());
 assert(work_budget.aggregate_periods()==25000&&work_budget.aggregate_unit_periods()==2500000);
}
