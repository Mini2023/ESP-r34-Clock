import {paint,loadSigns} from './faces.js'
import {encode,preview} from './codec.js'

const $=id=>document.getElementById(id)
const paths={
  clock:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 2',
  pixel:'M5 8h14v3h3v7h-3v-3H5v3H2v-7h3zM7 8V5H4m13 3V5h3M9 11v1m6-1v1M6 19h3m6 0h3',
  sync:'M21 11a9 9 0 0 0-15-6L3 8m0-5v5h5m-5 5a9 9 0 0 0 15 6l3-3m0 5v-5h-5',
  wifi:'M2 8q10-8 20 0M5 12q7-6 14 0M8.5 16q3.5-3 7 0M12 20v-.2',
  monitor:'M4 3h16q2 0 2 2v10q0 2-2 2H4q-2 0-2-2V5q0-2 2-2ZM12 17v4m-5 0h10',
  image:'M5 3h14q2 0 2 2v14q0 2-2 2H5q-2 0-2-2V5q0-2 2-2ZM3 17l5-5 4 4 5-6 4 5M9 8a1 1 0 1 0-2 0 1 1 0 1 0 2 0',
  disk:'M3 13l3-9h12l3 9v6q0 1-1 1H4q-1 0-1-1Zm0 0h18m-14 3.5h.2m3 0h.2',
  film:'M5 3h14q2 0 2 2v14q0 2-2 2H5q-2 0-2-2V5q0-2 2-2ZM7 3v18M17 3v18M3 9h4M3 15h4M17 9h4m-4 6h4M7 12h10',
  zoom:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',
  close:'M6 6l12 12M6 18 18 6',
  pause:'M9 5v14m6-14v14',play:'M6 4l13 8-13 8Z',
  slow:'M11 5l-7 7 7 7m9-14-7 7 7 7',
  fast:'M4 5l7 7-7 7M13 5l7 7-7 7',
  fit:'M8 3H3v5m13-5h5v5M3 16v5h5m8 0h5v-5M7 9h10v6H7Z',
  fill:'M3 9h6V3m6 0v6h6M3 15h6v6m6 0v-6h6',
  stretch:'M3 12h18m-5-5 5 5-5 5M8 7l-5 5 5 5',
  cloud:'M6 18a5 5 0 0 1-1-9 7 7 0 0 1 13-1 5 5 0 0 1 1 10m-7 3V11m-4 4 4-4 4 4',
  upload:'M4 15v4q0 2 2 2h12q2 0 2-2v-4M12 15V3m-5 5 5-5 5 5',
  sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 1v2m0 18v2M1 12h2m18 0h2M4 4l1.5 1.5M18.5 18.5 20 20M4 20l1.5-1.5m13-13L20 4',
  dim:'M16 12a4 4 0 1 1-8 0 4 4 0 1 1 8 0M12 2v.6m0 18.8v.6M2 12h.6m18.8 0h.6M5 5l.4.4m13.2 13.2.4.4M5 19l.4-.4M19 5l-.4.4'
}
function icon(el,name) {
  el.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+paths[name]+'"/></svg>'
}
document.querySelectorAll('[data-icon]').forEach(el=>icon(el,el.dataset.icon))

