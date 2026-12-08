from pathlib import Path
import subprocess,tempfile
here=Path(__file__).resolve().parent
kit=here.parents[1]/'X-B02'
native=next((kit/'upstream/reference').glob('reo*/*/recomp/overrides/native_geometry'))
rt=next((kit/'upstream/reference').glob('*Dependency*/PS2Recomp/ps2xRuntime/include'))
with tempfile.TemporaryDirectory() as tmp:
 d=Path(tmp);s=''
 for a,b in [('static','static'),('rigid','rigid'),('multibone','multi')]:
  s+=(native/f'native_{a}_loop.h').read_text().replace('namespace reo_native_'+a,'namespace oracle_'+b)+'\n'
 (d/'oracle.h').write_text(s)
 subprocess.run(['clang++','-O2','-std=c++20','-ffp-contract=off','-msse4.1','-I'+str(here.parent/'src'),'-I'+str(native),'-I'+str(rt),'-I'+tmp,here/'model.cpp','-o',d/'check'],check=True)
 subprocess.run([d/'check'],check=True)
