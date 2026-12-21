let dummyMode=0;
const W=WFFPhase;
Object.assign(E0,{
  local:'Local|Lokal|Local',wifi:'QR|QR|QR',training:'Práctica|Training|Practice',
  pressure:'Presión|Druck|Pressure',speedCounter:'Contra|Konter|Counter',special:'X',dodge:'Paso|Schritt|Step',
  backPad:'Mando listo|Pad bereit|Pad ready',padLost:'Mando desconectado|Pad getrennt|Pad disconnected',
  reset:'Reiniciar|Reset|Reset',fin:'Final|Finale|Finish',
  attackPhase:'Inicio|Start|Startup',activePhase:'Activo|Aktiv|Active',recoverPhase:'Salida|Erholung|Recovery',
  breakPhase:'Pausa de golpe|Trefferpause|Hit stop',free:'Libre|Frei|Free',stand:'Guardia|Block|Guard',
  lowGuard:'Baja|Tief|Low',target:'Final|Finale|Finish',
  idle:'Listo|Bereit|Ready',walk:'Paso|Schritt|Step',evade:'Esquiva|Ausweichen|Evade',down:'Caída|Sturz|Down',
  hurt:'Impacto|Treffer|Hit',block:'Guardia|Block|Guard',ko:'K.O.|K.O.|K.O.',
  tips:'↑ ↓ Modo   ·   ← → Luchador   ·   A Jugar   ·   X Ayuda|↑ ↓ Modus   ·   ← → Kämpfer   ·   A Start   ·   X Hilfe|↑ ↓ Mode   ·   ← → Fighter   ·   A Play   ·   X Help',
  spend:'X usa 25, Y usa 40. RT requiere 100 y un rival con 1–20 de vida. Puede fallar o bloquearse.|X kostet 25, Y kostet 40. RT braucht 100 und 1–20 gegnerische LP. Block und Ausweichen möglich.|X costs 25, Y costs 40. RT needs 100 and an opponent with 1–20 HP. It can miss or be blocked.',
  labHelp:'R reinicia. G cambia la defensa. En el mando usa Select y LT.|R setzt zurück. G wechselt die Abwehr. Am Pad Select und LT verwenden.|R resets. G changes defense. Use Select and LT on a pad.',
  helpPad:'A inicia o continúa. B vuelve al menú en pausa. Y cambia idioma. LT activa el proyector en el menú.|A startet oder setzt fort. B verlässt die Pause zum Menü. Y wechselt die Sprache. LT aktiviert im Menü den Beamer.|A starts or resumes. B exits pause to the menu. Y cycles language. LT toggles projector in the menu.'
});
T0.training='M3 19V5H21V19ZM7 10H11M9 8V12M15 12H15.2M18 9H18.2';
function phaseHelp(){
  const columns=[Bt('light'),Bt('heavy'),Bt('guard'),Bt('dodge'),'I','II',Bt('fin')];
  const rows=[['Pad','A','B','LB','RB','X','Y','RT'],['P1','J','K','L','I','U','O','H'],['P2','F','V','B','N','M',',','.']];
  $e('help','<h2>'+Bt('help')+'</h2><p>'+Bt('how')+'</p>'+
    '<table><tr><th>↔</th>'+columns.map(k=>'<th>'+k+'</th>').join('')+'</tr>'+
    rows.map(row=>'<tr>'+row.map(k=>'<td>'+k+'</td>').join('')+'</tr>').join('')+
    '</table><b>P1 · WASD &nbsp; / &nbsp; P2 · ← ↑ ↓ →</b><p>'+Bt('spend')+'</p>'+
    '<strong>Larry · Doble / Faro / Gran Prisma<br>Chema · Resaca / Síncopa / Ola Final</strong>'+
    '<p>'+Bt('how2')+'</p><p>'+Bt('helpPad')+' '+Bt('labHelp')+'</p>'+de('back'));
}
function controls(){
  if(Pe)return;
  if(An==='training'){
    Fe('.fighttools').insertAdjacentHTML('beforeend',de('dummy','P2 · '+Bt(['free','stand','lowGuard','target'][dummyMode]))+de('reset'));
    ki.insertAdjacentHTML('beforeend','<div id="lab"></div>');
  }
  ki.insertAdjacentHTML('beforeend','<div class="skills"></div>');
  for(const pad of Nu.querySelectorAll('.pad')){
    pad.insertAdjacentHTML('beforeend','<button class="second" data-bit="512">Y</button><button class="finish" data-bit="1024">RT</button>');
  }
}
function trainReset(){
  ce=W.create(...Xn,true);Jl=0;po=0;_r=[0,0];Ql='';gs.reset();
  if(dummyMode===3)ce.players[1].hp=20;
  rc();
}
function inputs(bits){
  return ['←','→','↑','↓','A','B','LB','RB','X','Y','RT'].filter((_,j)=>bits&(1<<j)).join('+')||'–';
}
function describe(p){
  const m=W.moves[p.move];
  if(!m)return Bt(p.act);
  const label=W.windowAt(p)>=0?'activePhase':p.age>m.windows.at(-1)[1]?'recoverPhase':'attackPhase';
  return m.name+' · '+Bt(label)+' '+p.age+'/'+(m.total-1);
}
function displayPhase(){
  if(Pe||Te)return;
  const [a,b]=ce.players;
  const skills=Fe('.skills');
  const html=ce.players.map((p,i)=>{
    const moves=W.specials[p.id].map(k=>W.moves[k]);
    const q=ce.players[1-i];
    return '<div><b>'+p.hp+' HP</b> · <em>'+p.meter+'</em> &nbsp; '+
      (W.eligible(p,q)?'<strong>RT · '+moves[2].name+'</strong>':
      moves.slice(0,2).map((m,n)=>'<span class="'+(p.meter>=m.cost?'available':'')+'">'+(n?'Y':'X')+' '+m.name+'</span>').join(' &nbsp; '))+'</div>';
  }).join('');
  if(skills&&skills.dataset.val!==html){skills.innerHTML=html;skills.dataset.val=html}
  Nu.querySelectorAll('.pad').forEach((pad,i)=>{
    const p=ce.players[i],q=ce.players[1-i];
    pad.querySelector('.special').classList.toggle('full',p.meter>=25);
    pad.querySelector('.second').classList.toggle('full',p.meter>=40);
    pad.querySelector('.finish').classList.toggle('full',W.eligible(p,q));
  });
  const lab=Fe('#lab');
  if(!lab)return;
  Fe('#clock').textContent='∞';Fe('#round').textContent=Bt('training');Fe('.msg').textContent='';
  const msg=ce.players.map(p=>'<div><b>P'+(p.i+1)+' · '+describe(p)+'</b><br>'+p.history.map(inputs).join(' › ')+' &nbsp; −'+p.lastDamage+' HP</div>');
  const line=msg[0]+'<div>Δ '+(b.x-a.x).toFixed(2)+' / '+Math.abs(b.z-a.z).toFixed(2)+'<br>'+Bt('breakPhase')+' '+ce.freeze+'</div>'+msg[1];
  if(lab.dataset.val!==line){lab.innerHTML=line;lab.dataset.val=line}
}
function playTick(buttons){
  if(An==='solo')buttons[1]=ac(ce);
  else if(An==='training'&&dummyMode)buttons[1]=[0,64,72,0][dummyMode];
  W.tick(ce,buttons);
  for(const p of ce.players)p.ready=ce.phase==='ready'?ce.wait:0;
}
