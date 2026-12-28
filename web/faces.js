import {actors} from './actors.js'

const labels=['Tippen und PLZ eingeben','Heim-WLAN verbinden','Uhr synchronisieren','Aktualisiere …','','Ort nicht gefunden','Abruf fehlgeschlagen','Zu wenig Speicher']
const pad=n=>String(n).padStart(2,'0')
const ink='#101821', gold='#ffd76f'
const colors=['#191d49','#aae5a4','#ffe3c6','#a5a2a5','#102d63','#b5e3ff','#fff']
const rgb=c=>[Math.round((c>>11)*255/31),Math.round(((c>>5)&63)*255/63),Math.round((c&31)*255/31)]
const blueRow=y=>y<13||y>=76?colors[3]:y===13?'#00cbff':
  'rgb('+rgb((28-Math.floor((y-14)*6/62))*32+31-Math.floor((y-14)*6/62)).join(',')+')'
// Shared indexed artwork follows the final pose in the atlas. Cache one
// small pixel strip per palette rather than decoding runs for every blink.
let signs,signsUnavailable=false,harbors=[]
function unpackHarbor(data,start){
  let offset=start+128
  const layers=Array.from({length:3},()=>{
    const pixels=[]
    for(let i=0;i<18;i++){
      const end=pixels.length+160
      while(pixels.length<end){
        const value=data.getUint8(offset)
        offset++
        for(let j=0;j<=(value>>4);j++)pixels.push(value&15)
      }
      if(pixels.length!==end)throw Error('Fehler in der Hafenszene')
    }
    return pixels
  })
  return Array.from({length:4},(_,phase)=>{
    const palette=Array.from({length:16},(_,i)=>'rgb('+rgb(data.getUint16(start+phase*32+i*2,true)).join(',')+')')
    const strip=document.createElement('canvas')
    strip.width=160;strip.height=36
    const g=strip.getContext('2d')
    layers[phase===3?1:0].concat(layers[2]).forEach((value,i)=>{
      g.fillStyle=palette[value]
      g.fillRect(i%160,Math.floor(i/160),1,1)
    })
    return {palette,strip}
  })
}
export async function loadSigns() {
  try {
    const response=await fetch('/atlas.bin',{signal:AbortSignal.timeout(12000)})
    if(!response.ok) throw Error('Figuren fehlen')
    const data=new DataView(await response.arrayBuffer())
    const count=data.getUint32(0,true)/4-1
    if(count!==44)throw Error('Figuren fehlen')
    // As on the ESP32, the first occurrence of a pose is compressed in full.
    // Later costumes keep a palette and the pixel runs that change.
    harbors=unpackHarbor(data,data.getUint32(count*4,true))
    const decoded=[]
    async function unpack(id){
      const start=data.getUint32(4*id,true),end=data.getUint32(4*(id+1),true)
      const bytes=new Uint8Array(data.buffer,start,end-start)
      if(bytes[0]){
        const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('deflate'))
        const raw=new Uint8Array(await new Response(stream).arrayBuffer())
        if(raw.length!==5634)throw Error('Figur unvollständig')
        return raw
      }
      if(bytes.length<131||bytes[1]>=id)throw Error('Pose fehlt')
      const raw=(await decoded[bytes[1]]).slice()
      if(bytes[2]){
        raw[0]=47-raw[0]
        for(let i=258;i<raw.length;i+=48)raw.subarray(i,i+48).reverse()
      }
      raw.set(bytes.subarray(3,131),2)
      raw.set(bytes.subarray(3,131),130)
      for(let i=131;i<bytes.length;){
        const index=data.getUint16(start+i,true),len=bytes[i+2]
        i+=3
        if(!len||i+len>bytes.length)throw Error('Figur unvollständig')
        raw.set(bytes.subarray(i,i+len),258+index)
        i+=len
      }
      return raw
    }
    for(let id=0;id<count;id++)decoded.push(unpack(id))
    signs=(await Promise.all(decoded)).map(bytes=>{
      const raw=new DataView(bytes.buffer)
      const palettes=[0,1].map(i=>Array.from({length:64},(_,k)=>rgb(raw.getUint16(2+128*i+2*k,true))))
      const lines=Array.from({length:112},(_,y)=>new Uint8Array(raw.buffer,258+y*48,48))
      return {cx:raw.getUint8(0),cy:raw.getUint8(1),palettes,lines}
    })
  } catch(error) {
    signsUnavailable=true
    throw error
  }
}

