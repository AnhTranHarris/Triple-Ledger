"""Contextual isolated native stopping grade. Only actually observed causal
entry context is passed. Fixture is a grader, never a runtime input."""
import argparse,hashlib,json,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('fixture','audit','binary','tape','bank','out'):p.add_argument('--'+k,type=Path,required=True)
p.add_argument('--actual',type=Path)
a=p.parse_args();assert hashlib.sha256(a.fixture.read_bytes()).hexdigest()=='2f723e43f8de9f3a6999004203363cb3efff6d90c32f41eecbbd14862012d1e9'
fx=json.loads(a.fixture.read_text());prior={};context={}
for l in a.audit.read_text().splitlines():
 if l.startswith('ENTRY_PROFIT_PRIOR '):_,d,s,c=l.split();prior[int(d)+1]=(int(s),float(c))
 if l.startswith('ENTRY_STOP_CONTEXT '):_,d,s,expiry,*xs=l.split();assert len(xs)==8;context[int(d)+1]=(int(s),int(expiry),[float(x) for x in xs])
rows={}
if a.actual:
 for x in json.loads(a.actual.read_text())['case_grades']:rows[x['fill_quote']]=x
else:
 for g,xs in fx['groups'].items():
  for x in xs:rows[x['fill_quote']]=dict(x,group=g)
inp=[]
for f,x in rows.items():
 s,v=prior[f];ss,e,c=context[f];assert s==ss
 if a.actual:assert s==x['actual_side']
 else:assert x['group']=='TIE' or s==x['teacher_side']
 inp.append(f'{f} {s} {v:.9g} {e} '+' '.join(f'{u:.9g}' for u in c))
z=subprocess.run([str(a.binary.resolve()),str(a.tape),str(fx['offset']),str(fx['quotes']),str(a.bank)],input='\n'.join(inp)+'\n',text=True,capture_output=True,check=True)
cases=[];rr=[list(map(int,l.split())) for l in z.stdout.splitlines()];assert len(rr)==len(rows)
for f,s,ex,age,cash,req,valid in rr:
 assert 10000<=age<=30000 and valid
 x=rows[f];cases.append(dict(x,isolated_cash_cents=cash,isolated_exit_quote=ex,isolated_age_ms=age,isolated_request_quote=req))
groups={}
for name,s in [('BUY',0),('SELL',1),('TIE',None)]:
 if a.actual:
  c=[x for x in cases if x['teacher_side']==x['actual_side']==s]
  if s is None:continue
  groups[name]=dict(count=len(c),cash_cents=sum(x['isolated_cash_cents'] for x in c),teacher_cents=sum(x['teacher_sell_cents' if s else 'teacher_buy_cents'] for x in c),actual_cents=sum(x['cash_cents'] for x in c))
 else:
  c=[x for x in cases if x['group']==name];groups[name]=dict(count=len(c),cash_cents=sum(x['isolated_cash_cents'] for x in c),teacher_cents=sum(max(x['buy']['peak_cents'],x['sell']['peak_cents']) for x in c))
a.out.write_text(json.dumps(dict(cohorts=groups,cases=cases),indent=2)+'\n');print(groups)