// Original pixel landscape. The same local test image is available offline.
function landscape() {
  const c=document.createElement('canvas')
  c.width=320; c.height=240
  const g=c.getContext('2d')
  let seed=176
  const rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
  function rect(color,x,y,w,h) {
    g.fillStyle=color
    g.fillRect(Math.floor(x),Math.floor(y),Math.ceil(w),Math.ceil(h))
  }
  function gradient(y,end,colors) {
    const grad=g.createLinearGradient(0,y,0,end)
    colors.forEach((v,i)=>grad.addColorStop(i/(colors.length-1),v))
    rect(grad,0,y,320,end-y)
  }
  gradient(0,149,['#282764','#5d4c99','#b7679b','#ff977a','#ffda91'])
  for (let i=0;i<83;i++) {
    const x=rand()*320,y=rand()*72
    rect('#ffffff99',x,y,1,1)
    if(i%13===0) {rect('#ffefc2',x-1,y,3,1);rect('#fff4d8',x,y-2,1,5)}
  }
  for(let y=-30;y<=30;y++){
    const dx=Math.round(Math.sqrt(900-y*y))
    rect(y<9?'#fff5bd':'#ffe69f',191-dx,91+y,2*dx,1)
  }
  for (const [x,y,w] of [[5,63,94],[54,48,41],[215,73,112],[86,88,60],[154,105,95],[4,100,158]]) {
    for(let i=0;i<16;i++){
      const left=rand()*.78, n=rand()*(1-left)
      rect(i<10?'#ff968b99':'#ffd099bc',x+left*w,y+i*.6,n*w,rand()*2)
    }
  }
  function ridge(points,base,shade,haze) {
    for(let i=1;i<points.length;i++){
      const [x0,y0]=points[i-1],[x1,y1]=points[i]
      for(let x=x0;x<x1;x++) {
        const y=y0+(y1-y0)*(x-x0)/(x1-x0)+Math.sin(x*.52)*1.5+rand()*2
        rect(shade,x,y,1,base-y)
        if(haze && y0>y1) rect(haze,x,y,1,rand()*Math.min(14,(x1-x)*.46))
      }
    }
  }
  ridge([[0,94],[25,103],[74,68],[99,96],[107,92],[146,120],[168,112],[200,123],[262,84],[282,99],[320,82]],150,'#8e588d','#ee8b95')
  ridge([[0,99],[28,116],[54,102],[86,119],[110,105],[147,130],[193,139],[237,113],[250,116],[295,88],[320,102]],150,'#604981','#be668c')
  ridge([[0,121],[48,109],[110,134],[168,147],[219,135],[269,109],[320,123]],150,'#403767','#785187')
  gradient(149,240,['#ffb08d','#b76796','#534486','#272457'])
  for(let i=0;i<400;i++){
    const y=rand()*91, x=rand()*330-15
    rect(i%2?'#31256755':'#fca5c345',x,149+y,rand()*29,1)
  }
  for(let i=0;i<95;i++) {
    const y=rand()*85
    rect(y<28?'#ffe593':'#ffaf858c',186+(rand()-.5)*(y*.84+12),149+y,rand()*14,1)
  }
  function pine(x,y,height,color) {
    rect(color,x-1,y-height,2,height)
    for (let t=2;t<height*.9;t++) {
      const r=(.11+.10*rand())*t*(.86+.25*Math.sin(t*.58))
      rect(color,x-r,y-height+t,r*2,2)
    }
  }
  for(const [side,length,base,depth,shade] of [[1,135,156,38,'#2d2857'],[-1,97,163,48,'#292550'],[1,90,183,45,'#191a40'],[-1,84,191,35,'#17183d'],[1,124,242,51,'#101331'],[-1,94,241,46,'#101331']]){
    for (let i=0;i<length;i++){
      const x=side===1?i:319-i
      const y=base-(1-i/length)*depth+Math.sin(i*.14)*2
      rect(shade,x,y,1,base-y+1)
      if(i%3===0) pine(x,y+3,5+rand()*(length-i)*.32,shade)
    }
  }
  for(const [x,y,h] of [[7,228,147],[29,216,98],[53,228,79],[299,221,111],[271,224,77],[314,200,112],[88,238,44]])
    pine(x,y,h,'#101331')
  return c
}

const bytes=n=>n>=1073741824?(n/1073741824).toFixed(1).replace('.',',')+' GiB':n>=1048576?(n/1048576).toFixed(2).replace('.',',')+' MiB':Math.ceil(n/1024)+' KiB'
const kinds=['','JPEG','PNG','GIF','Testmotiv']
const demo=landscape()
let state={mode:0,style:0,rotation:0,brightness:80,power:1,speed:100,paused:0,invert:0}
let source=null, packed=null, current=null, mode=0, generation=0, timer
let connected=false, uploading=false, refreshing=false, preparing=false, writes=0, key=''
const headers=()=>key?{'X-CYD':'1','X-CYD-Key':key}:{'X-CYD':'1'}
const buttons=id=>[...$(id).querySelectorAll('button')]
const vertical=()=>Boolean(state.rotation%2)