// Same 48 x 112 coordinates and animation timing as src/pixel_styles.h.
function figure(g,digit,d,pack,left,top,width,height,ms,offset=0){
  const blue=pack===2
  const sprite=signs[pack>=3?14+(pack-3)*10+d:blue?[0,10,2,3,11,5,6,12,13,9][d]:d]
  const {cx,cy,lines}=sprite,palette=sprite.palettes[+blue]
  const tick=Math.floor(ms/100)+7*d, blink=tick%(22+d)<2, lift=tick%31>=15&&tick%31<26, twitch=pack<3&&tick%17<5
  const image=g.getImageData(left,top,width,height)
  for(let row=0,p=0;row<height;row++){
    const sy=Math.floor((row*112+56)/height)+offset
    if(sy>=112){p+=4*width;continue}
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
      } else if(index)color=blink&&index>=64?rgb(index>=128?0x3929:pack>=3?0xfef8:0xff1a):palette[index&63]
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
const glyph=rows=>rows.map(r=>r.toString(2).padStart(5,'0'))
const signsText={
  T:glyph([31,4,4,4,4,4,4]), O:glyph([14,17,17,17,17,17,14]), P:glyph([30,17,17,30,16,16,16]),
  L:glyph([16,16,16,16,16,16,31]), S:glyph([15,16,16,14,1,1,30]), '!':glyph([4,4,4,4,4,0,4])
}
const badges=[glyph([4,4,21,31,14,10,17]),glyph([0,10,31,31,14,4,0])]
const clocks=['Europe/Berlin','UTC'].map(timeZone=>new Intl.DateTimeFormat('de-DE',{timeZone,weekday:'short',day:'2-digit',month:'2-digit',hour:'2-digit',hourCycle:'h23',minute:'2-digit',second:'2-digit'}))
export function countdown(timer,elapsed) {
  const ms=timer.ms-(timer.phase===1?elapsed:0)
  const ended=timer.phase===1 && ms<=0
  return {seconds:Math.max(0,Math.ceil(ms/1000)),phase:ended?3:timer.phase,
          finish:Math.max(0,ended?2400+ms:timer.finish-elapsed)}
}
export function paint(canvas,s,epoch,ms=performance.now(),elapsed=0) {
  const w=s.rotation%2?240:320,h=560-w,x=w/2,y=h/2
  if(canvas.width!==w||canvas.height!==h) {canvas.width=w; canvas.height=h}
  const g=canvas.getContext('2d',{willReadFrequently:true})
  const rect=(c,x,y,w,h)=>{g.fillStyle=c;g.fillRect(Math.floor(x),Math.floor(y),w,h)}
  const circle=(c,x,y,r)=>{g.fillStyle=c;g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.fill()}
  const parts=t=>Object.fromEntries(clocks[+s.utc].formatToParts(new Date(t*1000)).map(p=>[p.type,p.value]))
  const when=parts(epoch)
  const hour=+when.hour
  const phase=s.harborPreview??(!epoch?1:hour<6||hour>=21?3:hour<9?0:hour<17?1:2)
  const harbor=s.style===7?harbors[phase]:null
  const bg=harbor?.palette[0]??colors[s.style]??'#b5e3ff'
  const fg=s.style===0||s.style===4||(harbor&&phase===3)?'#fff':ink
  const pack=s.pack||[1,1,1,2,3,4,5,4][s.style]
  const accent=['#4a55a5','#296d5a','#88147b','#0045c6','#006d84','#3949bd','#212839',phase===2?'#84044a':'#183c6b'][s.style]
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
  rect(bg,0,0,w,h)
  if(!signs){text(signsUnavailable?'Vorschau lädt erneut …':'Lade Figuren …',14,y);return}
  if(s.mode>=3) {
    const hr=s.twelve?pad(Number(when.hour)%12||12):when.hour
    let digits=epoch?hr+when.minute:'----',label,footer,finish=0,word='',split=0
    if(s.mode===4){
      const t=countdown(s.timer,elapsed)
      digits=pad(Math.floor(t.seconds/60))+pad(t.seconds%60)
      label=s.timer.break?'Erholung':'Fokus'
      footer=['▶   Fokus starten','Ⅱ   Anhalten','▶   Fortsetzen',
              s.timer.break?'Bereit für Fokus':'Fokus geschafft!'][t.phase]
      finish=t.finish
      if(t.phase===3){
        word=s.timer.break?'LOS!':'TOP!'
        digits=s.timer.break?'1359':'0247'
        label=s.timer.break?'Pause geschafft!':'Fokus geschafft!'
        footer=(s.timer.break?'Fokus starten   '+s.timer.focus:'Pause starten   '+s.timer.rest)+' min'
      }
    }else if(s.mode===5){
      const c=s.counter
      digits=c.stamp?String(c.value):'----'
      label=['Live-Counter','GitHub Stars','Bitcoin / '+c.target,'YouTube Abos','Twitch Follower'][c.source]
      const status=['Quelle im Dashboard wählen','Offline','Uhr synchronisieren','Aktualisiere …',
                    c.source===2?'mempool.space':c.target,'Nicht gefunden','Abruf fehlgeschlagen','Zu wenig Speicher'][c.state]
      const at=parts(c.stamp)
      footer=c.stamp&&s.showStamp?status.slice(0,19)+'  '+at.hour+':'+at.minute:status
    }else if(s.mode===6){
      const ram=s.metric===1||(s.usb.online&&s.metric===2&&Math.floor(((s.uptime||0)+elapsed)/5000)%2)
      const {online,cpu,gpu}=s.usb,hasGpu=online&&gpu>=0
      digits=online?pad(ram?s.usb.ram:cpu):'--'
      if(!ram){
        split=digits.length
        digits+=hasGpu?pad(gpu):'--'
      }
      label='RAM   %'
      footer=!online?'Warte auf PC-Daten':ram?
        'CPU  '+cpu+' %     GPU  '+(hasGpu?gpu+' %':'--'):'RAM   '+s.usb.ram+' %'
    }
    const wide=w===320, music=s.mode===7, margin=wide?16:12
    let gap=s.mode<=4&&!word?margin:0
    const width=music?(wide?42:s.artwork && s.cover?48:53):split?Math.min(72,Math.floor((x-12)/Math.max(split,digits.length-split))):
      word?(w===320?62:55):Math.min(72,Math.floor((w-margin-gap)/digits.length))
    const height=Math.floor(width*112/48),top=music?(wide?84:120)-Math.floor(height/2):Math.floor((h-height)/2)-(word?6:0)
    const left=split?Math.floor((x-split*width)/2):Math.floor((w-width*digits.length-gap)/2)
    if(split)gap=x+Math.floor((x-(digits.length-split)*width)/2)-left-split*width
    if(harbor){
      const size=36
      g.imageSmoothingEnabled=false
      g.drawImage(harbor.strip,0,0,160,18,x-160,0,320,size)
      g.drawImage(harbor.strip,0,18,160,18,x-160,h-size,320,size)
      if(s.mode===3)rect(harbor.palette[Math.floor(ms/500)%6===0?15:5],x+88,h-size*14/18,6,size/9)
    }else if(s.style===3){
      for(let j=0;j<height;j++)rect(blueRow(Math.floor((j*112+56)/height)),0,top+j,w,1)
    }else if(s.style===4){
      for(let i=0;i<w;i+=3){
        const j=Math.floor(Math.abs((i+15)%174-87)/5)+Math.floor(Math.abs((i+3)%93-46)/7)
        const edge=j+6+(i/3*7%5),half=Math.floor(j/2)
        rect('#21387b',i,0,3,edge);rect('#216d94',i,half,3,edge-half)
        rect('#31aead',i,j,3,edge-j+2);rect('#73dfd6',i,edge-1,3,3)
        if(i%9===0)rect('#429ea5',i,half,3,edge-half)
        const ridge=30-Math.floor(Math.abs((i+39)%108-54)/3)
        rect('#94b6ef',i,h-ridge,3,ridge);rect('#4a69ce',i,h-ridge+4,3,ridge)
        const hill=8+Math.floor(Math.abs((i+21)%132-66)/5)
        rect('#192c73',i,h-hill,3,hill)
      }
      for(let i=0;i<36;i++){
        const a=(i*67+16)%w,b=(i*29+6)%(top-6)
        if(i%11===0)star(a,b,'#deffff')
        else rect('#efffff',a,b,2,2)
      }
      for(let i=4;i<w;i+=16){
        const b=h-14-(i*3)%17
        for(let j=0;j<4;j++)rect('#081c4a',i-2*j,b+j*4,4+j*4,6)
      }
      rect('#081c4a',0,h-6,w,6)
    }else if(s.style===5){
      circle(gold,w-46,17,14)
      for(let i=-15;i<w;i+=92){
        const b=19-(i+15)/92%2*8
        rect('#8ccbF7',i,b,60,8);rect('#fff',i,b-2,60,7)
        rect('#fff',i+8,b-7,37,8);rect('#fff',i+14,b-11,19,6)
      }
      for(let i=0;i<w;i+=44){
        const b=h-14-(i/44*7)%14
        rect('#fff7de',i,b,42,28);rect('#5275ad',i,b-4,42,5)
        for(let j=4;j<38;j+=9)rect('#52aee6',i+j,b+4,5,8)
      }
      rect('#fff',w-64,h-29,23,29);rect(accent,w-67,h-32,29,4)
      circle(accent,w-53,h-19,8);circle('#fff',w-53,h-19,6)
      rect(ink,w-54,h-24,2,6);rect(ink,w-54,h-20,5,2)
      for(let i=0;i<w;i+=8)rect('#42aa8c',i,h-5-(i*7)%6,8,12)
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
    if(music){
      const p=s.spotify, ready=p.state===5, art=ready && s.cover && s.artwork
      const info=h-(wide?102:122),mid=wide?84:120,size=wide?88:112,ty=wide?4:12
      const spacing=art?(wide?132:122):(wide?14:3)
      const start=x-(art?width+spacing/2:2*width+Math.floor(spacing*3/2))
      const glyphs=[[3,3,2,2,14,30,12],[15,9,9,9,27,27,0],[0,10,31,31,14,4,0],[4,4,21,31,14,10,17]]
      for(let i=0;i<(art?2:4);i++)
        figure(g,glyph(glyphs[i]),[1,7,3,8][i],pack,start+i*(width+spacing),top,width,height,ms)
      board(x-47,ty,94,26)
      circle('#000',x-28,ty+13,10)
      for(let j=0;j<3;j++)for(let i=-7+j;i<=7-j;i++)
        rect('#fff',x-28+i,ty+9+j*3+Math.floor((i+2)**2/26),1,2)
      g.textBaseline='middle';g.textAlign='center';g.fillStyle=ink
      g.font='680 15px Studio,sans-serif'
      g.fillText('Spotify',x+11,ty+13)
      if(art){
        const l=x-size/2,t=mid-size/2
        board(l-4,t-4,size+8,size+8)
        g.save()
        g.beginPath()
        g.roundRect(l,t,size,size,4)
        g.clip()
        g.imageSmoothingEnabled=false
        g.drawImage(art,l,t,size,size)
        g.restore()
      }
      if(wide){
        star(24,mid+14,gold);star(w-25,mid-20,gold)
        rect(fg,33,mid-15,4,4);rect(fg,w-38,mid+16,4,4)
      }
      board(10,info,w-20,46)
      g.fillStyle=ink
      if(ready){
        for(const [i,name] of p.names.entries()){
          g.font=i?'550 13px Studio,sans-serif':'700 15px Studio,sans-serif'
          g.fillStyle=i?accent:ink
          const pages=['']
          for(const ch of name){
            if(g.measureText(pages.at(-1)+ch).width>w-40)pages.push('')
            pages[pages.length-1]+=ch
          }
          g.fillText(pages[Math.floor(ms/3500)%pages.length],x,info+11+i*17)
        }
        const pos=p.duration?Math.min(1,(p.position+(p.playing?elapsed:0))/p.duration):0
        rect('#ced0ce',17,info+38,w-34,3)
        rect(accent,17,info+38,Math.floor((w-34)*pos),3)
      }else{
        const labels=['Im Dashboard verbinden','Heim-WLAN verbinden','Uhr synchronisieren','Verbinde …',
          'In Spotify Musik starten','','Zugriff verweigert','Spotify-Limit erreicht','Verbindung fehlgeschlagen',
          'Erneut verbinden','Speicherfehler','Zu wenig Speicher']
        g.fillText(labels[p.state],x,info+23,w-36)
      }
      const bw=Math.floor((w-32)/3),bt=h-(wide?48:64),bh=wide?38:46
      for(let i=0;i<3;i++){
        const l=10+i*(bw+6),a=l+Math.floor(bw/2),b=bt+bh/2
        const enabled=p.allowed&(1<<i),primary=enabled && i===1
        const c=primary?'#fff':enabled?ink:'#a5aaad'
        board(l,bt,bw,bh)
        if(primary)rect(accent,l+2,bt+2,bw-4,bh-4)
        if(i===1 && p.playing){
          for(const k of [-7,2])rect(c,a+k,b-9,5,18)
        }else{
          for(let k=-8;k<=8;k++){
            const n=15-Math.floor(Math.abs(k)*3/2)
            rect(c,i===0?a+7-n:a-7,b+k,n,1)
          }
          if(i!==1)rect(c,a+(i===0?-11:8),b-9,3,19)
        }
      }
      return
    }
    if(split)rect(fg,x-1,y-13,2,26)
    else if(gap)for(const dy of [-8,8])rect(fg==='#fff'?gold:s.style===3?'#fff':'#000',x-3,y+dy,6,6)
    for(let i=0;i<digits.length;i++){
      const d=digits[i],t=2400-finish-i*140
      const lift=finish?Math.max(0,Math.floor((360-Math.abs(t-360))/85)):0
      figure(g,word?signsText[word[i]]:actors.digits[d],d==='-'?i:+d,pack,left+i*width+(i>=(split||2)?gap:0),top,width,height,ms,lift)
    }
    if(s.mode!==3){
      const caption=(str,cy,title,x=w/2,size=w-(title?88:28))=>{
        board(x-size/2,cy-12,size,23)
        if(title)rect(accent,x-size/2+2,cy-10,size-4,19)
        g.font='600 14px Studio, sans-serif'
        g.fillStyle=title?'#fff':ink;g.textAlign='center';g.textBaseline='middle'
        g.fillText(str,x,cy,size-12)
      }
      if(split){
        caption('CPU   %',Math.floor(top/2),true,w/4,w/2-26)
        caption('GPU   %',Math.floor(top/2),true,3*w/4,w/2-26)
      }else caption(label,Math.floor(top/2),true)
      if(word){
        board(14,h-45,w-28,38)
        rect(accent,16,h-43,w-32,34)
        for(let j=-7;j<=7;j++)rect('#fff',27,h-26+j,11-Math.abs(j),1)
        g.fillStyle='#fff';g.fillText(footer,x,h-26,w-92)
      }else{
        const bottom=h-Math.ceil(top/2)
        caption(footer,bottom,false)
        if(s.mode===4){
          const remaining=s.timer.ms-(s.timer.phase===1?elapsed:0)
          const total=s.timer.duration||s.timer[s.timer.break?'rest':'focus']*60000
          const progress=Math.min(1,Math.max(0,1-remaining/total))
          rect('#ced0ce',16,bottom+7,w-32,2)
          rect(accent,16,bottom+7,Math.floor((w-32)*progress),2)
        }
      }
      return
    }
    if(!epoch||s.date||s.twelve){
      const detail=epoch?[(s.date?when.weekday.slice(0,2)+'   '+when.day+'.'+when.month+'.':''),
          s.twelve?(hour<12?'AM':'PM'):''].filter(Boolean).join('   '):'Tippen › QR zum Stellen'
      g.font='600 13px Studio, sans-serif'
      const width=Math.ceil(g.measureText(detail).width)+20
      board(Math.floor(x-width/2),Math.floor(top/2)-12,width,22)
      g.textBaseline='middle';g.textAlign='center';g.fillStyle=ink
      g.fillText(detail,x,Math.floor(top/2)-1)
    }
    if(epoch&&s.seconds) {
      const t=top+height+Math.floor((top-22)/2)
      board(x-18,t,36,21)
      for(let j=0;j<2;j++)number(when.second[j],x-12+14*j,t+4,2)
    }
  } else if(s.mode===2) {
    const f=s.weather, code=f.stamp?f.code:2, a=x,b=y-50,sky=s.style===3?'#005ae7':bg
    rect(sky,0,y-90,w,125)
    const width=w===320?50:44,height=Math.floor(width*112/48),left=Math.floor((w-124-2*width)/4)
    const first=f.stamp?(code+(f.day?0:5))%10:2
    for(let i=0;i<2;++i)
      figure(g,badges[i],(first+3*i)%10,pack,i?w-left-width:left,y-26-Math.floor(height/2),width,height,ms)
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
    text(f.stamp?f.place:s.city||'Wetter',16,y-104)
    if(!f.stamp)text(labels[f.state],15,y+50)
    else{
      const d=parts(f.stamp),value=(s.fahrenheit?f.temp*0.18+32:f.temp/10).toFixed(1)
      const scale=value.length>5?2:value.length>4?3:4
      board(x-62,y-10,124,41)
      let l=x-((value.length*6-4)*scale+20)/2
      for(const ch of value){
        if(ch==='.') {rect(ink,l,y+9+scale*3,scale,scale);l+=2*scale;continue}
        if(ch==='-')rect(ink,l,y+9,4*scale,scale)
        else number(+ch,l,y+9-3*scale,scale)
        l+=6*scale
      }
      rect(ink,l,y-3,8,8);rect('#fff',l+2,y-1,4,4)
      g.fillStyle=ink;g.font='600 13px Studio,sans-serif'
      g.fillText(s.fahrenheit?'F':'C',l+14,y+14)
      text(weatherText(f.code,f.day),22,y+49)
      text('Wind '+f.wind+' km/h    Feuchte '+f.humidity+'%',14,y+71)
      text('Stand '+d.day+'.'+d.month+'.  '+d.hour+':'+d.minute,14,y+88)
      text(labels[f.state],14,y+104)
    }
    text('Open-Meteo',9,y+115)
  }
}
