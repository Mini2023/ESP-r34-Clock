import {paint,loadSigns,countdown} from './faces.js'
import {encode,preview} from './codec.js'

const $=id=>document.getElementById(id)
// The fragment is local to the browser. Remove it before the user bookmarks or shares the URL.
function takeCode(){
  const pin=/^#([0-9]{6})$/.exec(location.hash)?.[1]
  if(pin)history.replaceState(null,'',location.pathname)
  return pin
}
const incoming=takeCode()
const paths={
  music:'M9 17V5l12-2v12M9 17a3.5 3 0 1 1-7 0 3.5 3 0 0 1 7 0M21 15a3.5 3 0 1 1-7 0 3.5 3 0 0 1 7 0',
  previous:'M5 5v14M19 5 8 12l11 7Z',
  next:'M19 5v14M5 5l11 7-11 7Z',
  moon:'M21 13A9 9 0 1 1 11 3a7 7 0 0 0 10 10ZM17 3v5m-2.5-2.5h5',
  timer:'M20 14a8 8 0 1 1-16 0 8 8 0 1 1 16 0M10 2h4m-2 0v4m0 8 3-4m3-2 2-2',
  counter:'M4 20v-6m6 6V7m6 13V10m5 10V3',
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
let state={mode:0,style:0,pack:0,showStamp:1,metric:0,fahrenheit:0,rotation:0,brightness:80,power:1,speed:100,paused:0,invert:0}
let source=null, packed=null, current=null, mode=0, generation=0, timer
let connected=false, uploading=false, refreshing=false, preparing=false, writes=0, signingIn=false
const headers=()=>({'X-CYD':'1'})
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
    $('settings').close()
    if (!$('login').open) $('login').showModal()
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
  else if(id==='speed') $('speedValue').value=(n/100).toLocaleString('de',{minimumFractionDigits:1,maximumFractionDigits:2})+'×'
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
let shownSource,shownMinutes
const sourceHints=[
  '',
  'Öffentliches Repository im Format Name/Projekt. Das Display fragt GitHub alle zwei Minuten ab.',
  'Der Preis für 1 BTC kommt jede Minute von mempool.space und wird in ganzen Einheiten angezeigt.',
  'YouTube Data API v3 · @Handle oder Kanal-ID. YouTube rundet öffentliche Abozahlen ab. Abruf jede Minute.',
  'Twitch Helix · Numerische Kanal-ID, Client-ID und passendes User Access Token ohne „Bearer“. Abruf jede Minute.'
]
const counterMessages=['Wähle eine Quelle aus.','Offline. Verbinde das Gerät mit deinem Heimnetz.',
  'Die Uhrzeit fehlt für HTTPS.','Warte auf Aktualisierung …','Zuletzt geladen','Nicht gefunden.',
  'Abruf fehlgeschlagen. Prüfe Quelle, Internet und ggf. Zugangsdaten.','Zu wenig Speicher.']
function providerFields() {
  const id=+$('provider').value, saved=state.counter
  $('targetRow').hidden=id===2
  $('currencyRow').hidden=id!==2
  $('clientRow').hidden=id!==4
  $('secretRow').hidden=id<3
  $('target').required=id!==2
  $('clientId').required=id===4
  $('secret').required=id>=3
  $('targetLabel').textContent=['','Repository','','Kanal','Broadcaster-ID'][id]
  $('target').placeholder=['','octocat/Hello-World','','@Kanalname','123456'][id]
  $('target').value=id!==2 && saved?.source===id?saved.target:''
  $('currency').value=saved?.source===2?saved.target:'EUR'
  $('secretLabel').textContent=id===3?'YouTube API-Key':'User Access Token'
  $('clientId').value=$('secret').value=''
  $('sourceHint').textContent=sourceHints[id]+(id>=3?' Nur über das Geräte-WLAN einrichten. HTTP und Gerätespeicher sind unverschlüsselt.':'')
}
function timerLabels(elapsed) {
  const timer=state.timer,{phase,seconds}=countdown(timer,elapsed)
  const pad=n=>String(n).padStart(2,'0')
  const txt=pad(Math.floor(seconds/60))+':'+pad(seconds%60)
  if($('remaining').value===txt && $('toggleTimer').dataset.phase===String(phase) &&
     $('toggleTimer').dataset.rest===String(timer.break))return
  $('remaining').value=txt
  $('toggleTimer').dataset.phase=phase
  $('toggleTimer').dataset.rest=timer.break
  $('toggleTimer').textContent=['Fokus starten','Pause','Fortsetzen',timer.break?'Fokus starten':'Pause starten'][phase]
  $('timerHint').textContent=['Die Uhr zählt auch in anderen Modi weiter. Nach dem Fokus startest du die Erholung selbst.',
    'Änderungen an der Dauer gelten ab der nächsten Phase.','Die verbleibende Zeit bleibt erhalten.',
    timer.break?'Erholung beendet. Bereit für die nächste Runde?':'Fokus geschafft! Zeit für eine Pause.'][phase]
}
let coverVersion=0, coverImage=null, loadingArt=0
async function getCover(version){
  loadingArt=version
  try {
    const response=await request('spotify')
    const data=new DataView(await response.arrayBuffer())
    if(data.byteLength!==8192 || +response.headers.get('X-CYD-Art')!==version ||
       !state.cover || state.mode!==7 || state.spotify.art!==version)return
    const canvas=document.createElement('canvas')
    canvas.width=canvas.height=64
    const ctx=canvas.getContext('2d'), pixels=ctx.createImageData(64,64)
    for(let i=0;i<4096;i++){
      const c=data.getUint16(i*2,true)
      pixels.data.set([(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31,255],i*4)
    }
    ctx.putImageData(pixels,0,0)
    coverImage=canvas
    coverVersion=version
    state.artwork=canvas
    drawFace(true)
  } catch { /* Leave the animated cast visible and retry on the next status. */ }
  finally {loadingArt=0}
}
function cancelMusic(){
  $('musicStart').hidden=false
  $('musicFinish').hidden=true
  $('authorize').removeAttribute('href')
  $('musicCallback').value=''
  note('',false,'musicError')
}
function musicControls(disabled){
  const active=state.mode===7
  $('spotifyCard').hidden=!active
  const p=state.spotify, art=active && state.cover && p.art
  if(!art || art!==coverVersion){coverVersion=0;coverImage=null}
  state.artwork=coverImage
  if(art && !coverImage && !loadingArt && connected)getCover(art)
  if(!active){cancelMusic();return}
  const playing=p.playing, ready=p.state===5
  $('cover').disabled=disabled
  $('cover').setAttribute('aria-checked',!!state.cover)
  $('musicState').value=ready?(p.busy?'Sende …':playing?'Wiedergabe':'Pausiert'):p.linked?'Verbunden':''
  $('musicTrack').hidden=!ready
  $('musicTitle').textContent=p.names[0]
  $('musicArtist').textContent=p.names[1]
  $('openTrack').href='https://open.spotify.com/'+(p.id?'track/'+p.id:'')
  icon($('playIcon'),playing?'pause':'play')
  $('playIcon').parentElement.setAttribute('aria-label',playing?'Pause':'Fortsetzen')
  buttons('transport').forEach((el,i)=>el.disabled=disabled || !(p.allowed&(1<<i)))
  const hints=['Nach der Einrichtung steuert das CYD dein aktives Gerät direkt über WLAN.',
    'Verbinde das CYD mit einem WLAN mit Internetzugang.','Die Uhrzeit fehlt für HTTPS.',
    'Verbindung zu Spotify wird hergestellt …','Starte Musik in Spotify auf deinem Handy, Computer oder Lautsprecher.',
    !p.busy && p.allowed!==7?'Spotify hat einzelne Tasten für diese Wiedergabe gesperrt.':'',
    'Spotify verweigert den Zugriff. Prüfe Premium, App-Zugriff und Wiedergabegerät.',
    'Spotify begrenzt die Anfragen. Bitte warte auf die nächste Aktualisierung.',
    'Keine Antwort von Spotify. Prüfe WLAN und Uhrzeit.',
    p.linked?'Die Anmeldung ist abgelaufen. Trenne die Verbindung und melde dich erneut an.':'Die Anmeldung ist fehlgeschlagen. Bitte versuche es erneut.',
    'Die Verbindung konnte nicht gespeichert werden.','Zu wenig Arbeitsspeicher.']
  const asleep=!state.power && p.linked && (p.state===3 || ready)
  note(asleep?'Schalte das Display ein, um die Wiedergabe zu steuern.':hints[p.state],p.state>5,'musicHint')
  $('musicSetup').hidden=!!p.linked || !!p.busy || !state.lan
  $('musicWifi').hidden=!!state.lan
  $('unlink').hidden=!p.linked && !p.busy
  for(const id of ['unlink','prepareLink','musicSave'])$(id).disabled=disabled
  if(p.linked && !$('musicFinish').hidden)cancelMusic()
}
async function authMusic(body){
  if(writes || !connected)return
  writes++
  revision++
  update()
  note('',false,'musicError')
  try {
    const result=await (await request('spotify',body)).text()
    if(body.startsWith('start=')){
      const url=new URL(result)
      if(url.origin!=='https://accounts.spotify.com' || url.pathname!=='/authorize')throw Error('Anmeldelink ungültig.')
      $('authorize').href=url.href
      $('musicFinish').hidden=false
      $('musicStart').hidden=true
      $('authorize').focus()
    }else{
      cancelMusic()
      $('musicClient').value=''
      state=await (await request('status')).json()
      epochAt=performance.now()
    }
  }catch(e){note(e.message,true,'musicError')}
  finally{writes--;update()}
}
$('musicStart').onsubmit=e=>{
  e.preventDefault()
  authMusic('start='+$('musicClient').value)
}
$('musicFinish').onsubmit=e=>{
  e.preventDefault()
  try{
    const url=new URL($('musicCallback').value.trim())
    const code=url.searchParams.get('code'), nonce=url.searchParams.get('state')
    if(url.origin+url.pathname!==$('redirectURI').textContent || !code || !nonce ||
       nonce!==new URL($('authorize').href).searchParams.get('state'))throw Error()
    $('musicCallback').value=''
    authMusic('finish='+nonce+'\n'+code)
  }catch{note('Bitte die vollständige Rückgabeadresse dieser Anmeldung einfügen.',true,'musicError')}
}
$('musicCancel').onclick=cancelMusic
$('musicWifi').onclick=()=>$('network').click()
$('unlink').onclick=()=>{
  if(confirm('Die Spotify-Anmeldung auf diesem CYD löschen?'))authMusic('disconnect')
}
$('cover').onclick=()=>configure('cover',1-state.cover)
buttons('transport').forEach((el,i)=>el.onclick=()=>configure('spotify',['previous','toggle','next'][i]))

function updateDesk(busy) {
  const library=!state.mode && !!state.sd, t=state.timer, c=state.counter
  $('library').hidden=!library
  $('timerCard').hidden=state.mode!==4
  $('counterCard').hidden=state.mode!==5
  if(state.mode!==5) $('secret').value=''
  $('usbCard').hidden=state.mode!==6
  const disabled=!connected||busy
  musicControls(disabled)
  for(const id of ['metric','pack']) {
    $(id).disabled=disabled
    $(id).value=state[id]
  }
  $('showStamp').disabled=disabled
  $('showStamp').setAttribute('aria-checked',!!state.showStamp)
  if(state.mode===4){
    const signature=t.focus+'-'+t.rest
    if(shownMinutes!==signature){
      shownMinutes=signature
      $('focus').value=t.focus
      $('rest').value=t.rest
      $('saveDuration').hidden=true
    }
    for(const id of ['toggleTimer','resetTimer','saveDuration','focus','rest']) $(id).disabled=disabled
  }else if(state.mode===5){
    const signature=c.source+'-'+c.target
    if(shownSource!==signature){
      shownSource=signature
      $('provider').value=c.source||1
      providerFields()
    }
    for(const el of $('counterSetup').elements) el.disabled=disabled
    const at=c.stamp?new Date(c.stamp*1000).toLocaleTimeString('de-DE',{timeZone:state.utc?'UTC':'Europe/Berlin'}):''
    note(counterMessages[c.state]+(at?' · '+c.value.toLocaleString('de-DE')+' um '+at:''),c.state>4,'counterState')
    $('clearCounter').hidden=$('refreshCounter').hidden=!c.source
    $('refreshCounter').disabled=disabled || !state.lan || c.state===3
    $('clearCounter').disabled=disabled
  }else if(state.mode===6){
    for(const id of ['cpu','gpu','ram']) $(id).value=state.usb.online&&state.usb[id]>=0?state.usb[id]+' %':'—'
    $('usbHint').textContent=!state.usb.online?'Warte auf Daten vom PC …':
      state.usb.gpu>=0?'PC sendet Daten.':'GPU ohne Messwert. Prüfe den Grafiktreiber und die Version des USB-Helfers.'
  }
  if(library) {
    const n=state.items||0
    $('itemCount').value=(state.item||0)+' / '+n
    if($('item').options.length!==n) $('item').replaceChildren(...Array.from({length:n},(_,i)=>new Option(i+1,i+1)))
    $('item').value=state.item
    $('cycle').value=state.cycle||0
    for(const id of ['item','prevItem','nextItem','cycle']) $(id).disabled=disabled || n<2 || preparing || (!!source && source!==demo)
  }
}
let previewPhase=null
buttons('daypart').forEach((el,i)=>el.onclick=()=>{
  previewPhase=i?i-1:null
  drawFace(true)
})
function drawFace(force=false) {
  if(!state.mode || document.hidden) return
  const now=performance.now(), elapsed=now-epochAt
  const t=state.epoch?state.epoch+Math.floor(elapsed/1000):0
  if(state.mode===4) timerLabels(elapsed)
  const token=state.mode+'-'+(state.seconds?t:Math.floor(t/60))
  if(state.mode>=2 || force || token!==lastPaint) {
    const thumbnails=force||token!==lastPaint
    lastPaint=token
    if(force){
      buttons('daypart').forEach((el,i)=>el.setAttribute('aria-pressed',i===(previewPhase??-1)+1))
      $('previewTitle').textContent=previewPhase===null?'Vorschau':'Hafen · '+buttons('daypart')[previewPhase+1].textContent
    }
    paint($('face'),previewPhase===null?state:{...state,harborPreview:previewPhase},t,now,elapsed)
    if(state.mode>=2 && thumbnails) {
      buttons('style').forEach((el,style)=>paint(el.querySelector('canvas'),{...state,rotation:0,style},t,now,elapsed))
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
  $('face').hidden=media
  $('timeCard').hidden=media || view>=4
  updateDesk(busy)
  $('weatherTools').hidden=$('weatherState').hidden=!weather
  $('clockTools').hidden=media
  $('dateRow').hidden=$('secondsRow').hidden=$('formatRow').hidden=view!==3
  $('date').setAttribute('aria-checked',!!state.date)
  $('date').disabled=!connected || busy
  $('harborControls').hidden=state.style!==7||media
  if($('harborControls').hidden){
    previewPhase=null
    $('previewTitle').textContent='Vorschau'
  }
  updateNight(busy)
  $('styleRow').hidden=media
  $('connect').hidden=!!state.lan || !weather
  $('connectCounter').hidden=!!state.lan
  $('seconds').setAttribute('aria-checked',!!state.seconds)
  for(const id of ['modes','twelve','utc','style','fahrenheit']) buttons(id).forEach((el,i)=>{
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
async function configure(name,value,before=[]) {
  if(!connected || uploading || writes) return
  writes++
  revision++
  note()
  update()
  try {
    for(const cmd of before) await request('mode',cmd)
    await request('mode',name+'='+value)
    if(name==='counter') {
      shownSource=undefined
      $('secret').value=$('clientId').value=''
    }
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
for(const id of ['modes','twelve','utc','style','fahrenheit']) buttons(id).forEach((el,i)=>el.onclick=()=>{
  const k=id==='modes'?'mode':id
  const value=k==='mode'?Number(el.dataset.mode):i
  if(state[k]!==value) configure(k,value)
})
$('provider').onchange=providerFields
$('counterSetup').onsubmit=e=>{
  e.preventDefault()
  const id=+$('provider').value
  const fields=[id,id===2?$('currency').value:$('target').value.trim()]
  if(id===4)fields.push($('clientId').value.trim())
  if(id>=3)fields.push($('secret').value.trim())
  configure('counter',fields.join('\n'))
}
$('refreshCounter').onclick=()=>configure('update',1)
$('clearCounter').onclick=()=>configure('counter',0)
function durations() {
  return ['focus','rest'].filter(id=>+$(id).value!==state.timer[id]).map(id=>id+'='+Number($(id).value))
}
$('pomodoro').oninput=()=>{$('saveDuration').hidden=!durations().length}
$('saveDuration').onclick=()=>{
  if(!$('pomodoro').reportValidity())return
  const changes=durations()
  if(!changes.length)return
  const [name,value]=changes.pop().split('=')
  configure(name,value,changes)
}
$('pomodoro').onsubmit=e=>{
  e.preventDefault()
  const phase=Number($('toggleTimer').dataset.phase)
  configure('timer',['start','pause','start','next'][phase],durations())
}
$('resetTimer').onclick=()=>configure('timer','reset')
$('prevItem').onclick=()=>configure('item','prev')
$('nextItem').onclick=()=>configure('item','next')
for(const id of ['item','cycle','pack','metric']) $(id).onchange=()=>configure(id,$(id).value)
$('showStamp').onclick=()=>configure('showStamp',1-state.showStamp)
$('date').onclick=()=>configure('date',state.date?0:1)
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
$('connectCounter').onclick=$('connect').onclick=()=>$('network').click()
$('guide').onclick=()=>$('help').showModal()
$('closeHelp').onclick=()=>$('help').close()
const slotText=i=>String(i>>2).padStart(2,'0')+':'+String(i%4*15).padStart(2,'0')
for(const id of ['nightStart','nightEnd']){
  for(let i=0;i<96;i++) $(id).add(new Option(slotText(i),i))
}
let nightEdit=null,setupDismissed=false
$('setupHome').onclick=()=>$('network').click()
$('later').onclick=()=>{setupDismissed=true;$('onboarding').hidden=true}
function updateNight(busy) {
  const saved=state.night
  $('evening').hidden=!saved
  if(!saved)return
  const n=nightEdit||saved
  const waiting=!state.epoch&&saved.enabled
  const active=saved.active||waiting
  const actual=Math.min(saved.level,state.brightness)
  $('nightState').value=waiting?'Warte auf Uhrzeit':active?'Aktiv · '+actual+' %':
    saved.enabled?slotText(saved.start)+' – '+slotText(saved.end):'Aus'
  $('nightEnabled').setAttribute('aria-checked',!!n.enabled)
  $('nightStart').value=n.start
  $('nightEnd').value=n.end
  $('nightLevel').value=n.level
  slider('nightLevel')
  $('nightLimit').value=n.level+' %'
  const from=n.start*100/96, to=n.end*100/96
  const a='#9eafff',b='#383b46'
  $('scheduleBar').style.background=n.start===n.end?b:n.start< n.end?
      'linear-gradient(90deg,'+b+' '+from+'%,'+a+' '+from+'% '+to+'%,'+b+' '+to+'%)':
      'linear-gradient(90deg,'+a+' '+to+'%,'+b+' '+to+'% '+from+'%,'+a+' '+from+'%)'
  $('scheduleBar').style.opacity=n.enabled?1:.45
  $('nightHint').textContent=n.start===n.end?'Start und Ende müssen verschieden sein.':
    'Von '+slotText(n.start)+' bis '+slotText(n.end)+' Uhr ('+(state.utc?'UTC':'Berlin')+') dimmt das Display sanft auf höchstens '+n.level+' %. Es schaltet sich dabei nie von selbst ein.'
  $('nightHint').classList.toggle('error',n.start===n.end)
  $('nightActions').hidden=!nightEdit
  for(const el of $('nightForm').elements)el.disabled=!connected||busy
  $('saveNight').disabled=!connected||busy||n.start===n.end
}
function editNight(values){
  nightEdit={...(nightEdit||state.night),...values}
  note('',false,'nightFeedback')
  updateNight(false)
}
$('nightEnabled').onclick=()=>editNight({enabled:1-(nightEdit||state.night).enabled})
$('nightStart').onchange=e=>editNight({start:+e.target.value})
$('nightEnd').onchange=e=>editNight({end:+e.target.value})
$('nightLevel').oninput=e=>editNight({level:+e.target.value})
$('undoNight').onclick=()=>{nightEdit=null;updateNight(false)}
$('nightForm').onsubmit=async e=>{
  e.preventDefault()
  const n=nightEdit
  if(!n||n.start===n.end||writes||uploading)return
  const fields=['enabled','start','end','level']
  await configure('night',fields.map(k=>n[k]).join(','))
  if(fields.every(k=>state.night[k]===n[k])){
    nightEdit=null
    updateNight(false)
    note('Zeitplan gespeichert.',false,'nightFeedback')
  }else note('Speichern fehlgeschlagen. Prüfe die Verbindung.',true,'nightFeedback')
}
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
  $('onboarding').hidden=setupDismissed||!connected||!state.direct||!!state.station||!!state.lan
  $('setupHome').disabled=busy
  $('forget').hidden=!state.station
  $('homeTitle').textContent=state.lan?'Im Heimnetz erreichbar':'Heimnetz'
  $('homeLink').hidden=!state.lan || !state.mdns
  $('station').textContent=state.lan || (state.station?'Verbinde …':'Noch nicht eingerichtet')
  if(state.lan) $('station').href='http://'+state.lan+'/'
  else $('station').removeAttribute('href')
  $('ap').textContent=state.ip || '192.168.4.1'
  $('address').textContent=(state.direct?'CYD-Display':'Heimnetz')+'   ·   '+location.hostname
  $('logout').hidden=!!state.direct
  $('ipLabel').hidden=!state.lan || !state.mdns
  $('package').disabled=!state.lan
  $('token').textContent=state.automation?'Schlüssel widerrufen':'Schlüssel erstellen'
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
  if(refreshing || uploading || writes || (!force && (signingIn || $('login').open))) return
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
    if(!$('login').open) note('Keine Verbindung. Prüfe die Adresse unter QR am Display.',true)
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
$('network').onclick=()=>{
  $('join').open=!state.lan
  $('assistant').open=false
  $('useIP').checked=location.hostname===state.lan
  $('settings').showModal()
}
$('close').onclick=()=>$('settings').close()
function hideSecret(){
  $('haSecret').value=''
  $('secretLine').hidden=true
  note('',false,'haFeedback')
}
$('settings').onclose=()=>{hideSecret();$('wifi').reset()}
$('assistant').ontoggle=()=>{if(!$('assistant').open)hideSecret()}
$('haSecret').onclick=()=>$('haSecret').select()
$('token').onclick=async()=>{
  const remove=!!state.automation
  if(remove && !confirm('Home Assistant den Zugriff entziehen?')) return
  $('token').disabled=true
  hideSecret()
  try {
    const value=await (await request('automation',remove?'remove':'create')).text()
    state.automation=remove?0:1
    if(!remove && $('settings').open && $('assistant').open){
      $('haSecret').value='cyd_dashboard_token: "'+value+'"'
      $('secretLine').hidden=false
      $('haSecret').select()
    }
    update()
  } catch(e){note(e.message,true,'haFeedback')}
  finally{$('token').disabled=false}
}
$('package').onclick=async()=>{
  try{
    const response=await fetch('/cyd.yaml')
    if(!response.ok)throw Error('Paket nicht verfügbar.')
    let data=await response.text()
    if($('useIP').checked || !state.mdns)data=data.replaceAll('cyd-display.local',state.lan)
    const a=document.createElement('a')
    a.href=URL.createObjectURL(new Blob([data],{type:'text/yaml'}))
    a.download='cyd.yaml'
    a.click()
    setTimeout(()=>URL.revokeObjectURL(a.href),30000)
  }catch(e){note(e.message,true,'haFeedback')}
}
async function logout(all){
  if(all && !confirm('Alle Browser im Heimnetz abmelden?'))return
  try{
    await request('session',all?'all':'logout')
    location.reload()
  }catch(e){note(e.message,true,'accountFeedback')}
}
$('logout').onclick=()=>logout(false)
$('revoke').onclick=()=>logout(true)
$('login').oncancel=e=>e.preventDefault()
async function login(value){
  if(signingIn)return
  signingIn=true
  note('',false,'authMessage')
  $('auth').querySelector('button').disabled=true
  try {
    await request('session','login='+value)
    await refresh(true)
    if($('login').open)note('Anmeldung prüfen. Sind Cookies erlaubt?',true,'authMessage')
  }catch(e){
    if(!$('login').open)$('login').showModal()
    note(e.message,true,'authMessage')
  }finally{
    $('access').value=''
    $('auth').querySelector('button').disabled=false
    signingIn=false
  }
}
$('auth').onsubmit=e=>{e.preventDefault();login($('access').value)}
window.addEventListener('hashchange',()=>{const pin=takeCode();if(pin)login(pin)})
async function wifi(body) {
  note('Speichere …',false,'wifiFeedback')
  try {
    await request('wifi',body)
    $('wifi').reset()
    setupDismissed=body!=='-'
    note(body==='-'?'Heimnetz entfernt.':'Gespeichert. Die Verbindung kann kurz aussetzen.',false,'wifiFeedback')
    setTimeout(refresh,2500)
  } catch(e) { note(e.message,true,'wifiFeedback') }
}
$('wifi').onsubmit=e=>{e.preventDefault();wifi($('ssid').value+'\n'+$('key').value)}
$('forget').onclick=()=>{if(confirm('Heimnetz und alle Zugänge entfernen?'))wifi('-')}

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
if(incoming)login(incoming)
else refresh()
let lastRefresh=performance.now()
setInterval(()=>{
  const pending=(state.mode===5 && state.counter.state===3) || (state.mode===2 && state.weather.state===3)
  const cycling=!state.mode && state.cycle && !state.paused && state.items>1
  const interval=state.mode===7?(state.spotify.busy?650:2000):state.mode===6?1200:(state.mode===4 || pending || cycling)?1800:6800
  if(!document.hidden && performance.now()-lastRefresh >= interval) {
    lastRefresh=performance.now()
    refresh()
  }
},500)
