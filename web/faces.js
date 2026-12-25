import {actors} from './actors.js'

const labels=['Ort im Dashboard setzen','Heim-WLAN verbinden','Uhr synchronisieren','Aktualisiere …','','Ort nicht gefunden','Abruf fehlgeschlagen','Zu wenig Speicher']
const pad=n=>String(n).padStart(2,'0')
const ink='#101821', gold='#ffd76f'
const colors=['#191d49','#aae5a4','#ffe3c6','#a5a2a5']
const rgb=c=>[Math.round((c>>11)*255/31),Math.round(((c>>5)&63)*255/63),Math.round((c&31)*255/31)]
const blueRow=y=>y<13||y>=76?colors[3]:y===13?'#00cbff':
  'rgb('+rgb((28-Math.floor((y-14)*6/62))*32+31-Math.floor((y-14)*6/62)).join(',')+')'
let signs,signsUnavailable=false
export async function loadSigns() {
  try {
    const response=await fetch('/signs.bin',{signal:AbortSignal.timeout(12000)})
    if(!response.ok) throw Error('Figuren fehlen')
    const data=new DataView(await response.arrayBuffer())
    const tiles=Array.from({length:14},(_,id)=>{
      const start=data.getUint32(4*id,true)
      const palettes=[0,1].map(i=>Array.from({length:64},(_,k)=>rgb(data.getUint16(start+2+128*i+2*k,true))))
      const lines=Array.from({length:112},(_,y)=>{
        const idx=start+258+y*3, run=start+data.getUint16(idx,true)
        const left=data.getUint8(idx+2), size=data.getUint8(run)
        const row=new Uint8Array(48)
        row.set(new Uint8Array(data.buffer,run+1,size),left)
        return row
      })
      return {cx:data.getUint8(start),cy:data.getUint8(start+1),palettes,lines}
    })
    signs=tiles
  } catch(error) {
    signsUnavailable=true
    throw error
  }
}

