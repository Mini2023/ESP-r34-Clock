// CYD1. All words are little endian. Bytes 4..7 contain the CRC of bytes 8..end.
const requireValid = condition => {
  if (!condition) throw Error('Die Bilddatei ist beschädigt oder wird nicht unterstützt.')
}
const limit = (w,h,max) => {
  requireValid(w && h)
  if (w*h > max || Math.max(w,h)>8192) throw Error('Die Auflösung der Quelldatei ist zu hoch.')
}
export function crc32(bytes) {
  let crc = -1
  for (const byte of bytes) {
    crc ^= byte
    for (let j=0;j<8;j++) crc = (crc>>>1) ^ ((crc&1) ? 0xedb88320 : 0)
  }
  return ~crc >>> 0
}

function reader(bytes) {
  let p = 0
  function take(n) {
    requireValid(n>=0 && p+n <= bytes.length)
    p+=n
    return bytes.subarray(p-n,p)
  }
  function byte() {
    requireValid(p<bytes.length)
    return bytes[p++]
  }
  const word = () => byte() + byte()*256
  const dword = () => word() + word()*65536
  return {take,byte,word,dword,done:()=>p===bytes.length}
}

function surface(w,h) {
  const canvas = document.createElement('canvas')
  canvas.width=w
  canvas.height=h
  return canvas.getContext('2d',{willReadFrequently:true})
}

// GIF sub-blocks form one continuous LSB-first LZW stream. Limit the
// dictionary, the output length and the stack even for malformed codes.
function lzw(data, minimum, size) {
  requireValid(minimum>=2 && minimum<=8)
  const clear=1<<minimum, end=clear+1
  const prefix=new Uint16Array(4096), suffix=new Uint8Array(4096)
  const stack=new Uint8Array(4097), pixels=new Uint8Array(size)
  let bits=minimum+1, next=end+1, last=-1, first=0, p=0, out=0
  for (;;) {
    requireValid(p+bits<=data.length*8)
    const i=p>>>3
    const code=((data[i] | data[i+1]<<8 | data[i+2]<<16) >>> (p&7)) & ((1<<bits)-1)
    p+=bits
    if (code===end) break
    if (code===clear) { bits=minimum+1; next=end+1; last=-1; continue }
    requireValid(code<=next && (last>=0 || code<clear))
    let c=code, count=0
    if (c===next) { stack[count++]=first; c=last }
    while (c>=clear) {
      requireValid(c>end && c<next && count<4096)
      stack[count++]=suffix[c]
      c=prefix[c]
    }
    first=c
    stack[count++]=first
    requireValid(out+count<=size)
    while (count) pixels[out++]=stack[--count]
    if (last>=0 && next<4096) {
      prefix[next]=last
      suffix[next++]=first
      if (next===(1<<bits) && bits<12) bits++
    }
    last=code
  }
  requireValid(out===size)
  return pixels
}

export function* gif(bytes) {
  const {take,byte,word}=reader(bytes)
  requireValid(/^GIF8[79]a$/.test(String.fromCharCode(...take(6))))
  const w=word(),h=word()
  limit(w,h,4_194_304)
  const screen=surface(w,h)
  const flags=byte(), background=byte()
  byte()
  const palette=f=>f&128 ? take(3*(2<<(f&7))) : null
  const global=palette(flags)
  let delay=0, disposal=0, transparent=-1, frames=0, work=0
  function blocks(skip=false) {
    const start=[]
    let total=0
    for (let n=byte();n;n=byte()) {
      const part=take(n)
      if (!skip) { start.push(part); total+=n; requireValid(start.length<=131072) }
    }
    const data=new Uint8Array(total)
    let off=0
    for (const part of start) { data.set(part,off); off+=part.length }
    return data
  }
  function clear(x,y,width,height) {
    screen.clearRect(x,y,width,height)
    if (global && transparent<0 && background*3<global.length) {
      const i=background*3
      screen.fillStyle='rgb('+global.slice(i,i+3).join(',')+')'
      screen.fillRect(x,y,width,height)
    }
  }
  for (;;) {
    const type=byte()
    if (type===0x3b) { requireValid(frames>0); return }
    if (type===0x21) {
      if (byte()===0xf9) {
        requireValid(byte()===4)
        const f=byte()
        disposal=(f>>2)&7
        delay=word()
        const index=byte()
        transparent=(f&1) ? index : -1
        requireValid(byte()===0 && disposal<=3)
      } else blocks(true)
      continue
    }
    requireValid(type===0x2c)
    const x=word(),y=word(),width=word(),height=word(),f=byte()
    requireValid(width && height && x+width<=w && y+height<=h)
    const map=palette(f) || global
    requireValid(map)
    work+=width*height
    if (frames>=1500 || work>120_000_000) throw Error('Das GIF enthält zu viele Bilddaten.')
    const minimum=byte(), indices=lzw(blocks(),minimum,width*height)
    if (!frames++) clear(0,0,w,h)
    const patch=screen.getImageData(x,y,width,height)
    const saved=disposal===3 ? new Uint8ClampedArray(patch.data) : null
    let pos=0
    for (const [start,stride] of (f&64) ? [[0,8],[4,8],[2,4],[1,2]] : [[0,1]]) {
      for (let j=start;j<height;j+=stride) {
        for (let i=0;i<width;i++) {
          const index=indices[pos++]
          if (index===transparent) continue
          const at=4*(j*width+i), entry=index*3
          requireValid(entry+2<map.length)
          patch.data[at]=map[entry]
          patch.data[at+1]=map[entry+1]
          patch.data[at+2]=map[entry+2]
          patch.data[at+3]=255
        }
      }
    }
    screen.putImageData(patch,x,y)
    yield {image:screen.canvas,delay}
    if (disposal===2) clear(x,y,width,height)
    if (saved) { patch.data.set(saved); screen.putImageData(patch,x,y) }
    delay=disposal=0
    transparent=-1
  }
}

