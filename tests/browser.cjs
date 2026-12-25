// Run from the project root after tests/fixtures.sh.
const { chromium }=require('playwright')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const out='.test-output/'
async function test(){
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM,chromiumSandbox:true})
  try {
    let medium=null, downloads=0, writes=[], errors=[], wifi=[], locked=false
    const page=await browser.newPage({viewport:{width:1440,height:920}})
    page.on('pageerror',err=>{errors.push(err);console.error(err)})
    const state={mode:0,epoch:0,seconds:1,city:'',twelve:0,utc:0,ntp:0,weather:{state:0,stamp:0},size:0,crc:0,total:2752512,used:8192,limit:2678784,power:1,brightness:80,rotation:0,paused:0,speed:100,invert:0,ip:'192.168.4.1'}
    state.style=0
    let tiles=0
    await page.route('**/*',async route=>{
      const r=route.request(), path=new URL(r.url()).pathname
      assert.equal(new URL(r.url()).hostname,'192.168.4.1')
      if(path==='/signs.bin') tiles++
      if (!path.startsWith('/api/')) return route.fulfill({path:'web/'+(path==='/'?'index.html':path.slice(1))})
      assert.equal(r.headers()['x-cyd'],'1')
      if(locked && r.headers()['x-cyd-key']!=='test-password') return route.fulfill({status:401,body:'Gesperrt'})
      if(path==='/api/status') return route.fulfill({json:state})
      if(path==='/api/media' && r.method()==='GET') {downloads++;return route.fulfill({body:medium})}
      const data=r.postDataBuffer()
      if(path==='/api/mode'){
        const [k,v]=data.toString().split('=')
        if(k==='time')state.epoch=Number(v)
        else if(k==='city') {
          state.city=v
          state.weather=v?{state:1,stamp:0}:{state:0,stamp:0}
        } else if(k==='refresh'){
          state.weather={place:'Berlin, DE',state:4,stamp:1798071300,temp:57,code:61,humidity:88,wind:15,day:0}
        } else state[k]=Number(v)
      }
      if(path==='/api/wifi') wifi.push(data.toString())
      if(path==='/api/settings') {const [k,v]=data.toString().split('=');state[k]=+v;writes.push(k)}
      if(path==='/api/media') {
        medium=data;state.crc=data.readUInt32LE(4);state.size=data.length
        fs.writeFileSync(out+(state.sd?'sd.cyd':'upload.cyd'),data)
      }
      return route.fulfill({body:'OK'})
    })
    await page.goto('http://192.168.4.1/')
    page.setDefaultTimeout(5000)
    await page.waitForSelector('#send:enabled')
    await page.evaluate(()=>document.fonts.ready)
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
    assert.equal(await page.locator('#modes button').count(),3)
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
    assert(await page.isHidden('#styleRow'))
    await page.fill('#city','Berlin')
    await page.click('#saveCity')
    await page.waitForSelector('#clearCity:visible')
    assert((await page.textContent('#weatherState')).includes('Heimnetz'))
    state.lan='192.168.0.10'
    await page.click('#sync')
    await page.click('#refreshWeather')
    await page.waitForFunction(()=>document.querySelector('#weatherState').textContent==='Wetterdaten geladen.')
    await page.screenshot({path:out+'weather.png',fullPage:true,animations:'disabled'})
    for(const i of [2,3,0]){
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
    await page.reload()
    await page.waitForSelector('#login[open]')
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
    assert.deepEqual(errors,[])
    console.log('Browser integration PASS, upload bytes',medium.length)
  } finally {await browser.close()}
}
test().catch(err=>{console.error(err);process.exitCode=1})