// Same 48 x 112 coordinates and animation timing as src/pixel_styles.h.
function figure(g,digit,d,blue,left,top,width,height,ms){
  const sprite=signs[blue?[0,10,2,3,11,5,6,12,13,9][d]:d]
  const {cx,cy,lines}=sprite,palette=sprite.palettes[+blue]
  const tick=Math.floor(ms/100)+7*d, blink=tick%(22+d)<2, lift=tick%31>=15&&tick%31<26, twitch=tick%17<5
  const image=g.getImageData(left,top,width,height)
  for(let row=0,p=0;row<height;row++){
    const sy=Math.floor((row*112+56)/height)
    for(let col=0;col<width;col++,p+=4){
      let x=Math.floor((col*48+24)/width),y=sy+(lift&&sy<38&&sy<cy-14?1:0)
      if(twitch&&(d===1||d===6)&&x<12&&y>=64&&y<96)y+=Math.floor((12-x)/3)
      if(twitch&&d===7&&y>=10&&y<23)x--
      const dx=x-cx,dy=y-cy, index=lines[y][x]
      let color
      if(Math.abs(dx)<=9&&Math.abs(dy)<=10) {
        const black=digit?
          Math.abs(dx)<=7&&dy>=-9&&dy<9&&digit[Math.floor((dy+9)*7/18)][Math.floor((dx+7)/3)]==='1':
          Math.abs(dx)<=5&&Math.abs(dy)<=1
        color=black?[0,0,0]:[255,255,255]
      } else if(index)color=blink&&index>=64?rgb(index>=128?0x3929:0xff1a):palette[index&63]
      if(color)image.data.set(color,p)
    }
  }
  g.putImageData(image,left,top)
}
function weatherText(code,day) {
  if(code===0) return day?'Sonnig':'Klar'
  if(code<4) return ['','Fast klar','Wolkig','Bedeckt'][code]
  if(code===45||code===48) return 'Nebel'
  if(code>=51&&code<=57) return 'Nieselregen'
  if(code>=61&&code<=67) return 'Regen'
  if(code>=71&&code<=77||code===85||code===86) return 'Schnee'
  if(code>=95) return 'Gewitter'
  return code>=80&&code<=82?'Schauer':'Wechselhaft'
}
const clocks=['Europe/Berlin','UTC'].map(timeZone=>new Intl.DateTimeFormat('de-DE',{timeZone,day:'2-digit',month:'2-digit',hour:'2-digit',hourCycle:'h23',minute:'2-digit',second:'2-digit'}))
export function paint(canvas,s,epoch,ms=performance.now()) {
  const w=s.rotation%2?240:320,h=560-w,x=w/2,y=h/2
  if(canvas.width!==w||canvas.height!==h) {canvas.width=w; canvas.height=h}
  const g=canvas.getContext('2d',{willReadFrequently:true})
  const rect=(c,x,y,w,h)=>{g.fillStyle=c;g.fillRect(Math.floor(x),Math.floor(y),w,h)}
  const circle=(c,x,y,r)=>{g.fillStyle=c;g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.fill()}
  const bg=colors[s.style],fg=s.style===0?'#fff':ink
  function text(str,px,cy,cx=x) {
    g.font='600 '+px+'px Studio, sans-serif'
    g.fillStyle=fg;g.textAlign='center';g.textBaseline='middle'
    g.fillText(str,cx,cy,w-16)
  }
  function board(l,t,width,height){
    rect(ink,l+2,t+3,width,height);rect(ink,l,t,width,height);rect('#fff',l+2,t+2,width-4,height-4)
  }
  function star(l,t,c){
    rect(c,l-1,t-5,3,11);rect(c,l-5,t-1,11,3);rect(c,l-3,t-3,7,7)
  }
  function number(d,l,t,scale){
    actors.digits[d].forEach((row,i)=>[...row].forEach((v,j)=>{
      if(v==='1')rect(ink,l+j*scale,t+i*scale,scale,scale)
    }))
  }
  const parts=t=>Object.fromEntries(clocks[+s.utc].formatToParts(new Date(t*1000)).map(p=>[p.type,p.value]))
  rect(bg,0,0,w,h)
  if(s.mode===3) {
    if(!signs){text(signsUnavailable?'Vorschau lädt erneut …':'Lade Figuren …',14,y);return}
    const when=parts(epoch)
    const hr=s.twelve?pad(Number(when.hour)%12||12):when.hour
    const digits=epoch?hr+when.minute:'----'
    const width=w===320?72:54,height=width*112/48,gap=w===320?16:12
    const top=(h-height)/2,left=(w-width*4-gap)/2
    if(s.style===3){
      for(let j=0;j<height;j++)rect(blueRow(Math.floor((j*112+56)/height)),0,top+j,w,1)
    }else if(s.style===0){
      for(let i=0;i<34;i++){
        const a=(37*i+11)%w,b=(i*i*11+19*i+7)%(top-4)
        rect('#9476ed',a,b,2,2)
        if(i%9===1)star(a,b,gold)
      }
      for(let i=0;i<w;i+=12){
        const n=(i/12*13+3)%(top-12)
        rect('#393c71',i,h-10-n,12,10+n)
        if(n>7)rect('#ff9999',i+4,h-5-n,3,4)
        rect('#292981',i,h-5-n%11,12,16)
      }
      circle(gold,w-27,19,12);circle(bg,w-22,15,11)
    }else if(s.style===2){
      rect('#f7cfca',0,0,w,top);circle('#fffacc',w-37,top/2,15)
      for(let i=0;i<w;i+=4){
        const back=14+Math.floor(Math.abs((i+63)%144-72)/4),front=10+Math.floor(Math.abs((i+6)%112-56)/5)
        rect('#d6a6ce',i,h-back,4,back);rect('#a58aad',i,h-front,4,front)
      }
      rect('#845994',0,h-8,w,8)
      for(let i=0;i<17;i++){
        const a=i*5,b=6+i+(i%2?7:-6)
        rect('#6b3c6b',a,6+i,7,4)
        if(i%3!==1)continue
        rect('#e786a5',a-8,b-4,18,9);rect('#f7aabd',a-4,b-8,10,17)
        rect('#ffebef',a-4,b-4,7,7);rect('#ffeb9c',a,b,4,4)
      }
    }
    for(const dy of [-8,8])rect(s.style===0?gold:s.style===3?'#fff':'#000',x-3,y+dy,6,6)
    for(let i=0;i<4;i++)figure(g,actors.digits[digits[i]],epoch?+digits[i]:i,s.style===3,left+i*width+(i>=2?gap:0),top,width,height,ms)
    if(!epoch||s.twelve)text(!epoch?'Dashboard öffnen':+when.hour<12?'AM':'PM',14,top/2)
    if(epoch&&s.seconds) {
      const t=top+height+Math.floor((top-22)/2)
      board(x-18,t,36,21)
      for(let j=0;j<2;j++)number(when.second[j],x-12+14*j,t+4,2)
    }
  } else if(s.mode===2) {
    const f=s.weather, code=f.stamp?f.code:2, a=f.stamp?x-75:x,b=y-34,sky=s.style===3?'#005ae7':bg
    rect(sky,0,y-76,w,88)
    const block=(i,j,w,h,c)=>rect(c,a+i*4,b+j*4,w*4,h*4)
    if(code<3){
      const dx=code?3:0,dy=code?-3:0
      for(let i=-4;i<=4;i++){
        const r=Math.abs(i)<2?4:Math.abs(i)<4?3:1
        block(dx-r,dy+i,2*r+1,1,gold)
        if(f.stamp&&!f.day&&i<3)block(dx+2-r,dy+i,2*r+1,1,sky)
      }
      if(!f.stamp||f.day)for(const i of [-1,1]){block(dx+6*i,dy-1,1,3,gold);block(dx-1,dy+6*i,3,1,gold)}
    }
    if(code){
      const cloud=[2,0,-1,-1,-1,-3,-4,-4,-4,-3,-1,0,0,1,2]
      cloud.forEach((v,i)=>{
        block(i-7,v,1,5-v,ink)
        if(i>0&&i<14){block(i-7,v+1,1,3-v,'#fff');block(i-7,3,1,1,'#c6e3ff')}
      })
      if(code>=95){block(0,4,2,2,gold);block(-1,6,3,1,gold);block(-1,7,1,2,gold)}
      else if(code>=51)for(let i=-1;i<=1;i++){
        if(code>=71&&code<=77||code===85||code===86)star(a+16*i,b+29,'#fff')
        else{block(i*4,6,1,2,s.style===3?'#bdffff':'#0096ff');block(i*4-1,8,1,1,s.style===3?'#5adfff':'#0045ca')}
      }
      else if(code>=45){block(-5,6,11,1,'#7788a0');block(-3,8,10,1,'#7788a0')}
    }
    text(f.stamp?f.place:s.city||'Wetter',16,y-98)
    if(!f.stamp)text(labels[f.state],15,y+40)
    else{
      const d=parts(f.stamp),value=(f.temp/10).toFixed(1),scale=value.length>5?3:4
      board(x-31,y-65,141,62)
      let l=x+40-((value.length*6-4)*scale+12)/2
      for(const ch of value){
        if(ch==='.') {rect(ink,l,y-34+scale*3,scale,scale);l+=2*scale;continue}
        if(ch==='-')rect(ink,l,y-34,4*scale,scale)
        else number(+ch,l,y-34-3*scale,scale)
        l+=6*scale
      }
      rect(ink,l,y-49,9,9);rect('#fff',l+2,y-47,5,5)
      text(weatherText(f.code,f.day),23,y+29)
      text('Wind '+f.wind+' km/h    Feuchte '+f.humidity+'%',14,y+55)
      text('Stand '+d.day+'.'+d.month+'.  '+d.hour+':'+d.minute,14,y+74)
      text(labels[f.state],14,y+92)
    }
    text('Open-Meteo',10,y+109)
  }
}