function note(text='',error=false,id='feedback') {
  $(id).textContent=text
  $(id).hidden=!text
  $(id).classList.toggle('error',error)
}
async function request(path,body) {
  const response=await fetch('/api/'+path,{method:body===undefined?'GET':'POST',body,headers:headers(),cache:'no-store',signal:AbortSignal.timeout(path==='media'?480000:30000)})
  if (response.status===401) {
    if (!$('login').open) $('login').showModal()
    else note('Passwort prüfen.',true,'authMessage')
    key=''
  }
  if (!response.ok) throw Error(await response.text() || 'Gerät nicht erreichbar.')
  return response
}
function status(online) {
  connected=online
  $('connection').classList.toggle('online',online)
  $('state').textContent=online?'Verbunden':'Offline'
  update()
}
function slider(id) {
  const el=$(id), n=Number(el.value)
  el.style.setProperty('--pct',(n-el.min)/(el.max-el.min)*100+'%')
  if(id==='brightness') $('lightValue').value=n+' %'
  else $('speedValue').value=(n/100).toLocaleString('de',{minimumFractionDigits:1,maximumFractionDigits:2})+'×'
}
let epochAt=0, shownCity, lastPaint='', revision=0, signsRequested=false
const weatherMessages=[
  'Speichere einen Ort, um das Wetter abzurufen.',
  'Für Wetterdaten braucht der ESP32 ein Heimnetz mit Internet. Gespeicherte Messwerte bleiben sichtbar.',
  'Für die sichere Verbindung fehlt noch die Uhrzeit.',
  'Wetterdaten werden geladen …',
  'Wetterdaten geladen.',
  'Ort nicht gefunden. Probiere einen Ortsnamen mit Länderkürzel.',
  'Abruf fehlgeschlagen. Prüfe Internet und Uhrzeit. Neuer Versuch in zwei Minuten.',
  'Zu wenig Speicher für den Wetterdienst.'
]
function drawFace(force=false) {
  if(!state.mode || document.hidden) return
  const t=state.epoch?state.epoch+Math.floor((performance.now()-epochAt)/1000):0
  const token=state.mode+'-'+(state.seconds?t:Math.floor(t/60))
  if(state.mode===3 || force || token!==lastPaint) {
    const thumbnails=force||token!==lastPaint
    lastPaint=token
    paint($('face'),state,t)
    if(state.mode===3 && thumbnails) {
      buttons('style').forEach((el,style)=>paint(el.querySelector('canvas'),{...state,rotation:0,style},t))
      if(!signsRequested) {
        signsRequested=true
        loadSigns().then(()=>drawFace(true)).catch(()=>{
          drawFace(true)
          setTimeout(()=>{signsRequested=false;drawFace(true)},7000)
        })
      }
    }
  }
}
function updateModes(busy) {
  const view=state.mode||0, media=view===0, weather=view===2
  for (const id of ['screen','mediaTools','memory','playback']) $(id).hidden=!media
  $('face').hidden=$('timeCard').hidden=media
  $('weatherTools').hidden=$('weatherState').hidden=!weather
  $('clockTools').hidden=media || weather
  $('secondsRow').hidden=view!==3
  $('styleRow').hidden=view!==3
  $('connect').hidden=!!state.lan || !weather
  $('seconds').setAttribute('aria-checked',!!state.seconds)
  for(const id of ['modes','twelve','utc','style']) buttons(id).forEach((el,i)=>{
    el.setAttribute('aria-pressed',id==='modes'?Number(el.dataset.mode)===view:i===state[id])
    el.disabled=!connected || busy || (id==='modes' && preparing)
  })
  for(const id of ['seconds','sync','saveCity','refreshWeather','clearCity']) $(id).disabled=!connected || busy
  $('timeSource').value=state.ntp?'NTP':state.epoch?'Browser':'Warte auf Zeit'
  $('syncInfo').textContent=state.lan?'Im Heimnetz gleicht der ESP32 die Uhr automatisch über NTP ab.':'Nach einem Stromausfall genügt es, das Dashboard einmal zu öffnen.'
  if(weather) {
    if(shownCity!==state.city) {
      $('city').value=shownCity=state.city||''
    }
    const code=state.weather.state
    note(weatherMessages[code],code>4,'weatherState')
    $('refreshWeather').disabled=busy || !connected || !state.lan || !state.city || code===3
    $('clearCity').hidden=!state.city
  }
  drawFace(true)
}
// Avoid downloading a potentially multi-megabyte GIF when viewing a clock.
async function reconcileMedia(old,token) {
  if (state.mode) {
    clearTimeout(timer)
    return
  }
  const verticalChange=old.rotation%2!==state.rotation%2
  const changed=state.size ? !current || current.length!==state.size ||
    new DataView(current.buffer).getUint32(4,true)!==state.crc : !!current
  if (changed) {
    const data=state.size ? new Uint8Array(await (await request('media')).arrayBuffer()) : null
    if(token!==revision || uploading) return
    current=data
  }
  if(source && source!==demo) {
    if(verticalChange || old.mode) await select(source)
  } else if(old.mode || changed || verticalChange || (!current && !packed)) await restore()
  else if(old.fault && !state.fault) note()
}
async function configure(name,value) {
  if(!connected || uploading || writes) return
  writes++
  revision++
  note()
  update()
  try {
    await request('mode',name+'='+value)
    const next=await (await request('status')).json()
    epochAt=performance.now()
    const previous=state
    state=next
    await reconcileMedia(previous,revision)
    if(name==='time') note('Uhrzeit übernommen.')
    if(name==='city') note(value?'Ort gespeichert.':'Ort entfernt.')
  } catch(e) {note(e.message,true)}
  finally {writes--;update()}
}
for(const id of ['modes','twelve','utc','style']) buttons(id).forEach((el,i)=>el.onclick=()=>{
  const k=id==='modes'?'mode':id
  const value=k==='mode'?Number(el.dataset.mode):i
  if(state[k]!==value) configure(k,value)
})
$('seconds').onclick=()=>configure('seconds',1-state.seconds)
$('sync').onclick=()=>configure('time',Math.floor(Date.now()/1000))
$('location').onsubmit=e=>{
  e.preventDefault()
  const city=$('city').value.trim()
  if(city.length<2 || new TextEncoder().encode(city).length>40) return note('Bitte einen Ort mit 2 bis 40 Bytes eingeben.',true)
  configure('city',city)
}
$('clearCity').onclick=()=>configure('city','')
$('refreshWeather').onclick=()=>configure('refresh',1)
$('connect').onclick=()=>$('settings').showModal()
setInterval(()=>drawFace(),100)
function update() {
  const busy=uploading || writes>0
  updateModes(busy)
  $('power').setAttribute('aria-checked',!!state.power)
  $('invert').setAttribute('aria-checked',!!state.invert)
  $('playText').textContent=state.paused?'Fortsetzen':'Pause'
  icon($('pauseIcon'),state.paused?'play':'pause')
  for(const id of ['brightness','speed']) {
    if (!$(id).matches(':active')) $(id).value=state[id]
    slider(id)
  }
  for(const id of ['rotation','fit']) buttons(id).forEach((el,i)=>{
    el.setAttribute('aria-pressed',i===(id==='rotation'?state.rotation:mode))
    el.disabled=busy || (id==='rotation' ? !connected : !source)
  })
  for(const id of ['power','invert','pause','speed','brightness','network']) $(id).disabled=!connected || busy
  $('drop').disabled=$('cancel').disabled=uploading
  $('cancel').hidden=!source || source===demo
  $('forget').hidden=!state.station
  $('station').textContent=state.lan || (state.station?'Suche …':'Aus')
  $('ap').textContent=state.ip || '192.168.4.1'
  $('address').textContent='CYD-Display   ·   '+$('ap').textContent
  $('resolution').textContent=vertical()?'240 × 320 px':'320 × 240 px'
  const pending=source && packed ? packed.length : 0
  const tooBig=pending>state.limit
  $('storage').textContent=state.sd?'microSD':'Flash'
  $('free').textContent=state.total?bytes(state.total-state.used)+' frei':''
  $('used').textContent=state.total?bytes(state.used)+' von '+bytes(state.total):'LittleFS'
  $('pending').textContent=pending?'Upload '+bytes(pending):''
  $('usage').style.width=state.total?100*state.used/state.total+'%':'0'
  $('incoming').style.width=state.total?Math.min(100-state.used/state.total*100,100*pending/state.total)+'%':'0'
  $('send').disabled=!pending || !connected || busy || preparing || tooBig
  if(!uploading) $('sendText').textContent=preparing?'Optimiere …':tooBig?'Zu wenig Speicher':!source && current?'Bereits auf dem Display':'Auf Display senden'
  if (state.mode) return
  if (tooBig) note('Neben der aktuellen Datei stehen '+bytes(state.limit)+' für den Upload zur Verfügung.',true)
  else if (connected && !state.total) note('Kein Speicher verfügbar.',true)
  else if (state.fault && !source) note('Die gespeicherte Datei ist nicht lesbar.',true)
}
function show(data) {
  clearTimeout(timer)
  const player=preview(data,$('screen'),vertical())
  if (!source) mode=player.mode
  $('filename').textContent=source===demo?'Testmotiv · Abendrot':source?.name || 'Auf dem Display · '+kinds[player.kind]+(state.sd?(state.onCard?' · SD':' · Flash'):'')
  $('filesize').textContent=(player.count>1?player.count+' Frames · ':'')+bytes(source?.size||data.length)
  function tick(first=false) {
    try {
      const delay=first || !state.paused ? player.next()*100/state.speed : 60
      if (player.count>1 && !state.mode) timer=setTimeout(tick,Math.max(10,delay))
    } catch (e) { note(e.message,true) }
  }
  tick(true)
}
async function select(file) {
  if(uploading) return
  const token=++generation
  note()
  source=file
  packed=null
  preparing=true
  update()
  try {
    const data=await encode(source,mode,vertical(),()=>token===generation)
    if(token!==generation || !data) return
    packed=data
    show(data)
  } catch(e) {
    if(token!==generation) return
    source=null
    if(current) show(current)
    else if(file!==demo) await select(demo)
    note(e.message,true)
  } finally { if(token===generation) { preparing=false; update() } }
}
async function restore() {
  ++generation
  preparing=false
  source=null
  packed=null
  note()
  if(current) {show(current); update()}
  else await select(demo)
}
async function refresh(force=false) {
  if(refreshing || uploading || writes || (!force && $('login').open)) return
  refreshing=true
  const started=revision
  try {
    const next=await (await request('status')).json()
    if (writes || uploading || started!==revision) return
    if(next.epoch===0) {
      const now=Math.floor(Date.now()/1000)
      await request('mode','time='+now)
      next.epoch=now
    }
    if (writes || uploading || started!==revision) return
    epochAt=performance.now()
    const old=state
    state=next
    $('login').close()
    $('access').value=''
    await reconcileMedia(old,started)
    if(started!==revision || uploading) return
    status(true)
  } catch(e) {
    status(false)
    if(!source && !current) await select(demo)
    if(!$('login').open) note('Keine Verbindung. Prüfe das WLAN CYD-Display.',true)
  } finally { refreshing=false }
}
async function setting(id,n) {
  if (state[id]===n || writes || uploading) return
  const prev=state[id]
  writes++
  revision++
  state[id]=n
  note()
  update()
  try {
    await request('settings',id+'='+n)
    if(id==='rotation' && !state.mode) {
      if(source) await select(source)
      else if(current) show(current)
    }
  } catch(e) { state[id]=prev; note(e.message,true) }
  finally { writes--; update() }
}
for(const id of ['brightness','speed']) {
  $(id).oninput=()=>slider(id)
  $(id).onchange=()=>setting(id,Number($(id).value))
}
for(const id of ['power','invert','paused']) $(id==='paused'?'pause':id).onclick=()=>setting(id,1-state[id])
buttons('rotation').forEach((el,i)=>el.onclick=()=>setting('rotation',i))
buttons('fit').forEach((el,i)=>el.onclick=()=>{mode=i;select(source)})
$('drop').onclick=()=>$('file').click()
$('file').onchange=e=>{if(e.target.files.length) select(e.target.files[0]);e.target.value=''}
$('cancel').onclick=restore
for(const type of ['dragenter','dragover','dragleave','drop']) document.addEventListener(type,e=>{
  e.preventDefault()
  $('drop').classList.toggle('over',type==='dragenter'||type==='dragover')
  if(type==='drop' && !state.mode && e.dataTransfer.files.length) select(e.dataTransfer.files[0])
})
$('zoom').onclick=()=>{$('stage').classList.add('big');$('shrink').focus()}
$('shrink').onclick=()=>$('stage').classList.remove('big')
document.addEventListener('keydown',e=>{if(e.key==='Escape') $('shrink').click()})
$('network').onclick=()=>$('settings').showModal()
$('close').onclick=()=>$('settings').close()
$('auth').onsubmit=e=>{e.preventDefault();key=$('access').value;refresh(true)}
async function wifi(body) {
  note('Speichere …',false,'wifiFeedback')
  try {
    await request('wifi',body)
    $('wifi').reset()
    note(body==='-'?'Heimnetz entfernt.':'Gespeichert. Die Verbindung kann kurz aussetzen.',false,'wifiFeedback')
    setTimeout(refresh,2500)
  } catch(e) { note(e.message,true,'wifiFeedback') }
}
$('wifi').onsubmit=e=>{e.preventDefault();wifi($('ssid').value+'\n'+$('key').value)}
$('forget').onclick=()=>wifi('-')

