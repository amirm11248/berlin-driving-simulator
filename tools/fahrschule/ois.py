"""Generate a private OIS recipe from the exact upstream source. No cache edits."""
from pathlib import Path
import shutil, subprocess, os
ref='ois/1.4.1@rigsofrods/custom#4248983cc9bc394b5aae10416dde5b45'
def cache(*args):
    return Path(subprocess.check_output(['conan','cache','path',ref,*args],text=True).strip())
dest=Path(os.environ['CONAN_HOME'])/'school-ois'
if not dest.exists():
    subprocess.run(['conan','download',ref,'-r','rigs-of-rods-deps','--only-recipe'],check=True)
    shutil.copytree(cache('--folder=export_source'),dest)
    shutil.copy(cache()/'conanfile.py',dest)
src=dest/'src/mac/MacHIDManager.cpp'
s=src.read_text()
if 'FAHRSCHULE' not in s:
    s=s.replace('HidInfo* info = new HidInfo();','''// Altered for Fahrschule. Leave the direct wheel to the IOHID callback.
    auto number = [&](const char* key) {
        int value = 0;
        auto ref = getDictionaryItemAsRef<CFNumberRef>(propertyMap, key);
        if (ref) CFNumberGetValue(ref, kCFNumberIntType, &value);
        return value;
    };
    int product = number(kIOHIDProductIDKey);
    if (getenv("FAHRSCHULE") && number(kIOHIDVendorIDKey)==0x046d &&
        (product==0xc262 || product==0xc261)) return nullptr;
    char utf8[1024];
    HidInfo* info = new HidInfo();''').replace('CFStringGetCStringPtr(str, CFStringGetSystemEncoding())','(CFStringGetCString(str,utf8,sizeof utf8,kCFStringEncodingUTF8) ? utf8 : "Unknown")')
    assert s.count('CFStringGetCString(str,utf8')==2
    src.write_text(s)
subprocess.run(['conan','export',dest,'--user=rigsofrods','--channel=custom'],check=True)