function checkStill(bytes,kind) {
  const d=new DataView(bytes.buffer,bytes.byteOffset,bytes.length)
  if (kind===2) {
    requireValid(bytes.length>=45 && d.getUint32(0)===0x89504e47 && d.getUint32(4)===0x0d0a1a0a &&
      d.getUint32(12)===0x49484452 && d.getUint32(bytes.length-8)===0x49454e44)
    limit(d.getUint32(16),d.getUint32(20),20_000_000)
    for (let i=8;i<bytes.length;) {
      requireValid(i+12<=bytes.length)
      const end=i+8+d.getUint32(i)
      requireValid(end+4<=bytes.length && crc32(bytes.subarray(i+4,end))===d.getUint32(end))
      i=end+4
    }
  } else {
    requireValid(bytes[0]===255 && bytes[1]===216 && bytes.at(-2)===255 && bytes.at(-1)===217)
    let p=2
    while (p+9<bytes.length) {
      requireValid(bytes[p++]===255)
      while (bytes[p]===255) p++
      const marker=bytes[p++]
      if ([192,193,194].includes(marker)) {
        requireValid(p+7<=bytes.length)
        limit(d.getUint16(p+5),d.getUint16(p+3),20_000_000)
        return
      }
      requireValid(p+2<bytes.length && d.getUint16(p)>=2 && marker!==218)
      p+=d.getUint16(p)
    }
    requireValid(false)
  }
}

function render(ctx,image,mode) {
  const w=ctx.canvas.width,h=ctx.canvas.height
  const ratio=(mode===0?Math.min:Math.max)(w/image.width,h/image.height)
  let dw=mode===2?w:Math.max(1,Math.round(image.width*ratio))
  let dh=mode===2?h:Math.max(1,Math.round(image.height*ratio))
  ctx.fillStyle='black'
  ctx.fillRect(0,0,w,h)
  ctx.imageSmoothingQuality='high'
  ctx.drawImage(image,Math.floor((w-dw)/2),Math.floor((h-dh)/2),dw,dh)
  const rgba=ctx.getImageData(0,0,w,h).data
  const words=new Uint16Array(w*h)
  for (let p=0,i=0;p<words.length;p++,i+=4)
    words[p]=((rgba[i]&248)<<8) | ((rgba[i+1]&252)<<3) | (rgba[i+2]>>3)
  return words
}

// One candidate per hash. A match never refers to another strip.
function compress(words) {
  const result=[], table=new Int16Array(4096)
  let pos=0, start=0
  function literals() {
    while (start<pos) {
      let n=Math.min(128,pos-start)
      result.push(n-1)
      while (n--) { const w=words[start++]; result.push(w&255,w>>8) }
    }
  }
  while (pos<words.length) {
    const key=(words[pos]*31+words[pos+1]*17+words[pos+2]) & 4095
    const prev=table[key]-1
    table[key]=pos+1
    let n=0
    if (prev>=0) while (n<130 && pos+n<words.length && words[pos+n]===words[prev+n]) n++
    if (n<3) { pos++; continue }
    literals()
    const offset=pos-prev
    result.push(125+n,offset&255,offset>>8)
    pos+=n
    start=pos
  }
  literals()
  if (result.length>=words.length*2) return new Uint8Array(words.buffer)
  return Uint8Array.from(result)
}