function send(data) {
  return new Promise((resolve,reject)=>{
    const xhr=new XMLHttpRequest()
    xhr.open('POST','/api/media')
    xhr.timeout=510000
    for (const [k,v] of Object.entries(headers())) xhr.setRequestHeader(k,v)
    xhr.setRequestHeader('Content-Type','application/octet-stream')
    xhr.upload.onprogress=e=>{
      const n=Math.floor(100*e.loaded/data.length)
      $('progress').value=n
      $('sendText').textContent=n===100?'Prüfe Datei …':'Übertrage · '+n+' %'
    }
    xhr.onload=()=>xhr.status===200?resolve():reject(Error(xhr.responseText||'Upload fehlgeschlagen.'))
    xhr.onerror=xhr.ontimeout=()=>reject(Error('Verbindung unterbrochen. Bitte Gerät prüfen.'))
    xhr.send(data)
  })
}
$('send').onclick=async()=>{
  if (!packed || uploading) return
  uploading=true
  $('progress').hidden=false
  $('progress').value=0
  $('sendText').textContent='Prüfe Speicher …'
  note();update()
  try {
    const s=await (await request('status')).json()
    if (s.mode) throw Error('Bitte zuerst den Medienmodus auswählen.')
    if (s.limit<packed.length) throw Error('Zu wenig Platz für die temporäre Datei.')
    if (s.rotation!==state.rotation) throw Error('Rotation wurde geändert. Bitte nochmals senden.')
    await send(packed)
    current=packed
    packed=source=null
    state.crc=new DataView(current.buffer).getUint32(4,true)
    state.size=current.length
    state.onCard=state.sd
    show(current)
    note(state.power?'Erfolgreich auf dem Display gespeichert.':'Gespeichert. Das Display ist ausgeschaltet.')
  } catch(e) { note(e.message,true) }
  finally { uploading=false; $('progress').hidden=true; update(); refresh() }
}
refresh()
let lastRefresh=performance.now()
setInterval(()=>{
  if(!document.hidden && performance.now()-lastRefresh >= (state.mode===2 && state.weather.state===3?1800:6800)) {
    lastRefresh=performance.now()
    refresh()
  }
},500)
