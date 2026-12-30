// Run from the project root after tests/fixtures.sh.
const { chromium }=require('playwright')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const out='.test-output/'
async function test(){
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM,chromiumSandbox:true})
  try {
    let medium=null, downloads=0, writes=[], errors=[], wifi=[], locked=false
    // The device preference wins even when the browser itself is German.
    const page=await browser.newPage({viewport:{width:1440,height:920},locale:'de-DE'})
    page.on('pageerror',err=>{errors.push(err);console.error(err)})
    const state={lang:'en',mode:0,epoch:0,seconds:1,city:'',twelve:0,utc:0,ntp:0,weather:{state:0,stamp:0},size:0,crc:0,total:2752512,used:8192,limit:2678784,power:1,brightness:80,rotation:0,paused:0,speed:100,invert:0,ip:'192.168.4.1'}
    Object.assign(state,{style:0,pack:0,date:0,night:{enabled:0,start:88,end:28,level:4,active:0},direct:1,automation:0,mdns:0,showStamp:1,metric:0,fahrenheit:0,uptime:5000})
    const saved=[]
    Object.assign(state,{items:0,item:0,cycle:0,
      timer:{focus:25,rest:5,break:0,phase:0,ms:1500000,finish:0},
      counter:{source:0,target:'',value:0,state:0,stamp:0},
      usb:{online:1,cpu:4,ram:68,gpu:37}})
    const empty={linked:0,state:0,names:['',''],playing:0,art:0,allowed:0}
    const commands=[]
    state.cover=1
    state.spotify={...empty}
    let tiles=0,artRequests=0
    await page.route('**/*',async route=>{
      const r=route.request(), path=new URL(r.url()).pathname
      assert(['192.168.4.1','cyd-display.local'].includes(new URL(r.url()).hostname))
      if(path==='/atlas.bin'){tiles++;return route.fulfill({path:'.pio/build/cyd/generated/atlas.bin'})}
      if (!path.startsWith('/api/')) return route.fulfill({path:'web/'+(path==='/'?'index.html':path.slice(1))})
      assert.equal(r.headers()['x-cyd'],'1')
      assert(!r.headers()['x-cyd-key'])
      if(path==='/api/session'){
        const data=r.postData()
        if(['login=012345','login=test-password'].includes(data)){
          return route.fulfill({body:'OK',headers:{'Set-Cookie':'cyd=test; HttpOnly; SameSite=Strict; Path=/api'}})
        }
        if(['logout','all'].includes(data))return route.fulfill({body:'OK',headers:{'Set-Cookie':'cyd=; Max-Age=0; Path=/api'}})
        return route.fulfill({status:401,body:'Code abgelaufen'})
      }
      if(locked && (await r.allHeaders()).cookie!=='cyd=test') return route.fulfill({status:401,headers:{'Content-Language':state.lang},body:'Gesperrt'})
      if(path==='/api/automation'){
        state.automation=r.postData()==='create'?1:0
        return route.fulfill({body:state.automation?'abcd'.repeat(8):'OK'})
      }
      if(path==='/api/spotify'){
        if(r.method()==='GET'){
          artRequests++
          const body=Buffer.alloc(8192)
          for(let y=0;y<64;y++)for(let x=0;x<64;x++){
            const hill=43-Math.abs(x-32)/2+Math.sin(x/4)*3
            const color=y>hill?(y>48+Math.sin(x/6)*3?0x1949:0x50d0):
              (x-32)**2+(y-28)**2<180?0xff94:y>31?0xfd0b:y>21?0xfb90:y>11?0xcb12:0x6212
            body.writeUInt16LE(color,2*(64*y+x))
          }
          return route.fulfill({body,headers:{'X-CYD-Art':'1'}})
        }
        const body=r.postData()
        if(body==='start='+'a'.repeat(32))
          return route.fulfill({body:'https://accounts.spotify.com/authorize?state=nonce'})
        if(body==='disconnect') state.spotify={...empty}
        else {
          assert.equal(body,'finish=nonce\ndemo')
          state.spotify={linked:1,state:5,names:['Abendrot','Küstenlicht'],playing:1,art:1,
            duration:180000,position:64300,allowed:7,id:'A'.repeat(22)}
        }
        return route.fulfill({body:'OK'})
      }
      if(path==='/api/status') return route.fulfill({json:state})
      if(path==='/api/media' && r.method()==='GET') {downloads++;return route.fulfill({body:medium})}
      const data=r.postDataBuffer()
      if(path==='/api/mode'){
        const [k,v]=data.toString().split('=')
        if(k==='lang'){
          assert(['en','de'].includes(v))
          state.lang=v
        }else if(k==='spotify'){
          commands.push(v)
          if(v==='toggle')state.spotify.playing=1-state.spotify.playing
        }else if(k==='night') {
          const [enabled,start,end,level]=v.split(',').map(Number)
          state.night={enabled,start,end,level,active:0}
        }else if(k==='time')state.epoch=Number(v)
        else if(k==='city') {
          state.city=v
          state.weather=v?{state:1,stamp:0}:{state:0,stamp:0}
        } else if(k==='refresh'){
          state.weather={place:'Berlin, DE',state:4,stamp:1798071300,temp:57,code:61,humidity:88,wind:15,day:0}
        } else if(k==='timer'){
          const t=state.timer
          if(v==='next'){t.break=1-t.break;t.ms=(t.break?t.rest:t.focus)*60000;t.finish=0}
          if(v==='reset'){t.break=0;t.ms=t.focus*60000;t.finish=0}
          t.phase={start:1,pause:2,reset:0,next:1}[v]
        } else if(k==='focus'||k==='rest'){
          state.timer[k]=+v
          if(!state.timer.phase)state.timer.ms=state.timer.focus*60000
        } else if(k==='counter'){
          const [provider,target,...auth]=v.split('\n')
          const source=+provider
          if(source===3)assert.deepEqual(auth,['key123'])
          if(source===4)assert.deepEqual(auth,['client123','token123'])
          state.counter={source,target:target||'',value:[0,12563,50123,123000000,34509][source],state:source?4:0,stamp:source?state.epoch:0}
        } else if(k==='item'){
          state.item=v==='prev'?state.item===1?state.items:state.item-1:v==='next'?state.item%state.items+1:+v
          medium=saved[state.item-1]
          state.crc=medium.readUInt32LE(4);state.size=medium.length
        } else state[k]=Number(v)
      }
      if(path==='/api/wifi') wifi.push(data.toString())
      if(path==='/api/settings') {const [k,v]=data.toString().split('=');state[k]=+v;writes.push(k)}
      if(path==='/api/media') {
        if(state.sd){saved.push(data);state.onCard=1;state.item=state.items=saved.length}
        medium=data;state.crc=data.readUInt32LE(4);state.size=data.length
        fs.writeFileSync(out+(state.sd?(state.items===1?'sd.cyd':'sd-second.cyd'):'upload.cyd'),data)
      }
      return route.fulfill({body:'OK'})
    })
    await page.goto('http://192.168.4.1/')
    page.setDefaultTimeout(5000)
    await page.waitForSelector('#send:enabled')
    await page.evaluate(()=>document.fonts.ready)
    const language=async lang=>{
      await page.click('#lang button[lang="'+lang+'"]')
      await page.waitForSelector('#lang button[lang="'+lang+'"][aria-pressed=true]:enabled')
      assert.equal(state.lang,lang)
      assert.equal(await page.getAttribute('html','lang'),lang)
      assert(!await page.evaluate(()=>/\{[a-zA-Z]+\}|undefined/.test(document.body.innerHTML)))
    }
    assert.equal(await page.getAttribute('html','lang'),'en')
    assert.equal(await page.getAttribute('#lang button[lang="en"]','aria-pressed'),'true')
    assert.equal(await page.textContent('#sendText'),'Send to display')
    assert.equal(await page.getAttribute('#zoom','aria-label'),'Enlarge preview')
    await page.setViewportSize({width:320,height:844})
    assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth))
    await language('de')
    assert.equal(await page.textContent('#sendText'),'Auf Display senden')
    assert.equal(await page.textContent('#filename'),'Testmotiv · Abendrot')
    await page.reload()
    await page.waitForSelector('#lang button[lang="de"][aria-pressed=true]:enabled')
    assert.equal(await page.getAttribute('#zoom','aria-label'),'Vorschau vergrößern')
    await language('en')
    await page.reload()
    await page.waitForSelector('#lang button[lang="en"][aria-pressed=true]:enabled')
    assert.equal(await page.textContent('#sendText'),'Send to display')
    await language('de')
    await page.setViewportSize({width:1440,height:920})
    assert(await page.isVisible('#onboarding'))
    await page.click('#setupHome')
    await page.waitForSelector('#ssid:visible')
    await page.click('#close')
    await page.click('#later')
    assert(!await page.isVisible('#onboarding'))
    await page.screenshot({path:out+'desktop.png',fullPage:true,animations:'disabled'})
    for(const width of [390,320,830,1024]){
      await page.setViewportSize({width,height:844})
      assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),'overflow '+width)
      if(width===390) await page.screenshot({path:out+'mobile.png',fullPage:true,animations:'disabled'})
    }
    await page.setViewportSize({width:1200,height:900})
    const mode=async i=>{
      await page.click('button[data-mode="'+i+'"]')
      await page.waitForSelector('button[data-mode="'+i+'"][aria-pressed=true]:enabled')
    }
    assert(state.epoch>1704067200)
    assert.equal(await page.locator('#modes button').count(),7)
    assert.equal(tiles,0)
    await mode(3)
    await page.screenshot({path:out+'clock.png',fullPage:true,animations:'disabled'})
    await page.click('#seconds')
    await page.click('#utc button:last-child')
    await page.click('#twelve button:last-child')
    await page.waitForSelector('#sync:enabled')
    assert(!state.seconds && state.twelve===1 && state.utc===1)
    await page.click('#sync')
    await page.waitForSelector('#feedback:not([hidden])')
    assert.equal(tiles,1)
    assert(await page.isVisible('#styleRow'))
    const style=async i=>{
      const sel='#style button:nth-child('+(i+1)+')'
      await page.click(sel)
      await page.waitForSelector(sel+'[aria-pressed=true]:enabled')
      assert.equal(state.style,i)
    }
    await page.waitForFunction(()=>{
      const ctx=document.querySelector('#style button:nth-child(2) canvas').getContext('2d')
      return ctx.getImageData(35,42,1,1).data[0]!==170
    })
    await page.screenshot({path:out+'pixel.png',fullPage:true,animations:'disabled'})
    state.epoch=Date.UTC(2026,11,24,16,52,10)/1000
    await page.click('#twelve button:first-child')
    await style(3)
    const snapshot=()=>page.locator('#face').evaluate(c=>c.toDataURL())
    const before=await snapshot()
    await page.waitForFunction(prev=>document.querySelector('#face').toDataURL()!==prev,before)
    await page.screenshot({path:out+'blue-clock.png',fullPage:true,animations:'disabled'})
    assert.equal(await page.locator('#style button').count(),8)
    await style(7)
    await page.click('#date')
    await page.waitForSelector('#date[aria-checked=true]:enabled')
    const palettes=new Set()
    for(let i=2;i<=5;i++){
      await page.click('#daypart button:nth-child('+i+')')
      palettes.add(await page.locator('#face').evaluate(c=>c.getContext('2d').getImageData(0,0,1,1).data.join()))
    }
    assert.equal(palettes.size,4)
    assert.equal(state.style,7)
    await language('en')
    assert.equal(await page.textContent('#previewTitle'),'Harbor · Night')
    await language('de')
    await page.click('#daypart button:nth-child(4)')
    await page.click('#evening summary')
    await page.click('#nightEnabled')
    await page.selectOption('#nightEnd','88')
    assert(await page.isDisabled('#saveNight'))
    await page.selectOption('#nightEnd','29')
    await page.selectOption('#nightStart','90')
    await page.click('#saveNight')
    await page.waitForSelector('#nightActions[hidden]',{state:'attached'})
    assert.deepEqual(state.night,{enabled:1,start:90,end:29,level:4,active:0})
    await page.screenshot({path:out+'harbor.png',fullPage:true,animations:'disabled'})
    for(const width of [320,390,830]){
      await page.setViewportSize({width,height:844})
      assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),'Hafen overflow '+width)
      await page.evaluate(()=>window.scrollTo(0,0))
      await page.waitForTimeout(100)
      if(width===390)await page.screenshot({path:out+'harbor-mobile.png',fullPage:true,animations:'disabled'})
    }
    await page.setViewportSize({width:1200,height:900})
    await page.click('#nightEnabled')
    await page.click('#undoNight')
    assert.equal(await page.getAttribute('#nightEnabled','aria-checked'),'true')
    await page.click('#guide')
    await page.click('#closeHelp')
    await page.click('#evening summary')
    await page.click('#date')
    await page.waitForSelector('#date[aria-checked=false]:enabled')
    const pickPack=async pack=>{
      await page.selectOption('#pack',String(pack))
      await page.waitForSelector('#pack:enabled')
      assert.equal(state.pack,pack)
    }
    await style(4)
    await page.screenshot({path:out+'aurora.png',fullPage:true,animations:'disabled'})
    const guild=await snapshot()
    await pickPack(4)
    assert.notEqual(await snapshot(),guild)
    await style(5)
    await page.screenshot({path:out+'campus.png',fullPage:true,animations:'disabled'})
    await pickPack(3)
    await pickPack(5)
    await pickPack(0)
    await style(6)
    assert.deepEqual(await page.locator('#face').evaluate(c=>Array.from(c.getContext('2d').getImageData(0,0,1,1).data)),[255,255,255,255])
    await page.screenshot({path:out+'white.png',fullPage:true,animations:'disabled'})
    await style(2)
    await page.screenshot({path:out+'sakura.png',fullPage:true,animations:'disabled'})
    await style(1)
    await page.screenshot({path:out+'classic.png',fullPage:true,animations:'disabled'})
    assert.equal(tiles,1)
    await page.setViewportSize({width:360,height:850})
    await page.screenshot({path:out+'classic-mobile.png',fullPage:true,animations:'disabled'})
    await page.click('#rotation button:nth-child(2)')
    await page.waitForSelector('#rotation button:enabled')
    assert.equal(await page.getAttribute('#face','width'),'240')
    await page.setViewportSize({width:360,height:850})
    await page.screenshot({path:out+'classic-portrait.png',fullPage:true,animations:'disabled'})
    await style(0)
    await page.screenshot({path:out+'pixel-portrait.png',fullPage:true,animations:'disabled'})
    await style(1)
    await page.click('#rotation button:first-child')
    await mode(2)
    assert(await page.isVisible('#styleRow'))
    await style(5)
    await page.click('#fahrenheit button:last-child')
    await page.waitForSelector('#fahrenheit button:last-child[aria-pressed=true]:enabled')
    assert.equal(state.fahrenheit,1)
    await page.fill('#city','Berlin')
    await language('en')
    assert.equal(await page.inputValue('#city'),'Berlin')
    assert.equal(await page.textContent('#weatherState'),'Save a location to get weather updates.')
    await language('de')
    await page.click('#saveCity')
    await page.waitForSelector('#clearCity:visible')
    assert((await page.textContent('#weatherState')).includes('Heimnetz'))
    state.lan='192.168.0.10'
    await page.click('#sync')
    await page.click('#refreshWeather')
    await page.waitForFunction(()=>document.querySelector('#weatherState').textContent==='Wetterdaten geladen.')
    await page.click('#fahrenheit button:first-child')
    await page.waitForSelector('#fahrenheit button:first-child[aria-pressed=true]:enabled')
    assert.equal(state.fahrenheit,0)
    await page.screenshot({path:out+'weather.png',fullPage:true,animations:'disabled'})
    await mode(4)
    await page.fill('#focus','40')
    await page.fill('#rest','8')
    await page.click('#toggleTimer')
    await page.waitForSelector('#toggleTimer[data-phase="1"]:enabled')
    assert.equal(state.timer.focus,40)
    assert.equal(state.timer.rest,8)
    await page.click('#toggleTimer')
    await page.waitForSelector('#toggleTimer[data-phase="2"]:enabled')
    await page.click('#toggleTimer')
    await page.waitForSelector('#toggleTimer[data-phase="1"]:enabled')
    await page.setViewportSize({width:1200,height:890})
    await page.screenshot({path:out+'pomodoro.png',fullPage:true,animations:'disabled'})
    Object.assign(state.timer,{ms:0,phase:3,finish:2300})
    await style(4)
    await page.waitForSelector('#toggleTimer[data-phase="3"]:enabled')
    assert.equal(await page.textContent('#toggleTimer'),'Pause starten')
    await language('en')
    assert.equal(await page.textContent('#toggleTimer'),'Start break')
    await language('de')
    await page.screenshot({path:out+'finish.png',fullPage:true,animations:'disabled'})
    await page.click('#toggleTimer')
    await page.waitForSelector('#toggleTimer[data-rest="1"]:enabled')
    assert.equal(state.timer.ms,480000)
    await page.click('#resetTimer')
    await page.waitForSelector('#toggleTimer[data-phase="0"]:enabled')
    await style(1)
    await mode(5)
    for(const [id,target] of [[1,'octocat/Hello-World'],[2,'EUR'],[3,'@channel'],[4,'12345']]){
      await page.selectOption('#provider',String(id))
      if(id!==2)await page.fill('#target',target)
      if(id===4)await page.fill('#clientId','client123')
      if(id>=3)await page.fill('#secret',id===3?'key123':'token123')
      if(id===4){
        await language('en')
        assert.equal(await page.inputValue('#target'),target)
        assert.equal(await page.inputValue('#secret'),'token123')
        await language('de')
      }
      await page.click('#saveCounter')
      await page.waitForSelector('#saveCounter:enabled')
      assert.equal(state.counter.source,id)
      assert.equal(state.counter.target,target)
      assert.equal(await page.inputValue('#secret'),'')
      await page.screenshot({path:out+'counter-'+id+'.png',fullPage:true,animations:'disabled'})
    }
    await page.click('#showStamp')
    await page.waitForSelector('#showStamp[aria-checked=false]:enabled')
    assert.equal(state.showStamp,0)
    await page.click('#clearCounter')
    await page.waitForSelector('#clearCounter',{state:'hidden'})
    assert.equal(state.counter.source,0)
    await mode(6)
    await language('en')
    assert.equal(await page.textContent('#usbHint'),'Receiving PC data.')
    await language('de')
    assert.equal(await page.textContent('#cpu'),'4 %')
    assert.equal(await page.textContent('#ram'),'68 %')
    assert.equal(await page.textContent('#gpu'),'37 %')
    await style(6)
    await page.screenshot({path:out+'dual.png',fullPage:true,animations:'disabled'})
    const dual=await snapshot()
    await page.selectOption('#metric','1')
    await page.waitForSelector('#metric:enabled')
    assert.equal(state.metric,1)
    assert.notEqual(await snapshot(),dual)
    await page.screenshot({path:out+'ram.png',fullPage:true,animations:'disabled'})
    state.usb.gpu=-1
    await style(4)
    assert.equal(await page.textContent('#gpu'),'—')
    state.usb.cpu=state.usb.gpu=100
    await page.selectOption('#metric','0')
    await page.waitForSelector('#metric:enabled')
    assert.equal(await page.textContent('#gpu'),'100 %')
    await page.screenshot({path:out+'hundred.png',fullPage:true,animations:'disabled'})
    await style(1)
    await page.selectOption('#metric','2')
    await page.waitForSelector('#metric:enabled')
    assert.equal(state.metric,2)
    await page.screenshot({path:out+'usb.png',fullPage:true,animations:'disabled'})
    await mode(7)
    await style(7)
    assert(await page.isVisible('#musicStart'))
    await language('en')
    assert.equal(await page.textContent('#prepareLink'),'Prepare sign-in')
    await language('de')
    await page.fill('#musicClient','a'.repeat(32))
    await page.click('#prepareLink')
    await page.waitForSelector('#authorize:visible')
    assert((await page.getAttribute('#authorize','href')).startsWith('https://accounts.spotify.com/authorize?'))
    await page.fill('#musicCallback','http://127.0.0.1:43821/callback?code=demo&state=wrong')
    await page.click('#musicSave')
    assert(await page.isVisible('#musicError'))
    await page.fill('#musicCallback','http://127.0.0.1:43821/callback?code=demo&state=nonce')
    await page.click('#musicSave')
    await page.waitForSelector('#musicTrack:visible')
    await page.waitForFunction(()=>document.querySelector('#face').getContext('2d').getImageData(160,84,1,1).data[0]===255)
    assert.equal(await page.inputValue('#musicCallback'),'')
    assert.equal(await page.textContent('#musicTitle'),'Abendrot')
    assert.equal(artRequests,1)
    const capture=async name=>fs.writeFileSync(out+name+'.png',Buffer.from((await snapshot()).split(',')[1],'base64'))
    await capture('spotify-cover')
    await page.screenshot({path:out+'spotify-studio.png',fullPage:true,animations:'disabled'})
    for(const i of [1,2,0,1]){
      await page.click('#transport button:nth-child('+(i+1)+')')
      await page.waitForSelector('#transport button:enabled')
    }
    assert.deepEqual(commands,['toggle','next','previous','toggle'])
    await page.click('#cover')
    await page.waitForSelector('#cover[aria-checked=false]:enabled')
    assert.equal(state.cover,0)
    await capture('spotify-figures')
    state.spotify.allowed=2
    state.spotify.names[0]='<b>Über den Wolken</b> "Fernweh" und ein sehr langer Titel'
    await style(4)
    assert.equal(await page.locator('#musicTitle b').count(),0)
    assert(await page.isDisabled('#transport button:first-child'))
    assert(await page.isEnabled('#transport button:nth-child(2)'))
    assert.equal(artRequests,1)
    await page.click('#rotation button:nth-child(2)')
    await page.waitForSelector('#rotation button:enabled')
    await capture('spotify-portrait')
    await page.click('#cover')
    await page.waitForSelector('#cover[aria-checked=true]:enabled')
    await page.waitForFunction(()=>document.querySelector('#face').getContext('2d').getImageData(120,120,1,1).data[0]===255)
    await capture('spotify-portrait-cover')
    await page.click('#rotation button:first-child')
    await page.waitForSelector('#rotation button:enabled')
    assert.equal(artRequests,2)
    page.once('dialog',d=>d.accept())
    await page.click('#unlink')
    await page.waitForSelector('#musicStart:visible')
    assert.equal(state.spotify.linked,0)
    await style(1)
    for(const i of [2,3,4,5,6,7,0]){
      await mode(i)
      for(const width of [320,390,860,1024]){
        await page.setViewportSize({width,height:840})
        assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),'mode overflow '+i+' '+width)
      }
    }
    await mode(2)
    await page.click('#clearCity')
    await mode(0)
    assert.equal(state.city,'')
    writes=[]
    await page.setViewportSize({width:1200,height:900})
    await page.click('#network')
    if(!await page.isVisible('#ssid'))await page.click('#join summary')
    await page.fill('#ssid','test-wlan')
    await page.fill('#key','mock-1234')
    await page.click('#wifi .primary')
    await page.waitForFunction(()=>document.querySelector('#wifiFeedback').textContent.startsWith('Gespeichert'))
    assert.deepEqual(wifi,['test-wlan\nmock-1234'])
    await page.click('#close')
    await page.click('#zoom')
    await page.click('#shrink')
    const pick=async file=>{
      await page.setInputFiles('#file',out+file)
      await page.waitForFunction(f=>document.querySelector('#filename').textContent===f && !document.querySelector('#send').disabled,file)
    }
    for (const file of ['test.jpeg','test.png','interlaced.gif','disposal.gif','test.gif']) {
      await pick(file)
      const data=await page.evaluate(async raw=>{
        const {encode}=await import('/codec.js')
        return Array.from(await encode(new Blob([Uint8Array.from(atob(raw),c=>c.charCodeAt(0))]),0,false))
      },fs.readFileSync(out+file).toString('base64'))
      if (data) fs.writeFileSync(out+file+'.cyd',Buffer.from(data))
      console.log(file,await page.textContent('#filesize'))
    }
    const check=await page.evaluate(async files=>{
      const {gif,encode,preview}=await import('/codec.js')
      const data=Uint8Array.from(atob(files[0]),c=>c.charCodeAt(0))
      const results=[]
      for (const f of gif(data)) {
        const ctx=f.image.getContext('2d')
        results.push([f.delay,ctx.getImageData(10,10,1,1).data[0],ctx.getImageData(80,60,1,1).data[2]])
      }
      const original=Uint8Array.from(atob(files[1]),c=>c.charCodeAt(0))
      const file=new Blob([original])
      const bytes=await encode(file,0,false)
      const p=preview(bytes,document.createElement('canvas'),false)
      const times=Array.from({length:p.count+1},()=>p.next())
      let invalid=0
      for(const size of [0,5,20,original.length-1]){
        try {await encode(file.slice(0,size),0,false)} catch {invalid++}
      }
      const portrait=await encode(file,1,true)
      return {results,times,invalid,portrait:Array.from(portrait)}
    },['disposal.gif','test.gif'].map(f=>fs.readFileSync(out+f).toString('base64')))
    assert.deepEqual(check.results,[[5,255,0],[11,255,255],[8,255,0],[8,0,255]])
    assert.deepEqual(check.times,[180,...Array(7).fill(70),210,...Array(7).fill(70),180])
    assert.equal(check.invalid,4)
    fs.writeFileSync(out+'portrait.cyd',Buffer.from(check.portrait))
    for (const button of ['#pause','#power','#power','#pause','#rotation button:nth-child(2)','#fit button:nth-child(2)','#fit button:last-child','#rotation button:first-child','#fit button:first-child']) await page.click(button)
    await page.locator('#brightness').press('ArrowLeft')
    await page.waitForSelector('#speed:enabled')
    await page.locator('#speed').press('ArrowRight')
    await page.waitForSelector('#send:enabled')
    await page.click('#send')
    await page.waitForSelector('#feedback:not([hidden])')
    assert(medium?.length>0)
    assert.equal(medium.readUInt16LE(12),16)
    assert.deepEqual(writes,['paused','power','power','paused','rotation','rotation','brightness','speed'])
    await mode(3)
    downloads=0
    await page.reload()
    await page.waitForSelector('#modes button:first-child[aria-pressed=true]')
    await page.waitForSelector('#style button:nth-child(2)[aria-pressed=true]')
    assert.equal(downloads,0)
    await mode(0)
    assert.equal(downloads,1)
    await page.waitForFunction(()=>document.querySelector('#filename').textContent.includes('GIF'))
    await page.setInputFiles('#file',{name:'bad.png',mimeType:'image/png',buffer:Buffer.from('bad')})
    await page.waitForSelector('#feedback.error')
    assert.equal(await page.textContent('#filename'),'Auf dem Display · GIF')
    await page.evaluate(raw=>{
      const transfer=new DataTransfer()
      transfer.items.add(new File([Uint8Array.from(atob(raw),c=>c.charCodeAt(0))],'drop.png',{type:'image/png'}))
      document.querySelector('#drop').dispatchEvent(new DragEvent('drop',{bubbles:true,dataTransfer:transfer}))
    },fs.readFileSync(out+'test.png').toString('base64'))
    await page.waitForSelector('#send:enabled')
    assert.equal(await page.textContent('#filename'),'drop.png')
    state.limit=100
    await page.click('#send')
    await page.waitForSelector('#feedback.error')
    assert.equal(medium.readUInt16LE(12),16)
    state.limit=2500000
    locked=true
    Object.assign(state,{mdns:1,direct:0,station:1})
    await page.goto('http://cyd-display.local/#012345')
    await page.waitForSelector('.online')
    assert.equal(page.url(),'http://cyd-display.local/')
    assert.equal(await page.evaluate(()=>document.cookie),'')
    await page.reload()
    await page.waitForSelector('.online')
    await page.setViewportSize({width:390,height:844})
    await page.click('#network')
    await page.click('#assistant summary')
    await page.screenshot({path:out+'home.png'})
    assert.equal(await page.getAttribute('#station','href'),'http://192.168.0.10/')
    await page.click('#token')
    await page.waitForSelector('#haSecret:visible')
    assert.equal(await page.inputValue('#haSecret'),'cyd_dashboard_token: "'+'abcd'.repeat(8)+'"')
    await page.check('#useIP')
    const downloaded=page.waitForEvent('download')
    await page.click('#package')
    const yaml=fs.readFileSync(await (await downloaded).path(),'utf8')
    assert(yaml.includes('http://192.168.0.10/api/status') && !yaml.includes('abcd') && !yaml.includes('cyd-display.local'))
    await page.click('#close')
    await page.waitForFunction(()=>!document.querySelector('#haSecret').value)
    await page.setViewportSize({width:320,height:600})
    await page.click('#network')
    await page.click('#assistant summary')
    assert(await page.evaluate(()=>{const el=document.querySelector('#settings');return el.scrollWidth===el.clientWidth}))
    page.once('dialog',dialog=>dialog.accept())
    await page.click('#token')
    await page.waitForFunction(()=>document.querySelector('#token').textContent==='Schlüssel erstellen')
    assert.equal(state.automation,0)
    await page.click('#logout')
    await page.waitForSelector('#login[open]')
    assert.equal(await page.textContent('#auth button'),'Anmelden')
    await page.screenshot({path:out+'login.png'})
    await page.fill('#access','123456')
    await page.click('#auth button')
    await page.waitForSelector('#authMessage.error')
    await page.setViewportSize({width:1200,height:900})
    await page.fill('#access','test-password')
    await page.click('#auth button')
    await page.waitForSelector('.online')
    Object.assign(state,{sd:1,total:15934128128,limit:33554432,used:32768})
    locked=false
    await page.reload()
    await page.waitForFunction(()=>document.querySelector('#storage').textContent==='microSD')
    assert((await page.textContent('#free')).includes('GiB'))
    await pick('sd.gif')
    await page.click('#send')
    await page.waitForFunction(()=>document.querySelector('#feedback').textContent.includes('Erfolgreich'))
    assert(medium.length>0x2a0000 && medium.readUInt16LE(12)===24)
    await pick('test.gif')
    await page.click('#send')
    await page.waitForSelector('#prevItem:enabled')
    assert.equal(state.items,2)
    await page.click('#nextItem')
    await page.waitForSelector('#nextItem:enabled')
    assert.equal(state.item,1)
    await page.click('#prevItem')
    await page.waitForSelector('#prevItem:enabled')
    assert.equal(state.item,2)
    await page.selectOption('#cycle','30')
    await page.waitForSelector('#cycle:enabled')
    assert.equal(state.cycle,30)
    await page.screenshot({path:out+'library.png',fullPage:true,animations:'disabled'})
    await page.setViewportSize({width:320,height:820})
    assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),'library overflow')
    assert.deepEqual(errors,[])
    console.log('Browser integration PASS, upload bytes',medium.length)
  } finally {await browser.close()}
}
test().catch(err=>{console.error(err);process.exitCode=1})
