"""Make the local KNL guide self-contained for offline WebKit reading."""
import base64, mimetypes, re, sys
from pathlib import Path

root = Path(__file__).resolve().parent / 'docs' / 'knl'
def file(src):
    path = (root / src.split('?')[0]).resolve()
    path.relative_to(root.parent)
    return path

def image(m):
    path = file(m[2])
    mime = mimetypes.guess_type(path.name)[0]
    assert mime and mime.startswith('image/')
    return m[1] + '="data:' + mime + ';base64,' + base64.b64encode(path.read_bytes()).decode() + '"'

html = (root / 'index.html').read_text()
html = re.sub(r'<link rel="stylesheet" href="([^"]+)">', lambda m:'<style>'+file(m[1]).read_text()+'</style>',html)
scripts = re.findall(r'<script defer src="([^"]+)"></script>',html)
html = re.sub(r'<script defer src="[^"]+"></script>', '', html)
html = re.sub(r'(src|srcset)="([^"]+)"', image, html)
html = html.replace('</body>', ''.join('<script>'+file(src).read_text()+'</script>' for src in scripts)+'</body>')
assert 'id="plugins"' in html and 'id="find"' in html and 'site-search' in html
Path(sys.argv[1]).write_text(html)
