# reference/june-21-mini.html の <script> の中身を june.js として取り出す（render_ref.js が読む）
import pathlib
s = pathlib.Path(__file__).resolve().parents[2].joinpath('reference/june-21-mini.html').read_text(encoding='utf-8')
a = s.index('<script>') + 8; b = s.index('</script>')
pathlib.Path('june.js').write_text(s[a:b], encoding='utf-8'); print('june.js written')
