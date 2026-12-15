// 元のHTMLの音作りコード(june.js)を、本物のWeb Audio(node-web-audio-api)で動かして、音をファイルに書き出す。
const fs=require('fs'), vm=require('vm'), path=require('path');
const {OfflineAudioContext, AudioWorkletNode}=require('node-web-audio-api');
const NAMES=["lforate","lfodely","dcolfo","vcflfo","dcorng","saw","pulse","pwpwm","pwmrate","sub","sublevl","noislvl","dcoenv","dcoenvd","hpf","vcffreq","vcfreso","vcfenvd","vcfenv","vcfkybd","envt1","envl1","envt2","envl2","envt3","envl3","envt4","vcalevl","vcaenv","chorus","crs"];
(async()=>{
  const [scn,outf,srArg]=process.argv.slice(2); const sr=+(srArg||44100);
  const lines=fs.readFileSync(scn,'utf8').split('\n'); let dur=2; const P={}, evs=[];
  for(const l of lines){ const a=l.trim().split(/\s+/); if(a[0]==='dur') dur=+a[1]; else if(a[0]==='p') P[a[1]]=+a[2];
    else if(a[0]==='on') evs.push({t:+a[1],k:'on',n:+a[2],v:+a[3]}); else if(a[0]==='off') evs.push({t:+a[1],k:'off',n:+a[2]});
    else if(a[0]==='set') evs.push({t:+a[1],k:'set',n:a[2],v:+a[3]}); }
  const js=fs.readFileSync(path.join(__dirname,'..','..','june.js'),'utf8').split('\n');
  const dflt={lforate:40,lfodely:0,dcolfo:0,vcflfo:0,dcorng:1,saw:1,pulse:0,pwpwm:60,pwmrate:0,sub:0,sublevl:0,noislvl:0,dcoenv:0,dcoenvd:0,hpf:1,vcffreq:80,vcfreso:30,vcfenvd:50,vcfenv:0,vcfkybd:8,envt1:10,envl1:127,envt2:50,envl2:80,envt3:40,envl3:60,envt4:50,vcalevl:90,vcaenv:0,chorus:1,crs:30};
  let code=js.slice(52,220).join('\n');                       // 表〜noteOff までを使う（画面の部分は使わない）
  code=code.replace("C=new (window.AudioContext||window.webkitAudioContext)();","C=globalThis.__C;")
           .replace(/const url=URL\.createObjectURL\([^;]*\);/,"const url=globalThis.__wk;")
           .replace("setTimeout(go,1500);","")
           .replace("const comp=C.createDynamicsCompressor();", process.env.NOCOMP?"const comp=C.createGain();":"const comp=C.createDynamicsCompressor();")
           .replace("const e=v.env.offset, cur=e.value;","const e=v.env.offset, cur=__envAt(v,t);")
           .replace("const g=v.amp.gain, c=g.value;","const g=v.amp.gain, c=__gateAt(v,t);")
           .replace("v.fm.forEach(([o])=>o.start()); if(v.nz) v.nz.start(); v.env.start();","v.fm.forEach(([o])=>o.start(t)); if(v.nz) v.nz.start(t); v.env.start(t);")
           .replace("e.setTargetAtTime(S.envl3/127,t+t1+t2,t3/3);","e.setTargetAtTime(S.envl3/127,t+t1+t2,t3/3); v._e={t,t1,t2,L1:S.envl1/127,L2:S.envl2/127,L3:S.envl3/127,tc:t3/3};")
           .replace("v.amp.gain.linearRampToValueAtTime(v.vg.gain.value,t+.003);","v.amp.gain.linearRampToValueAtTime(v.vg.gain.value,t+.003); v._g={t,target:v.vg.gain.value};");
  const wk=path.join(__dirname,'vcf_worklet.js');
  const wsrc=js.slice(57,93).join('\n');                       // vcfCore と vcfProc
  fs.writeFileSync(wk, wsrc.replace(/^function vcfProc\(\)\{/m,'function vcfProc(){')+'\n;('+'vcfProc'+')();\n');
  globalThis.window=globalThis; globalThis.AudioWorkletNode=AudioWorkletNode; globalThis.__wk=wk;
  const C=new OfflineAudioContext(2,Math.round(dur*sr),sr); globalThis.__C=C;
  let now=0; Object.defineProperty(C,'currentTime',{get:()=>now,configurable:true});
  globalThis.__envAt=(v,t)=>{ const e=v._e, x=t-e.t; return x<e.t1? e.L1*x/e.t1 : x<e.t1+e.t2? e.L1+(e.L2-e.L1)*(x-e.t1)/e.t2 : e.L3+(e.L2-e.L3)*Math.exp(-(x-e.t1-e.t2)/e.tc); };
  globalThis.__gateAt=(v,t)=>{ const g=v._g, x=t-g.t; return x<.003? g.target*x/.003 : g.target; };
  const pre=`const S=Object.assign({},${JSON.stringify(dflt)},${JSON.stringify(P)});\n`;
  const post=`\n;globalThis.__api={S,init,noteOn,noteOff,apply,get ready(){return ready;},get WK(){return WK;}};`;
  vm.runInThisContext(pre+code+post);
  const api=globalThis.__api; api.init();
  for(let i=0;i<200&&!api.ready;i++) await new Promise(r=>setTimeout(r,20));
  console.log('ready',api.ready,'worklet',api.WK);
  const run=e=>{ if(e.k==='on') api.noteOn(e.n,e.v); else if(e.k==='off') api.noteOff(e.n); else console.log('set は未対応'); };
  for(const e of evs.slice().sort((x,y)=>x.t-y.t)){ now=e.t/sr; run(e); }
  // t=0 の音は開始前に鳴らす
  const b=await C.startRendering();
  const L=b.getChannelData(0), R=b.getChannelData(1);
  fs.writeFileSync(outf, Buffer.concat([Buffer.from(L.buffer,L.byteOffset,L.byteLength),Buffer.from(R.buffer,R.byteOffset,R.byteLength)]));
  console.log('rendered',L.length);
  process.exit(0);
})();
