// Convert the supplied screenshot tiles to the runtime sprite format. No network.
// node tools/import-signs.cjs 419x141.png 430x127.png 682x184.png
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const path=require('node:path')
const [a,b,c]=[[419,141],[430,127],[682,184]].map(([w,h],i)=>{
  const data=execFileSync('magick',['png:'+path.resolve(process.argv[i+2]),'-depth','8','rgb:-'])
  if(data.length!==3*w*h)throw Error('Expected '+w+' x '+h)
  return (x,y)=>[...data.subarray((y*w+x)*3,(y*w+x)*3+3)]
})
// source, left, baseline, sign centre and eye rectangles (source pixels).
const pony=[c,335,170,374,79,[[361,36,8,9],[381,36,6,9]]]
const twin=[c,113,170,144,94,[[134,40,9,7],[152,40,9,7]]]
const seat=[c,556,170,597,149,[[575,75,8,10],[588,75,10,10]]]
const sprites=[
  [a,359,127,382,60,[[375,40,5,4],[387,40,5,4]]],
  [a,14,127,42,66,[[33,37,5,6],[44,37,5,6]]],
  twin,seat,
  [b,366,117,390,55,[[382,29,6,5],[392,29,5,6]]],
  [a,112,127,134,89,[[128,36,4,6],[138,36,6,6]]],
  [a,63,127,95,94,[[74,39,6,6],[85,38,5,6]]],
  [b,216,117,240,101,[]],
  [a,310,127,330,113,[[332,55,6,8]]],
  seat,pony,twin,
  [c,407,170,441,148,[[434,70,10,9],[451,70,7,9]]],
  [c,185,170,215,147,[[219,61,9,11]]]
]
const rgb565=([r,g,b])=>((r>>3)<<11)|((g>>2)<<5)|(b>>3)
const lerp=(a,b,t)=>a.map((v,k)=>Math.round(v*(1-t)+b[k]*t))
const distance=(a,b)=>a.reduce((s,n,i)=>s+(n-b[i])**2,0)
// A per-character palette keeps the outlines and the subtle face highlights.
function quantize(colors) {
  let boxes=[colors]
  while(boxes.length<63) {
    let pick=-1,score=0,axis
    boxes.forEach((box,i)=>{
      for(let j=0;j<3;j++){
        const a=box.map(v=>v[j]), range=Math.max(...a)-Math.min(...a)
        const weight=range*Math.pow(a.length,0.28)
        if(weight>score){pick=i;axis=j;score=weight}
      }
    })
    if(pick===-1)break
    const box=boxes.splice(pick,1)[0].sort((a,b)=>a[axis]-b[axis])
    const mid=(box[0][axis]+box.at(-1)[axis])/2
    const i=box.findIndex(v=>v[axis]>mid)
    boxes.push(box.slice(0,i),box.slice(i))
  }
  return boxes.map(box=>[0,1,2].map(j=>Math.round(box.reduce((s,p)=>s+p[j],0)/box.length)))
}
const parts=[Buffer.alloc(14*4)]
sprites.forEach(([src,left,base,sx,sy,eyes],id)=>{
  const mirror=id===2||id===3, scale=src===c?1.5:1
  const mx=x=>mirror?47-x:x
  const cx=mx(Math.floor((sx-left)/scale)), cy=110-Math.ceil((base-sy)/scale)
  const pixels=[], lids=[]
  for(let y=0;y<112;y++)for(let x=0;x<48;x++){
    const u=left+Math.floor((mx(x)+.5)*scale),v=base+Math.floor((y-109.5)*scale)
    let color=null,lid=0
    if(v>=0&&v<base) {
      const p=src(u,v), bg=src(src===c?8:0,v)
      if(distance(p,bg)>(src===c?40:19)**2)color=p
      for(const [ex,ey,w,h] of eyes)if(u>=ex&&u<ex+w&&v>=ey&&v<ey+h) {
        const t=(u-ex)/w
        lid=Math.abs(v-ey-Math.floor(h*.55+Math.sin(t*Math.PI)))<(scale>1?1.4:1)?2:1
      }
    }
    // Silhouettes for 2 and 3 use a mirrored pose with their own colours
    // and a pin / bow drawn on the pixel grid.
    if(color&&mirror) {
      const [r,g,b]=color
      if(id===2 && (y<26||b>r+8))color=[Math.round((r+b)*.48),Math.round(g*.70),Math.min(255,b+14)]
      if(id===3 && b>r+8)color=[b,Math.round(g*.66),Math.round((b+r)*.49)]
    }
    if(mirror) {
      const shape=id===2?['...#...','..#w#..','.#wyw#.','#wyyyw#','.#wyw#.','..#w#..','...#...']:
        ['##.....##','#p##.##p#','#pp#w#pp#','#ppwywpp#','###w#w###','..#p.p#..','..##.##..']
      const pen=shape[y-(id===2?18:32)]?.[x-(id===2?7:29)]
      if(pen&&pen!=='.')color={'#':[49,34,73],w:[255,250,224],y:[255,184,54],p:[255,119,150]}[pen]
    }
    if(Math.abs(x-cx)<=9 && Math.abs(y-cy)<=10)color=[255,255,255]
    pixels.push(color)
    lids.push(lid)
  }
  const palette=quantize(pixels.filter(Boolean))
  const indices=pixels.map((p,i)=>{
    if(!p)return 0
    let best=0
    palette.forEach((q,j)=>{if(distance(q,p)<distance(palette[best],p))best=j})
    return (best+1)|(lids[i]<<6)
  })
  const head=Buffer.alloc(2+256+112*3)
  head[0]=cx;head[1]=cy
  palette.forEach((p,i)=>{
    const [r,g,b]=p
    const skin=r>=g&&r>=b-8&&r>155&&g>105&&g>r*.51&&b<=g+27
    const blue=(src===c&&!mirror)||skin||Math.max(...p)-Math.min(...p)<14?p:
      lerp(p,[Math.min(...p)*.68,g*.88,Math.max(...p)],.86)
    for(const [k,q] of [p,blue].entries())head.writeUInt16LE(rgb565(q),2+k*128+2*(i+1))
  })
  // Each scanline omits its transparent margins and is independently addressable.
  const body=[]
  for(let y=0;y<112;y++) {
    const row=indices.slice(48*y,48*y+48)
    let start=row.findIndex(Boolean),end=row.findLastIndex(Boolean)+1
    if(start<0)start=0
    head.writeUInt16LE(head.length+body.length,258+3*y)
    head[260+3*y]=start
    body.push(end-start,...row.slice(start,end))
  }
  parts[0].writeUInt32LE(parts.reduce((n,b)=>n+b.length,0),4*id)
  parts.push(head,Buffer.from(body))
})
fs.writeFileSync(path.join(__dirname,'../web/signs.bin'),Buffer.concat(parts))
