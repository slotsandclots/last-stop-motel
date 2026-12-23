// node shoot.js outdir w h frame... | from-to
const {chromium}=require('playwright'),fs=require('fs'),http=require('http'),path=require('path');
(async()=>{const [,,out,w,h,...fs_]=process.argv;fs.mkdirSync(out,{recursive:true});
const sv=http.createServer((q,s)=>{const p='/tmp/op'+q.url.split('?')[0];fs.readFile(p,(e,d)=>{s.writeHead(e?404:200,{'content-type':p.endsWith('.js')?'text/javascript':'text/html'});s.end(d)})}).listen(0);
const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']});const p=await b.newPage();p.on('console',m=>console.log(m.text().slice(0,200)));p.on('pageerror',e=>console.log('ERR',e.message));
await p.goto(`http://localhost:${sv.address().port}/page.html?w=${w}&h=${h}`);await p.waitForFunction('window.ready',null,{timeout:90000});
let fr=[];for(const a of fs_){if(a.includes('-')){const[x,y]=a.split('-').map(Number);for(let i=x;i<=y;i++)fr.push(i)}else fr.push(+a)}
const t=Date.now();for(const f of fr){const u=await p.evaluate(f=>shot(f),f);fs.writeFileSync(path.join(out,String(f).padStart(5,'0')+'.jpg'),Buffer.from(u.split(',')[1],'base64'))}
console.log(fr.length,'frames',(Date.now()-t)/fr.length,'ms each');await b.close();sv.close()})()
