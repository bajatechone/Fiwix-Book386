import subprocess,re,json,sys,tempfile
from pathlib import Path
base=Path(__file__).resolve().parent;elf=base/'x87-capture'; out=Path(sys.argv[1]); sy={}
for l in subprocess.check_output(['nm','-n',str(elf)],text=True).splitlines():
 t=l.split();
 if len(t)==3:sy[t[2]]=int(t[0],16)
with tempfile.TemporaryDirectory() as t:
 text=Path(t)/'text';data=Path(t)/'data';subprocess.run(['objcopy','--dump-section',f'.text={text}','--dump-section',f'.data={data}',str(elf)],check=True)
 tb=text.read_bytes();db=data.read_bytes();
# data start = __data_start if defined, otherwise record - 4 (first/last words)
ds=sy['first_case'];ts=sy['_start'];rec=sy['record']-ds;payload=sy['payload']-ds
cs=json.loads((base/'manifest.json').read_text())['cases'];lines=[f'#define CAP_REC {rec}',f'#define CAP_PAYLOAD {payload}',f'#define CAP_DATA_VMA {ds}U','static const unsigned char cap_data[]={'+','.join(map(str,db))+'};','struct cap_case {unsigned short n;unsigned char p[128];};','static const struct cap_case cap_cases[]={']
for c in cs:
 i=c['id'];b=tb[sy[f'body_{i}']-ts:sy[f'end_{i}']-ts];assert len(b)<=128
 lines.append('{%d,{%s}},'%(len(b),','.join(map(str,b))))
lines.append('};');out.write_text('\n'.join(lines)+'\n')
