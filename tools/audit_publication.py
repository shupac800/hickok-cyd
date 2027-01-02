"""Audit every staged byte. Prints filenames and finding categories, never matching content.

Run after git add --all, before committing. This is an allowlist and pattern audit,
not a proof that every possible confidential string is recognizable.
Use --worktree to audit tracked and unignored new files without staging them.
Worktree text is normalized to repository LF according to Git's text attribute.
"""
from pathlib import Path
import subprocess,re,json,hashlib,sys

ROOT=Path(__file__).resolve().parents[1]
def git(*args):return subprocess.check_output(['git','-C',str(ROOT),*args])
worktree='--worktree' in sys.argv
files=sorted(set(git('ls-files',*(['--cached','--others','--exclude-standard'] if worktree else []),'-z').decode().strip('\0').split('\0')))
attributes={}
if worktree:
 fields=git('check-attr','-z','text','--',*files).decode().strip('\0').split('\0')
 attributes=dict(zip(fields[::3],fields[2::3]))
allowed_top={'.gitattributes','.gitignore','.github','README.md','README.html','CONTRIBUTING.md','CONTRIBUTING.html','LICENSE','LICENSES','RELEASE_NOTES.md','RELEASE_NOTES.html','requirements-tools.txt','docs','firmware','hardware','third_party','tools'}
allowed_top.update({'SECURITY.md','SECURITY.html'})
forbidden={'.bin','.elf','.zip','.7z','.log','.map','.kicad_prl','.lck','.pem','.key','.3mf','.step','.stp'}
patterns={
 'private_key':rb'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----',
 'github_token':rb'(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,})',
 'aws_key':rb'AKIA[A-Z0-9]{16}',
 'personal_path':rb'(?i)(?:[A-Z]:[/\\]+Users[/\\]+|/home/[a-z][a-z0-9_-]+/)',
 'private_network_address':rb'(?<![\d.])(?:192\.168\.\d{1,3}\.\d{1,3}|10\.\d{1,3}\.\d{1,3}\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3})(?![\d.])',
 'credential_literal':rb'(?i)(?:password|passphrase|api_key|access_token)\s*[:=]\s*[\x22\x27][A-Za-z0-9+/=_-]{8,}[\x22\x27]',
}
findings=[];inventory=[]
for name in files:
 p=Path(name)
 if p.parts[0] not in allowed_top:findings.append([name,'not allowlisted'])
 if p.suffix.lower() in forbidden or any(s.startswith('build') or s.endswith('-backups') or s=='__pycache__' for s in p.parts):findings.append([name,'forbidden artifact'])
 if 'private-provenance' in name.lower():findings.append([name,'private provenance'])
 data=(ROOT/name).read_bytes() if worktree else git('show',':'+name)
 if worktree and attributes.get(name) in ('set','auto') and b'\0' not in data[:8000]:
  data=data.replace(b'\r\n',b'\n')
 for category,pattern in patterns.items():
  if re.search(pattern,data):findings.append([name,category])
 if p.suffix=='.pdf':
  import fitz
  doc=fitz.open(stream=data,filetype='pdf');extra=json.dumps(doc.metadata).encode()
  for page in doc:extra+=page.get_text().encode()
  for i in range(1,doc.xref_length()):
   extra+=doc.xref_object(i).encode(errors='replace')
   if doc.xref_is_stream(i):extra+=doc.xref_stream(i)
  for category,pattern in patterns.items():
   if re.search(pattern,extra):findings.append([name,'PDF '+category])
  if doc.embfile_count():findings.append([name,'embedded attachment'])
 inventory.append({'path':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
if findings:
 print(json.dumps({'status':'FAIL','findings':findings},indent=2));sys.exit(1)
print(json.dumps({'status':'PASS','source':'worktree' if worktree else 'index','files':len(files),'bytes':sum(x['bytes'] for x in inventory),'findings':0},indent=2))
if '--write-inventory' in sys.argv:
 dest=ROOT/'docs/publication-inventory.json'
 dest.write_text(json.dumps([x for x in inventory if x['path']!='docs/publication-inventory.json'],indent=2)+'\n',encoding='utf-8')
