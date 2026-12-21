// Keep seats stable, even if navigator.getGamepads() has holes.
function seatReader(action){
  const seats=[null,null], lost=new Set();
  function read(){
    const pads=Array.from(navigator.getGamepads?.()||[]).filter(p=>p&&p.connected!==false);
    const present=new Set();
    for(let i=0;i<2;i++){
      const seat=seats[i];
      if(!seat)continue;
      const current=pads.find(p=>p.index===seat.index&&p.id===seat.id);
      if(current){present.add(current);continue}
      lost.add(i);seats[i]=null;
      if(!Te&&!Pe&&(An==='local'||i===0)&&ce.phase!=='end'){
        if(!Me)sc();
        vo('P'+(i+1)+' · '+Bt('padLost'));
      }
    }
    for(const pad of pads){
      if(present.has(pad))continue;
      const free=seats.findIndex(s=>!s);if(free<0)break;
      const i=lost.size?lost.values().next().value:free;
      const restored=lost.delete(i);
      seats[i]={id:pad.id,index:pad.index,previous:restored?-1:0};
      if(restored)vo('P'+(i+1)+' · '+Bt('backPad'));
    }
    const label=Fe('#seats');
    const status=seats.map((s,i)=>'P'+(i+1)+' '+(s?'●':lost.has(i)?'!':'○')).join('   ');
    if(label&&label.textContent!==status)label.textContent=status;
    return seats.map((seat,i)=>{
      if(!seat)return 0;
      const pad=pads.find(p=>p.index===seat.index),[x=0,y=0]=pad.axes;
      let bits=(x<-.45?1:x>.45?2:0)|(y<-.45?4:y>.45?8:0);
      [14,15,12,13,0,1,4,5,2,3,7,9,8,6].forEach((b,j)=>{if(pad.buttons[b]?.pressed)bits|=1<<j});
      const edge=bits&~seat.previous;seat.previous=bits;
      if(edge)Zl(Yt);
      if(Me){
        if(edge&32){if(Me==='pause'||Me==='end')En('home');else if(['opts','help','lobby'].includes(Me))En('back')}
        else if(edge&2048)action('Start',i);
        else if(edge&16)action('Accept',i);
        return 0;
      }
      if(Te){
        if(edge&12){An=Fu[(Fu.indexOf(An)+(edge&4?-1:1)+Fu.length)%Fu.length];xr()}
        else if(edge&3)action(edge&1?'Left':'Right',i);
        else if(edge&(16|2048))action('Accept',i);
        else if(edge&256)En('help');
        else if(edge&512)En('lang');
        else if(edge&8192)En('tv');
        return 0;
      }
      if(edge&2048)action('Start',i);
      if(edge&4096&&An==='training')En('reset');
      if(edge&8192&&An==='training')En('dummy');
      return bits&(Pe?511:2047);
    });
  }
  return read;
}
