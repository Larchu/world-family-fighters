// Uses the original WebGL skeleton's local coordinates, segment lengths and IK helpers.
// l = pelvis, c = helmet, v = limbs, d = scarf strips, g = joint solver, y = align.
function phasePose(p,time,result,menu,reduced){
  const chema=p.id===1,act=p.act,key=p.move,age=p.age;
  const walk=act==='walk',win=act==='win',guard=act==='guard'||act==='block';
  const hurt=act==='hurt'?mr(p.left/14):0;
  const fall=act==='ko'?Gl(mr(result/28)):act==='down'?mr(Math.min(age,p.left)/7):0;
  const m=act==='attack'?WFFPhase.moves[key]:null;
  const breathe=reduced?0:Math.sin(time*(chema?5.4:3.1)+p.i);
  const step=walk?Math.sin(time*(chema?16:11)):0;
  const evade=act==='evade'?Math.sin(age/(chema?20:25)*Math.PI):0;
  const slip=key==='resaca'?Math.sin(mr(age/12)*Math.PI):0;
  const lift=win?Gl(mr(result/32)):0;
  const prep=!menu&&p.ready?Math.sin(Math.PI*mr((135-p.ready)/110)):0;
  let wind=0,strike=0,part=0;
  if(m){
    for(let n=0;n<m.windows.length;n++){
      const [a,b]=m.windows[n],start=n?m.windows[n-1][1]+1:0;
      const lead=(age-start)/(a-start);
      if(lead<0)break;
      const ease=m.windows[n+1]?4:Math.max(5,m.recover*.76);
      const power=Gl(mr((lead-.42)/.58))*Gl(mr(1-(age-b)/ease));
      if(power>=strike){part=n;strike=power}
      wind=Math.max(wind,Math.sin(mr(lead)*Math.PI));
    }
  }
  const kick=['sweep','boot','ola'].includes(key)||key==='sincopa'&&part===1;
  const hook=key==='faro'||key==='prisma',jump=key==='ola'?.22*strike:0;
  const z=(chema?-.08:-.16)+wind*.22+strike*(kick?.39:hook?-.30:-.18)
     +hurt*(chema?.63:.37)-.32*evade-.4*slip+1.39*fall;
  const bob=walk?Math.abs(step)*(chema?.068:.035):breathe*(chema?.035:.018);
  l.position.set(.13*strike-.115*wind-(chema?.23:.12)*hurt-.23*fall,
    (chema?.923:.852)+bob-(p.duck?.28:0)-.16*evade-.18*slip-.115*wind+jump-.52*fall,0);
  l.rotation.set((p.dz||1)*(.35*evade+.25*slip)+hurt*(chema?.19:.06),
    (chema?-.41:-.18)+(hook?.69:.20)*wind-(hook?1.01:.45)*strike+(chema?.34:0)*hurt+step*.09,z,'ZYX');
  c.rotation.set(0,menu?-.39:chema?.30:.12,-.55*z+.18*lift);
  d.forEach((cloth,j)=>{
    cloth.rotation.z=(chema?.15:.85)+breathe*.105+j*(chema?.42:.27)-strike*.48-(walk?.39:0);
    cloth.rotation.y=j?.26:-.26;
    cloth.scale.x=chema?1.53:.66;
  });
  l.updateMatrix();
  for(const {s:side,arm,cuff,fist,thigh,shin,shoe} of v){
    const lead=side===1;
    const hand=key==='clinch'||(key==='doble'?lead===(part===0):
      lead===['lJab','cJab','sincopa','resaca'].includes(key));
    const punch=!kick&&hand?strike:0,foot=kick&&!lead?strike:0;
    const shoulder=Ye(.02,.494,.348*side*h).applyMatrix4(l.matrix);
    let goal=Ye(lead?(chema?.68:.53):.32,lead?(chema?.44:.56):.64,side*(chema?.25:.35)).applyMatrix4(l.matrix);
    if(guard)goal=Ye(.45,.78,side*.17).applyMatrix4(l.matrix);
    if(menu)goal=Ye(lead?.47:.36,lead?(chema?.18:.32):.55,side*.46).applyMatrix4(l.matrix);
    if(prepare(lead)) {
      goal.lerp(Ye(chema?.42:.57,chema?.87:.50,side*(chema?.13:.10)).applyMatrix4(l.matrix),prep);
    }
    if(win)goal.lerp(Ye(chema?lead?.40:.22:.03,chema?lead?.93:.14:1.16,side*.46).applyMatrix4(l.matrix),lift);
    goal.y-=step*side*.084;
    goal.x-=wind*(hand?.21:.07);goal.z+=wind*side*(hook?.32:.08);
    if(punch){
      const high=m.windows[part][3]==='high';
      goal.lerp(Ye(Math.min(1.38,m.range-.23),high?1.63:1.21,side*(hook?-.12:.12)),punch);
    }
    if(kick)goal.x-=.31*strike;
    const elbow=g(shoulder,goal,Ye(-.42,-1,side*.65),.399);
    y(arm,shoulder,elbow,.393);y(cuff,elbow,goal,.35);
    fist.position.copy(goal);fist.rotation.z=.18+punch*.55+lift*.86;
    const hip=Ye(lead?.105:-.105,0,-side*.169).applyMatrix4(l.matrix);
    const target=Ye(side*((chema?.375:.40)-step*(chema?.31:.21)),.13+Math.max(0,step*side)*.17+jump,-side*(chema?.184:.266));
    if(foot)target.lerp(Ye(key==='ola'?1.41:1.31,key==='sweep'||key==='sincopa'?.32:key==='ola'?1.38:1.13,-.055),foot);
    target.x+=fall*.38;
    const knee=g(hip,target,Ye(1,.5,-side*.16),.45);
    y(thigh,hip,knee,.468);y(shin,knee,target,.437);
    shoe.position.copy(target);shoe.rotation.set(0,-side*.26,.8*foot+.7*fall);
  }
  function prepare(lead){return prep>0&&(!chema||lead)}
}
