#include "input.hpp"
#include <iostream>
#include <string>

void print_comparison(const ScenarioComparison& comparison){
 std::cout<<"scenario,baseline,total_demand,total_generation,renewable_used,firm_generation,unmet_demand,curtailed_renewable,operating_cost,final_stored_energy,delta_demand,delta_generation,delta_renewable_used,delta_firm_generation,delta_unmet_demand,delta_curtailed_renewable,delta_operating_cost,delta_final_stored_energy\n";
 for(const auto& row:comparison.scenarios){
  const auto& summary=row.summary;
  std::cout<<row.name<<','<<comparison.baseline<<','<<summary.total_demand<<','<<summary.total_generation<<','<<summary.total_renewable_used<<','<<summary.total_firm_generation<<','<<summary.total_unmet_demand<<','<<summary.total_curtailed_renewable<<','<<summary.total_operating_cost<<','<<summary.final_stored_energy<<','<<row.delta_demand<<','<<row.delta_generation<<','<<row.delta_renewable_used<<','<<row.delta_firm_generation<<','<<row.delta_unmet_demand<<','<<row.delta_curtailed_renewable<<','<<row.delta_operating_cost<<','<<row.delta_final_stored_energy<<'\n';
 }
}

int main(int argc,char** argv){
 const std::string mode=argc==2?argv[1]:"";
 const bool series=mode=="--simulate";
 const bool compare=mode=="--compare";
 if(argc>1&&!series&&!compare)return 2;
 try{
  if(compare){
   std::int64_t scenario_count;
   if(!(std::cin>>scenario_count)||scenario_count<2||scenario_count>static_cast<std::int64_t>(max_scenario_count))return 1;
   std::vector<NamedScenario> scenarios;scenarios.reserve(static_cast<std::size_t>(scenario_count));
   ScenarioInputBudget budget;
   for(std::int64_t i=0;i<scenario_count;++i){
    NamedScenario scenario;
    if(!(std::cin>>scenario.name)||!valid_scenario_name(scenario.name)||!read_plan(std::cin,scenario.plan,budget))return 1;
    scenarios.push_back(std::move(scenario));
   }
   std::string trailing;if(std::cin>>trailing)return 1;
   const auto result=compare_scenarios(scenarios);print_comparison(result);return 0;
  }
  if(series){
   SimulationPlan plan;ScenarioInputBudget budget;if(!read_plan(std::cin,plan,budget))return 1;
   const auto result=simulate(plan);
   std::cout<<"period,demand,renewable_available,renewable_to_load,renewable_used,charge_input,charge_loss,discharge_output,discharge_loss,stored_energy,firm_generation,total_generation,curtailed_renewable,unmet_demand,operating_cost\n";
   for(std::size_t i=0;i<result.periods.size();++i){const auto& row=result.periods[i];std::cout<<i<<','<<row.demand<<','<<row.renewable_available<<','<<row.renewable_to_load<<','<<row.renewable_used<<','<<row.charge_input<<','<<row.charge_loss<<','<<row.discharge_output<<','<<row.discharge_loss<<','<<row.stored_energy<<','<<row.firm_generation<<','<<row.total_generation<<','<<row.curtailed_renewable<<','<<row.unmet_demand<<','<<row.operating_cost<<'\n';}
   const auto& total=result.summary;
   std::cout<<"summary,"<<total.total_demand<<','<<total.total_renewable_available<<','<<total.total_renewable_to_load<<','<<total.total_renewable_used<<','<<total.total_charge_input<<','<<total.total_charge_loss<<','<<total.total_discharge_output<<','<<total.total_discharge_loss<<','<<total.final_stored_energy<<','<<total.total_firm_generation<<','<<total.total_generation<<','<<total.total_curtailed_renewable<<','<<total.total_unmet_demand<<','<<total.total_operating_cost<<'\n';
   return 0;
  }
  std::int64_t demand;int n;
  if(!(std::cin>>demand>>n)||n<0||n>1000000)return 1;
  std::vector<Unit> units(static_cast<std::size_t>(n));for(auto& unit:units)if(!(std::cin>>unit.capacity>>unit.cost))return 1;
  const auto result=dispatch(demand,units);std::cout<<"unmet "<<result.unmet<<"\n";for(const auto output:result.output)std::cout<<output<<" ";std::cout<<"\n";
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
 return 0;
}
