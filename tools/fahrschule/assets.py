"""Install intact, hash-pinned local mods. No repackaging or redistribution."""
from pathlib import Path
import hashlib, subprocess, sys, zipfile
base='https://github.com/CuriousMike56/ContentPacks/releases/download/2022.12/ContentPack_'
sky='https://dl.polyhaven.org/file/ph-assets/HDRIs/extra/Tonemapped%20JPG/kloofendal_48d_partly_cloudy_puresky.jpg'
cache=Path(__file__).resolve().parents[3]/'.build'
mods=Path(sys.argv[1])
mods.mkdir(parents=True,exist_ok=True)
def install(folder,name,digest,source):
    out=folder/name
    if out.exists():
        if hashlib.sha256(out.read_bytes()).hexdigest()!=digest:
            sys.exit(f'Unexpected file at {out}, keeping existing copy')
        return
    local=cache/name
    if not local.exists():
        if source.startswith('https://'):
            fetch(source,local)
        else:
            pack=cache/(source+'.zip')
            if not pack.exists():fetch(base+source+'.zip',pack)
            with zipfile.ZipFile(pack) as z:
                if z.getinfo(name).file_size>80000000:raise ValueError(name)
                local.write_bytes(z.read(name))
    data=local.read_bytes()
    if hashlib.sha256(data).hexdigest()!=digest:sys.exit(f'Wrong asset revision: {local}')
    tmp=out.with_suffix('.partial')
    tmp.write_bytes(data)
    tmp.replace(out)
def fetch(url,out):
    tmp=out.with_suffix('.download')
    subprocess.run(['curl','-fL','--retry','2',url,'-o',str(tmp)],check=True)
    tmp.replace(out)
install(mods,'accord23.zip','981db03e7c3265c200c33e7ec54ec0443be404c99fd6c477a3894ba1eb1130e6','LightVehicles')
install(mods,'fall_run_04.zip','4840783faf9a115aaa4770b6ac90031229e816e6ae17ff668f6d209e4d86bca1','Terrains')
install(mods,'castlegreen_04.zip','fe2074e517068a00b3947f1fc9d9a3bf71d95c766468e5952d9bb7b77a63ecd7','Terrains')
install(mods.parent,'Kloofendal.jpg','2bdd7abe32f1d2f7a626e0a6e45bb808313f29bd41d758eacbdba91560e93f04',sky)
install(mods.parent,'Road.jpg','9d58f263b695c268e391aa39ea2f6b30ab9f36d279715cc78593a4d43368039c','https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/clean_asphalt/clean_asphalt_diff_2k.jpg')
if __import__('os').getenv('SCHULE_CITY'):
    scenery=mods.parent/'Scenery'
    scenery.mkdir(exist_ok=True)
    pack=cache/'NeoQ2.0.zip'
    install(scenery,pack.name,'ef3e8638f183a6b9c67e16a04973b35ee5c1706b9b4882387e9b6bbba6cf3943','Terrains')
    with zipfile.ZipFile(scenery/pack.name) as z:
        for i,name in enumerate(['fachadadeedificioestilodepartamentos.jpg','edificiodeoficinasconventanastiponeoclasico.jpg','edificioconpatronrepetitivodelasventanas.jpg','arboles-varios.png']):
            file=scenery/(str(i)+Path(name).suffix)
            if not file.exists():file.write_bytes(z.read(name))