export async function encode(source,mode,vertical,active=()=>true) {
  const w=vertical?240:320,h=vertical?320:240
  let kind,frames,bitmap
  if (source instanceof HTMLCanvasElement) {
    kind=4
    frames=[{image:source,delay:0}]
  } else {
    if (source.size>32*1024*1024) throw Error('Quelldateien dürfen höchstens 32 MiB groß sein.')
    const bytes=new Uint8Array(await source.arrayBuffer())
    kind=bytes[0]===71 ? 3 : bytes[0]===137 ? 2 : 1
    if (kind===3) frames=gif(bytes)
    else {
      checkStill(bytes,kind)
      try { bitmap=await createImageBitmap(new Blob([bytes],{type:kind===2?'image/png':'image/jpeg'})) }
      catch { throw Error('Das Bild konnte nicht dekodiert werden.') }
      frames=[{image:bitmap,delay:0}]
    }
  }
  const ctx=surface(w,h)
  let buf=new Uint8Array(256*1024), view=new DataView(buf.buffer)
  let off=16, count=0, prev, last=performance.now()
  buf.set([67,89,68,49,0,0,0,0,w&255,w>>8,h&255,h>>8,0,0,kind,mode])
  const word=value=>{view.setUint16(off,value,true); off+=2}
  const capacity=n=>{
    if(off+n<=buf.length)return
    if(off+n>32*1024*1024)throw Error('Das aufbereitete GIF überschreitet 32 MiB.')
    const larger=new Uint8Array(buf.length*2)
    larger.set(buf)
    buf=larger
    view=new DataView(buf.buffer)
  }
  try {
    for (const {image,delay} of frames) {
      if (!active()) return null
      const now=render(ctx,image,mode)
      capacity(6)
      word(delay)
      const at=off
      off+=4
      let mask=0
      for (let y=0;y<h;y+=10) {
        let x=w,right=0
        if (!prev) { x=0; right=w }
        else for (let j=y;j<y+10;j++) {
          const p=j*w
          for (let i=0;i<x;i++) if (prev[p+i]!==now[p+i]) { x=i; break }
          for (let i=w-1;i>=right;i--) if (prev[p+i]!==now[p+i]) { right=i+1; break }
        }
        if (right<=x) continue
        mask|=1<<(y/10)
        const width=right-x, strip=new Uint16Array(width*10)
        for (let j=0;j<10;j++) strip.set(now.subarray((y+j)*w+x,(y+j)*w+right),j*width)
        const packed=compress(strip)
        capacity(6+packed.length)
        word(x); word(width); word(packed.length)
        buf.set(packed,off)
        off+=packed.length
      }
      view.setUint32(at,mask,true)
      prev=now
      count++
      if (performance.now()-last>25) {
        await new Promise(resolve=>setTimeout(resolve,0))
        last=performance.now()
      }
    }
  } finally { bitmap?.close() }
  view.setUint16(12,count,true)
  view.setUint32(4,crc32(buf.subarray(8,off)),true)
  return buf.slice(0,off)
}

// Preview replays the actual packed pixels, including deltas and frame times.
export function preview(bytes,canvas,vertical) {
  const r=reader(bytes)
  requireValid(r.dword()===0x31445943 && r.dword()===crc32(bytes.subarray(8)))
  const w=r.word(),h=r.word(), count=r.word(),kind=r.byte(),mode=r.byte()
  requireValid(((w===320&&h===240)||(w===240&&h===320)) && count>0 && count<=1500)
  const ctx=surface(w,h), image=ctx.createImageData(w,h), line=new Uint16Array(3200)
  canvas.width=vertical?240:320
  canvas.height=vertical?320:240
  const out=canvas.getContext('2d')
  out.fillRect(0,0,canvas.width,canvas.height)
  let frame=0, input=reader(bytes.subarray(16))
  function next() {
    if (frame===count) {
      requireValid(input.done())
      input=reader(bytes.subarray(16))
      frame=0
    }
    const delay=input.word(), mask=input.dword()
    for (let y=0;y<h;y+=10) {
      if (!(mask & (1<<(y/10)))) continue
      const x=input.word(), width=input.word(), n=input.word()
      requireValid(width && x+width<=w && n<=20*width)
      const strip=reader(input.take(n))
      let p=0
      if (n===20*width) while (p<10*width) line[p++]=strip.word()
      else while (!strip.done()) {
        const op=strip.byte()
        let k=op<128?op+1:op-125
        requireValid(p+k<=10*width)
        if (op<128) while (k--) line[p++]=strip.word()
        else {
          const back=strip.word()
          requireValid(back && back<=p)
          while (k--) { line[p]=line[p-back]; p++ }
        }
      }
      requireValid(p===10*width)
      for (let i=0;i<p;i++) {
        const index=((y+Math.floor(i/width))*w+x+i%width)*4,v=line[i]
        image.data[index]=(v>>11)*255/31
        image.data[index+1]=((v>>5)&63)*255/63
        image.data[index+2]=(v&31)*255/31
        image.data[index+3]=255
      }
    }
    ctx.putImageData(image,0,0)
    const scale=canvas.width===w?1:0.75
    out.imageSmoothingEnabled=false
    out.drawImage(ctx.canvas,(canvas.width-w*scale)/2,(canvas.height-h*scale)/2,w*scale,h*scale)
    frame++
    return delay*10
  }
  return {next,count,kind,mode}
}
