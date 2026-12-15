from pathlib import Path
import csv, io, json, subprocess
root=Path(__file__).resolve().parents[1]
def run(mode, fixture):
    output=subprocess.check_output([str(root/'build/demo'),mode], input=(root/fixture).read_text(),text=True)
    return list(csv.DictReader(io.StringIO(output)))
def numbers(row, labels):
    return {k:(v if k in labels else int(v)) for k,v in row.items()}
series=[numbers(r,{'period'}) for r in run('--simulate','sample-visual-series.txt')]
scenarios=[numbers(r,{'scenario','baseline'}) for r in run('--compare','sample-visual-scenarios.txt')]
assert series[-1]['period']=='summary'
assert len(series)==13 and len(scenarios)==3
assert all(r['renewable_to_load']+r['discharge_output']+r['firm_generation']+r['unmet_demand']==r['demand'] for r in series[:-1])
data={'periods':series[:-1],'summary':series[-1],'scenarios':scenarios}
(root/'docs/data.js').write_text('window.LAB_DATA = '+json.dumps(data,indent=2)+';\n')
print('Exported 12 actual C++ dispatch periods and 3 scenarios')
