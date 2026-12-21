// Nano-Banana-3 Charakter-Sprites (Larry #0001, Larry Pink, Chema #0002)
// Bewegungen als Referenz an Tekken 7 orientiert (Guard-Bounce, Step, Windup/Strike/Recovery,
// Sidestep, Block, Hit-Reaktion, KO-Fall) - eigene Umsetzung, keine kopierten Assets.
(function(){
const IMG={larry:"__LARRY__",pink:"__PINK__",chema:"__CHEMA__"};
let pink=false;addEventListener('keydown',e=>{if(e.code==='KeyP')pink=!pink});
const css=document.createElement('style');css.textContent=
'.wff-char{position:absolute;z-index:5;pointer-events:none;transform-origin:50% 100%;filter:drop-shadow(0 18px 14px rgba(0,0,0,.55));will-change:transform,left,bottom}'+
'.wff-shadow{position:absolute;z-index:4;pointer-events:none;height:3.2vh;border-radius:50%;background:radial-gradient(ellipse,rgba(0,0,0,.55),transparent 70%)}';
document.head.appendChild(css);
const els=[0,1].map(i=>{const s=document.createElement('div');s.className='wff-shadow';const im=document.createElement('img');im.className='wff-char';im.alt=i?'Chema #0002':'Larry #0001';document.body.append(s,im);return{s,im}});
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
function frame(now){
 requestAnimationFrame(frame);
 let st;try{st=window.wff&&window.wff()}catch(e){}
 if(!st||!st.game)return;
 const t=now/1000, menu=st.menu;
 st.game.players.forEach((p,i)=>{
  const {s,im}=els[i], chema=p.id===1;
  const src=chema?IMG.chema:(pink?IMG.pink:IMG.larry);
  if(im.dataset.src!==src){im.src=src;im.dataset.src=src}
  const natural=chema?1:-1, flip=p.dir*natural;
  // Tekken-artige Posen aus Spielzustand
  let bob=0,lean=0,lunge=0,rot=0,squash=1,stretch=1,lift=0;
  const age=p.age||0;
  if(p.act==='idle'){bob=Math.abs(Math.sin(t*(chema?3.4:4.2)+i))*1.6;lean=Math.sin(t*2.1+i)*2}
  else if(p.act==='walk'){const stp=Math.sin(t*(chema?9:11));bob=Math.abs(stp)*2.4;lean=stp*4;lunge=stp*.6}
  else if(p.act==='attack'){
    const kick=['boot','sweep','ola'].includes(p.move)||(p.move==='sincopa'&&age>14);
    const wind=clamp(age/8,0,1), strike=clamp((age-7)/5,0,1), rec=clamp((age-16)/14,0,1);
    const power=strike*(1-rec*.85);
    lunge=-2.2*wind*(1-strike)+(kick?3.2:4.6)*power;
    lean=-7*wind*(1-strike)+(kick?13:9)*power;
    rot=(kick?-8:4)*power; stretch=1+.10*power; squash=1-.06*power;
    if(p.move==='ola')lift=power*7;
    if(p.move==='sweep')lift=-power*3;
  }
  else if(p.act==='block'||p.act==='guard'){squash=.9;lean=-4;lunge=-1.2;bob=.4}
  else if(p.act==='evade'){const e=Math.sin(clamp(age/22,0,1)*Math.PI);lunge=-3*e;rot=10*e;lift=e*2}
  else if(p.act==='hurt'){const e=clamp((p.left||10)/16,0,1);lunge=-3.4*e;lean=-11*e;rot=-6*e+Math.sin(t*70)*1.5*e}
  else if(p.act==='down'||p.act==='ko'){const e=clamp(age/16,0,1);rot=-78*e;lift=-e*2;lunge=-3*e}
  else if(p.act==='win'){lift=Math.abs(Math.sin(t*5))*6;lean=Math.sin(t*5)*5}
  if(p.duck){squash*=.84;bob-=.6}
  const depth=1+(p.z||0)*.10;
  const h=(menu?50:56)*depth;
  const x=50+(p.x||0)*11.5+lunge*p.dir;
  const bottom=(menu?16:15)-(p.z||0)*4.5+bob+lift;
  im.style.height=h+'vh';im.style.left=x+'%';im.style.bottom=bottom+'%';
  im.style.transform=`translateX(-50%) scaleX(${flip*stretch}) scaleY(${squash}) rotate(${rot*p.dir}deg) skewX(${-lean*p.dir*.35}deg)`;
  im.style.zIndex=5+Math.round((p.z||0)*2);
  s.style.width=(h*.62)+'vh';s.style.left=x+'%';s.style.bottom=((menu?15:14)-(p.z||0)*4.5)+'%';
  s.style.transform='translateX(-50%)';s.style.opacity=.85-lift*.05;
 });
}
requestAnimationFrame(frame);
})();
