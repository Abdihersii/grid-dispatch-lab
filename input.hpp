#pragma once

#include "core.hpp"
#include <istream>

inline bool read_plan(std::istream& input,SimulationPlan& plan,ScenarioInputBudget& budget){
 std::int64_t unit_count,period_count;
 if(!(input>>unit_count>>period_count)||unit_count<0||unit_count>static_cast<std::int64_t>(max_simulation_units)||period_count<0||period_count>static_cast<std::int64_t>(max_simulation_periods))return false;
 // Reserve aggregate work before allocating either vector. A rejected next
 // scenario therefore cannot inflate memory with an over-budget plan.
 budget.reserve_plan(static_cast<std::size_t>(unit_count),static_cast<std::size_t>(period_count));
 plan.units.resize(static_cast<std::size_t>(unit_count));
 for(auto& unit:plan.units)if(!(input>>unit.capacity>>unit.cost))return false;
 auto& storage=plan.storage;
 if(!(input>>storage.capacity>>storage.initial_energy>>storage.charge_limit>>storage.discharge_limit>>storage.charge_efficiency_percent>>storage.discharge_efficiency_percent))return false;
 plan.periods.resize(static_cast<std::size_t>(period_count));
 for(auto& period:plan.periods)if(!(input>>period.demand>>period.renewable_available))return false;
 return true;
}
