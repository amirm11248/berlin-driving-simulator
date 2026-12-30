"""Install a distinct flat motorway terrain alongside Berlin."""
from pathlib import Path
import sys,zipfile
src=Path(__file__).resolve().parents[2]/'content/simple2-terrain'
dest=Path(sys.argv[1])
dest.mkdir(exist_ok=True,parents=True)
with zipfile.ZipFile(dest/'FahrschuleAutobahn.zip','w') as archive:
    for name in ['simple2_a.terrn2','simple2_a.otc','simple2_a-page-0-0.otc','simple2_groundmodel.cfg','simple2_landuse.cfg']:
        text=(src/name).read_text().replace('simple2','autobahn')
        text=text.replace('Simple Test Terrain Asphalt','Autobahn').replace('c8012a0a-cfbd-4005-8b10-aee9c97a1779','4267c7ad-a865-4b6c-986a-b7c1afae3482')
        text=text.replace('WorldSizeX=1024','WorldSizeX=8192').replace('WorldSizeZ=1024','WorldSizeZ=8192')
        archive.writestr(name.replace('simple2','autobahn'),text)
    archive.writestr('autobahn.tobj','end\n')
    for name in ['simple2-asphalt_diffusespecular.dds','simple2-asphalt_normalheight.dds','simple2_traction.png']:
        archive.write(src/name,name.replace('simple2','autobahn'))
