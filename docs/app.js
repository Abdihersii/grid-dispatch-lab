'use strict';
const data=window.LAB_DATA;
const el=(tag,cls,text)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(text!==undefined)n.textContent=String(text);return n};
const summary=data.summary;
for(const [label,value,detail] of [['Demand',summary.demand,'energy units'],['Renewable',summary.renewable_used,'used incl. charging'],['Unmet',summary.unmet_demand,'energy units'],['Operating cost',summary.operating_cost,'synthetic cost units']]){
 const card=el('div','metric');card.append(el('small','',label),el('strong','',value),el('span','',detail));document.querySelector('#metrics').append(card);
}
const max=Math.max(...data.periods.map(p=>p.demand),1);
for(const p of data.periods){
 const row=el('div','bar-row');const bar=el('div','bar-track');
 for(const [key,cls] of [['renewable_to_load','renew'],['discharge_output','battery'],['firm_generation','firm'],['unmet_demand','unmet']]){
  const block=el('span',cls);block.style.width=(100*p[key]/max)+'%';block.title=key.replaceAll('_',' ')+': '+p[key];bar.append(block);
 }
 bar.setAttribute('role','img');bar.setAttribute('aria-label','Renewable '+p.renewable_to_load+', storage '+p.discharge_output+', firm '+p.firm_generation+', unmet '+p.unmet_demand);
 row.append(el('span','bar-label','P'+(Number(p.period)+1)),bar,el('span','bar-value',p.demand));document.querySelector('#chart').append(row);
}
for(const s of data.scenarios){
 const card=el('div','scenario');card.append(el('span','',s.scenario.replaceAll('-',' ')),el('strong','',s.operating_cost+' cost'),el('small','','vs baseline: '+(s.delta_operating_cost>0?'+':'')+s.delta_operating_cost),el('small','','unmet: '+s.unmet_demand+' · final storage: '+s.final_stored_energy));document.querySelector('#scenarios').append(card);
}
