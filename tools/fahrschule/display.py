"""Apply the school profile's window size before Ogre opens its renderer."""
from pathlib import Path
import sys,re,os
cfg=Path(sys.argv[1])
settings=cfg.parent/'drive-v2.txt'
fields=settings.read_text().split() if settings.is_file() else []
index=int(fields[15]) if len(fields)>15 and fields[15] in ('0','1','2','3') else 1
if os.getenv('SCHULE_TEST') and not os.getenv('SCHULE_PREF_TEST'):
    index=1
size=['1024 x 640','1280 x 800','1440 x 900','1680 x 1050'][index]
path=cfg/'ogre.cfg'
text=path.read_text()
text=re.sub(r'(?m)^Video Mode=.*','Video Mode='+size,text)
text=re.sub(r'(?m)^FSAA=.*','FSAA='+('2' if index<2 else '4'),text)
path.write_text(text)
