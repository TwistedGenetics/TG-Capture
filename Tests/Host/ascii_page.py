"""Copies Alloy.html with every non-ASCII character escaped. Only for the Linux test host: JUCE's Linux browser bridge
ignores the page's own charset. The characters shown are the same."""
import re,sys
text=open(sys.argv[1],encoding='utf8').read()
def js(s): return ''.join(c if ord(c)<128 else ''.join('\\u%04x'%u for u in ([ord(c)] if ord(c)<65536 else [0xd800+((ord(c)-65536)>>10),0xdc00+((ord(c)-65536)&1023)])) for c in s)
def css(s): return ''.join(c if ord(c)<128 else '\\%x '%ord(c) for c in s)
def html(s): return ''.join(c if ord(c)<128 else '&#%d;'%ord(c) for c in s)
out=[]
for part in re.split(r'(<script>.*?</script>|<style>.*?</style>)',text,flags=re.S):
    out.append(js(part) if part.startswith('<script>') else css(part) if part.startswith('<style>') else html(part))
open(sys.argv[2],'w').write(''.join(out))
