// World Family Fighters • extension to the Fisterra local simulation.
// Ages count from zero, all intervals in this table include their endpoints.
const WFFPhase = (() => {
  const keys = {left:1,right:2,up:4,down:8,light:16,heavy:32,guard:64,step:128,x:256,y:512,finish:1024};
  const move = (name, windows, recover, range, cost=0, push=.18, drive=0, width=.43) => {
    const start=windows[0][0], last=windows.at(-1)[1];
    return {name,windows,start,active:last-start+1,recover,range,cost,push,drive,width,total:last+1+recover};
  };
  const moves = {
    lJab: move('Jab',[[8,10,9,'high']],12,1.35,0,.09),
    cJab: move('Jab',[[6,7,7,'high']],10,1.30,0,.08),
    lCross: move('Cruz',[[13,16,15,'mid']],19,1.50),
    cCross: move('Cruz',[[10,12,11,'mid']],16,1.43),
    sweep: move('Barrido',[[15,17,13,'low']],22,1.65),
    boot: move('Patada',[[18,20,17,'mid']],26,1.75,0,.36),
    clinch: move('Llave',[[12,13,16,'grab']],27,.97,0,.5),
    doble: move('Doble',[[9,10,7,'mid'],[17,19,10,'mid']],19,1.47,25,.22,.21),
    faro: move('Faro',[[22,26,24,'mid']],28,1.77,40,.53,.42,.55),
    resaca: move('Resaca',[[12,14,15,'mid']],20,1.58,25,.29,.26,.56),
    sincopa: move('Síncopa',[[7,8,6,'high'],[21,23,13,'low']],18,1.56,40,.32,.16),
    prisma: move('Gran Prisma',[[26,30,20,'high']],34,1.79,100,.62,.48),
    ola: move('Ola Final',[[18,20,17,'mid']],30,1.70,100,.46,.39)
  };
  const specials=[['doble','faro','prisma'],['resaca','sincopa','ola']];
  const clamp=(n,min,max)=>Math.max(min,Math.min(n,max));
  function player(id,i) {
    return {id,i,dir:i?-1:1,x:i?1.32:-1.32,z:0,axis:0,hp:100,meter:50,
      act:'idle',age:0,left:0,button:0,buffer:null,move:'',hitMask:0,combo:0,sum:0,
      duck:false,parry:0,cool:0,dz:0,history:[],lastMove:'',lastDamage:0};
  }
  function create(id0=0,id1=1,training=false) {
    const players=[player(id0,0),player(id1,1)];
    if(training) players.forEach(p=>{p.meter=100;p.x=-p.dir*.63});
    return {players,training,wins:[0,0],phase:training?'fight':'ready',round:1,t:0,
      wait:training?0:135,clock:3600,freeze:0,winner:-1,seq:0,events:[],pending:[0,0]};
  }
  function event(g,type,p,y=1.2,damage=0) {
    g.events.push({n:++g.seq,t:g.t,type,x:p.x,z:p.z,i:p.i,y,damage,combo:p.combo});
    if(g.events.length>10)g.events.shift();
  }
  function state(p,act,left=0) {
    Object.assign(p,{act,left,age:0,duck:false,move:'',hitMask:0,parry:0});
  }
  const eligible=(p,q)=>p.meter>=100&&q.hp>0&&q.hp<=20;
  const can=(k,p,q)=>k==='step'||(p.meter>=moves[k].cost&&(moves[k].cost<100||eligible(p,q)));
  function command(p,b,edge){
    const s=specials[p.id],fwd=b&(p.dir===1?2:1);
    if(edge&1024)return s[2];
    if(edge&512)return s[1];
    if(edge&256)return s[0];
    if(edge&128)return 'step';
    if((edge&48)&&(b&48)===48)return 'clinch';
    if(edge&16)return b&8?'sweep':p.id?'cJab':'lJab';
    if(edge&32)return fwd?'boot':p.id?'cCross':'lCross';
  }
  function begin(g,p,k,vertical){
    if(k==='step'){
      state(p,'evade',p.id?20:25);
      p.dz=vertical||(p.z>=0?-1:1);return;
    }
    const m=moves[k];
    state(p,'attack',m.total);p.move=p.lastMove=k;p.axis=p.z;p.duck=k==='sweep';
    p.meter-=m.cost;p.dz=p.z>=0?-1:1;
    event(g,m.cost?'charge':'swish',p);
  }
  function advance(g,p,b) {
    const q=g.players[1-p.i],edge=b&~p.button;
    const dx=Number(!!(b&2))-Number(!!(b&1)),dz=Number(!!(b&8))-Number(!!(b&4));
    if(edge) p.history=[...p.history.slice(-4),b];
    const k=command(p,b,edge);
    p.button=b;
    if(k&&can(k,p,q))p.buffer={key:k,ttl:8};
    if(p.buffer&&--p.buffer.ttl<0)p.buffer=null;
    if(p.cool)p.cool--;
    if(p.parry)p.parry--;
    p.age++;
    if(p.left&&!--p.left)state(p,'idle');
    if(p.act==='attack'){
      const m=moves[p.move];
      if(p.age<=m.start)p.x+=p.dir*m.drive/m.start;
      if(p.move==='resaca') {
        if(p.age<=5)p.z+=p.dz*.148;
        else if(p.age>=11&&p.age<=12)p.z-=p.dz*.370;
      }
      return;
    }
    if(p.act==='evade'){
      if(p.age<=10){p.z+=p.dz*(p.id?.108:.082); p.x-=p.dir*(p.id?.026:.012)}
      return;
    }
    if(p.left)return;
    if(b&64){
      if(p.act!=='block')state(p,'block');
      if((edge&64)&&!p.cool){p.parry=4;p.cool=35}
      p.duck=!!(b&8);return;
    }
    p.parry=0;p.duck=false;
    if(p.buffer){
      const key=p.buffer.key;p.buffer=null;
      if(can(key,p,q)){begin(g,p,key,dz);return}
    }
    const speed=(p.id?.060:.047)/((dx&&dz)?Math.SQRT2:1);
    p.x+=dx*speed*(dx===p.dir?1:.8);p.z+=dz*speed*.89;
    const act=dx||dz?'walk':'idle';if(p.act!==act)state(p,act);
  }
  function bounds([a,b]){
    for(const p of [a,b]){p.x=clamp(p.x,-3.25,3.25);p.z=clamp(p.z,-1.65,1.65)}
    if(b.x-a.x<.88){
      const mid=clamp((a.x+b.x)/2,-2.81,2.81);
      a.x=mid-.44;b.x=mid+.44;
    }
  }
  function windowAt(p){
    return p.act==='attack'?moves[p.move].windows.findIndex(([a,b])=>p.age>=a&&p.age<=b):-1;
  }
  function box(p) {
    const j=windowAt(p);if(j<0||p.hitMask&(1<<j))return;
    const m=moves[p.move],height=m.windows[j][3],w=(m.range-.30)/2;
    return {x:p.x+p.dir*w,z:p.axis,y:{high:1.6,mid:1.14,low:.36,grab:1.25}[height],h:.13,r:m.width,w};
  }
  function contact(p,q){
    const a=box(p);
    if(!a||q.act==='down'||q.act==='ko'||q.act==='evade'&&q.age>=2&&q.age<=10||
       q.act==='attack'&&q.move==='resaca'&&q.age>=2&&q.age<=8)return;
    const m=moves[p.move],j=windowAt(p),[, ,damage,height]=m.windows[j];
    if(Math.abs(p.x-q.x)>m.range+1e-8||Math.abs(p.axis-q.z)>m.width+.24)return;
    if(q.duck&&(height==='high'||height==='grab')||height==='grab'&&q.act==='hurt')return;
    const blocked=height!=='grab'&&['block','guard'].includes(q.act)&&q.duck===(height==='low');
    return {p,q,m,j,damage,height,y:a.y,blocked,parry:blocked&&q.parry>0,
      counter:q.act==='attack'&&q.age<moves[q.move].start};
  }
  function resolve(g,{p,q,m,j,damage,y,blocked,parry,counter}){
    if(blocked){
      p.combo=p.sum=0;
      if(parry){
        state(p,'hurt',24);q.meter=Math.min(100,q.meter+25);event(g,'parry',q,y);
      }else{
        const low=q.duck;state(q,'guard',7);q.duck=low;q.x+=p.dir*.05;event(g,'guard',q,y);
      }
      return;
    }
    const dealt=Math.min(q.hp,damage);
    q.hp-=dealt;q.x+=p.dir*(j<m.windows.length-1?.035:m.push);
    q.meter=Math.min(100,q.meter+dealt+5);p.meter=Math.min(100,p.meter+(m.cost?0:dealt+10));
    p.combo++;p.sum+=dealt;p.lastDamage=dealt;
    const stun=j<m.windows.length-1?9:Math.min(m.recover,17)+(counter?4:0);
    state(q,q.hp?(m.push>=.45?'down':'hurt'):'ko',stun);
    event(g,counter?'counter':m.cost?'burst':'hit',q,y,dealt);
  }
  function tick(g,inputs){
    if(g.phase==='end')return;
    g.t++;
    if(g.phase!=='fight'){
      if(--g.wait>0)return;
      if(g.phase==='ready'){g.phase='fight';return}
      if(g.wins.includes(2)){g.phase='end';return}
      g.players=g.players.map(p=>player(p.id,p.i));g.phase='ready';g.wait=120;
      g.round++;g.clock=3600;g.winner=-1;g.events=[];return;
    }
    if(g.freeze){
      g.freeze--;g.players.forEach(p=>g.pending[p.i]|=inputs[p.i]);return;
    }
    const [a,b]=g.players;
    for(const p of g.players){
      advance(g,p,inputs[p.i]|g.pending[p.i]);g.pending[p.i]=0;
    }
    bounds(g.players);
    for(const p of g.players)if(!['hurt','down','ko'].includes(g.players[1-p.i].act))p.combo=p.sum=0;
    const hits=[contact(a,b),contact(b,a)].filter(Boolean);
    for(const h of hits)h.p.hitMask|=1<<h.j;
    for(const h of hits){
      resolve(g,h);g.freeze=Math.max(g.freeze,h.m.cost===100?7:h.m.cost?5:3);
    }
    bounds(g.players);
    if(g.training){
      for(const p of g.players)if(p.hp===0&&p.left===0){p.hp=100;state(p,'idle')}
      return;
    }
    if(--g.clock>0&&a.hp&&b.hp)return;
    g.winner=a.hp===b.hp?-1:a.hp>b.hp?0:1;
    if(g.winner!==-1)g.wins[g.winner]++;
    g.phase='result';g.wait=145;
    for(const p of g.players)state(p,p.i===g.winner?'win':p.hp?'idle':'ko');
  }
  function cpu(level=1,random=Math.random){
    let timer=0,hold=0;
    return g=>{
      if(g.phase!=='fight'){timer=0;return 0}
      if(timer-->0)return hold;
      timer=[22,14,8][level]+Math.floor(4*random());hold=0;
      const [a,b]=g.players,d=b.x-a.x,z=b.z-a.z;
      if(a.act==='attack'&&d<2&&random()<[.17,.43,.69][level]){
        if(b.id&&b.meter>=25&&random()<.28)return 256;
        if(random()<.18)return 128;
        return hold=64|(moves[a.move].windows[0][3]==='low'?8:0);
      }
      if(Math.abs(z)>.39)return hold=(z>0?4:8)|(d>1.3?1:0);
      if(d>1.32)return hold=1;
      if(eligible(b,a))return 1024;
      if(a.act==='block'&&d<.97)return 48;
      if(random()<[.24,.15,.07][level])return hold=random()<.5?2:64;
      if(b.meter>=25&&random()<.48)return b.meter>=40&&random()<.48?512:256;
      return [16,32,33,24,16,32][Math.floor(random()*6)];
    };
  }
  return {keys,moves,specials,create,eligible,windowAt,box,tick,cpu};
})();
