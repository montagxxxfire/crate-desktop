# Puts the browser build into the one file Crate loads, lowlife-engine.json: pack-web.py <that file>. Its table and font stay as they are
import subprocess,json,gzip,base64,os,sys
H=os.path.dirname(os.path.abspath(__file__));subprocess.run(['sh',H+'/build-web.sh'],check=True,stdout=subprocess.DEVNULL)
b=lambda f:base64.b64encode(gzip.compress(open(H+'/Web/out/'+f+'.wasm','rb').read(),9,mtime=0)).decode()
d=json.load(open(sys.argv[1]));d.update(wasm=b('engine'),ui=b('ui'),match=b('match'));json.dump(d,open(sys.argv[1],'w'),ensure_ascii=False,separators=(',',':'));print(os.path.getsize(sys.argv[1]))
