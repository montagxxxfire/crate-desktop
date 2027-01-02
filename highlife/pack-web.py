# Puts the browser build into the one file Crate loads: highlife-engine.json
import subprocess,json,gzip,base64,os,sys
H=os.path.dirname(os.path.abspath(__file__));os.chdir(H);subprocess.run(['sh','build-web.sh'],check=True,stdout=subprocess.DEVNULL);subprocess.run(['c++','-std=c++17','-o','Web/out/pack','Web/pack.cpp'],check=True)
b=lambda f:base64.b64encode(gzip.compress(open(f,'rb').read(),9,mtime=0)).decode()
json.dump({'wasm':b('Web/out/engine.wasm'),'ui':b('Web/out/ui.wasm'),'match':b('Web/out/match.wasm'),'table':json.loads(subprocess.check_output(['Web/out/pack'])),'font':json.load(open(sys.argv[2]))['font']},open(sys.argv[1],'w'),ensure_ascii=False,separators=(',',':'));print(os.path.getsize(sys.argv[1]))
