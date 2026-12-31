"""Render every project Markdown document as a synchronized standalone HTML companion."""
from pathlib import Path
import html,re
import markdown

ROOT=Path(__file__).resolve().parents[1]
CSS='''
:root{--ink:#202428;--muted:#5d6872;--line:#d7dde2;--accent:#8c331f;--accent2:#153f58;--paper:#fff;--wash:#f4f6f7}
*{box-sizing:border-box}html{scroll-behavior:smooth}body{margin:0;background:#e9ecef;color:var(--ink);font:17px/1.6 Georgia,"Times New Roman",serif}
.page{max-width:1260px;margin:auto;padding:28px;display:grid;grid-template-columns:minmax(220px,280px) minmax(0,900px);gap:28px;align-items:start}
nav{position:sticky;top:28px;max-height:calc(100vh - 56px);overflow:auto;background:#fff;border:1px solid var(--line);border-radius:10px;padding:18px;font:14px/1.4 "Segoe UI",sans-serif}
nav ul{list-style:none;padding-left:0}nav li{margin:8px 0}nav ul ul{padding-left:14px}nav a{text-decoration:none;color:var(--accent2)}
main{background:white;border:1px solid var(--line);border-radius:10px;padding:52px 62px 70px;box-shadow:0 8px 30px #16232c17;min-width:0}
h1,h2,h3{font-family:"Segoe UI",system-ui,sans-serif;color:var(--accent2);line-height:1.2}h1{font-size:2.35rem;border-bottom:4px solid var(--accent);padding-bottom:.4em;letter-spacing:-.02em}
h2{font-size:1.5rem;border-bottom:1px solid var(--line);margin-top:2em;padding-bottom:.28em}h3{font-size:1.1rem}a{color:#1f5f99;text-underline-offset:2px}a:hover{color:var(--accent)}
table{width:100%;border-collapse:collapse;font:15px/1.45 "Segoe UI",sans-serif;margin:1em 0}th,td{border:1px solid var(--line);padding:9px 11px;vertical-align:top;text-align:left}th{background:#e3ebf0}tr:nth-child(even){background:#f8fafb}.table-wrap{overflow:auto}
code{font: .88em "Cascadia Mono",Consolas,monospace;background:#eceff1;padding:.08em .25em;border-radius:3px}pre{background:#17242c;color:#e6edf1;padding:16px;border-radius:6px;overflow:auto;line-height:1.4}pre code{background:none;color:inherit;padding:0}
img{display:block;max-width:100%;height:auto}li{margin:.35em 0}.math-display{margin:1.25em 0;overflow:auto;text-align:center;color:#173d53}
@media(max-width:900px){.page{display:block;padding:0}nav{position:static;max-height:none;border-radius:0}main{border:0;border-radius:0;padding:28px 20px;box-shadow:none}h1{font-size:1.8rem}}
@media print{body{background:white;font-size:11pt}.page{display:block;padding:0}nav{display:none}main{padding:0;border:0;box-shadow:none}h1,h2,h3{break-after:avoid}tr,pre{break-inside:avoid}}
'''
MATH='''<script>window.MathJax={tex:{inlineMath:{'[+]':[['$','$']]},processEscapes:true},chtml:{scale:1.02},options:{skipHtmlTags:['script','noscript','style','textarea','pre','code']}};</script>
<script defer src="https://cdn.jsdelivr.net/npm/mathjax@4/tex-chtml.js"></script>'''
def render(p):
 text=p.read_text(encoding='utf-8');title=re.search(r'^# (.+)$',text,re.M)[1]
 if re.search(r'Ã|Â|â€|ï¿½|\ufffd|[\x00-\x08\x0b\x0c\x0e-\x1f]',text):
  raise ValueError('Invalid encoding artifact or control character in '+str(p.relative_to(ROOT)))
 math=[]
 def stash(m):
  token='MATHPLACEHOLDER'+str(len(math))+'END';raw=m[0]
  math.append('<div class="math-display">'+html.escape(raw)+'</div>' if raw.startswith('$$') else '<span>'+html.escape(raw)+'</span>')
  return token
 text=re.sub(r'\$\$[\s\S]*?\$\$|\$[^$\n]+\$',stash,text)
 md=markdown.Markdown(extensions=['tables','fenced_code','toc'],extension_configs={'toc':{'toc_depth':'2-3'}})
 body=md.convert(text)
 for i,v in enumerate(math):body=body.replace('MATHPLACEHOLDER'+str(i)+'END',v)
 body=re.sub(r'<p>(<div class="math-display">[\s\S]*?</div>)</p>',r'\1',body)
 body=body.replace('<table>','<div class="table-wrap"><table>').replace('</table>','</table></div>')
 body=re.sub(r'href="([^"#]+)\.md(#[^"]*)?"',lambda m:'href="'+m[1]+'.html'+(m[2] or '')+'"',body)
 output='<!doctype html>\n<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>'+html.escape(title)+'</title><style>'+CSS+'</style>'+(MATH if math else '')+'</head><body><div class="page"><nav aria-label="Contents"><strong>Contents</strong>'+md.toc+'</nav><main>'+body+'</main></div></body></html>\n'
 p.with_suffix('.html').write_text(output,encoding='utf-8')
 assert output.count('<h2')==len(re.findall(r'^## ',p.read_text(encoding='utf-8'),re.M))
 return p.with_suffix('.html').relative_to(ROOT).as_posix()
if __name__=='__main__':
 for p in sorted(ROOT.rglob('*.md')):
  if any(s.startswith('build') or s=='.git' for s in p.relative_to(ROOT).parts):continue
  print(render(p))
