// Procedural festoon lights behind the fighters and metal inlay around the dance floor.
function barLights(ctx,rect,dot,glow) {
  ctx.save();
  for(const [x0,x1] of [[420,956],[1444,1980]]){
    const y0=382,curve=58;
    ctx.strokeStyle='#15122a';ctx.lineWidth=4;
    ctx.beginPath();ctx.moveTo(x0,y0);ctx.quadraticCurveTo((x0+x1)/2,y0+2*curve,x1,y0);ctx.stroke();
    for(let j=0;j<=13;j++){
      const u=j/13,x=x0+u*(x1-x0),y=y0+4*curve*u*(1-u);
      rect('#191427',x-3,y,6,9);
      glow(j%3?'#ffc06894':'#ff8585aa',x,y+12,27);
      dot('#fff8cb',x,y+11,4);
    }
  }
  for(const x of [967,1433]){
    rect('#ee9d6566',x-2,367,4,311);
    glow('#ff9c6c5a',x,545,115);
  }
  for(let y=454;y<=685;y+=77){
    rect('#ffd4827a',970,y-13,460,2);
    glow('#da688738',1200,y-18,166);
  }
  ctx.restore();
}
function floorLight(ctx,rect,dot,glow){
  ctx.save();
  rect('#100f2950',0,0,2048,1024);
  for(const [x,col] of [[746,'#fa286642'],[1288,'#2fd5e23f']])glow(col,x,519,290);
  for(let j=-5;j<=5;j++){
    const x=1024+j*86,clr=j<0?'#ff8b7648':'#4cdeff47';
    glow(clr,x,320,78);
    for(let y=330;y<648;y+=8)rect(j<0?'#ffb68016':'#62f1ff14',x+Math.sin(y+j)*18,y,(1-(y-330)/320)*55,2);
  }
  ctx.translate(1024,512);
  for(let r of [308,313]){
    ctx.strokeStyle='#ffcd8188';ctx.lineWidth=1.5;ctx.beginPath();ctx.arc(0,0,r,0,2*Math.PI);ctx.stroke();
  }
  for(let i=0;i<36;i++){ctx.rotate(Math.PI/18);dot(i%2?'#fffbdba1':'#ffb65f99',0,311,i%3?2.3:4)}
  ctx.restore();
}
