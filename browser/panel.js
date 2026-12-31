/* SPDX-License-Identifier: MPL-2.0 */
const svg=$('panel'), P=fm1Panel(svg), NS=svg.namespaceURI
const defs=P.el('defs',{})
function ramp(id,colors,attrs={}){
  const grad=P.el('linearGradient',{id,x1:0,y1:0,x2:0,y2:1,...attrs},defs)
  colors.forEach(([offset,color])=>P.el('stop',{offset,'stop-color':color},grad))
}
ramp('alloy',[[0,'#686a70'],[.011,'#46474c'],[.25,'#3d3f43'],[1,'#323337']],{x2:.13})
ramp('dial',[[0,'#646c70'],[.05,'#464e52'],[.22,'#343a3d'],[1,'#171a1d']],{x2:.34})
ramp('cap',[[0,'#596164'],[.06,'#40484b'],[.9,'#303539'],[1,'#292f30']])
ramp('ivory',[[0,'#fff'],[.12,'#edeee7'],[.8,'#daddd5'],[.94,'#d4d8cf'],[1,'#a5aaa4']])
ramp('smoke',[[0,'#adb0b4'],[.08,'#93969a'],[.9,'#818588'],[1,'#56595d']])
const body=svg.querySelector('rect')
body.setAttribute('fill','url(#alloy)')
body.setAttribute('stroke','#576166')
body.setAttribute('stroke-width',1.5)
for(const [x,y] of [[40,41],[960,41],[40,315],[960,315]]){
  P.el('circle',{cx:x,cy:y,r:5.4,fill:'#202729',stroke:'#646c6d','stroke-width':.6})
  P.el('path',{d:`M${x-2},${y+2}l4 -4`,stroke:'#0d1112','stroke-width':2})
}
P.text(svg,418,311,'V E C T O R    /    D E V   4',14).setAttribute('class','tag')
for(const g of [...P.buttons,...P.keys].map(o=>o.g)){
  const face=g.firstChild,lip=face.cloneNode(false)
  lip.setAttribute('transform','translate(0 3)')
  lip.setAttribute('fill','#141718')
  lip.setAttribute('class','lip')
  lip.setAttribute('stroke','#13171a')
  g.prepend(lip)
}
for(const k of Object.values(P.knobs)){
  const {g,x,y,r}=k
  const face=g.querySelector('.knobface')
  const foot=P.el('circle',{cx:x,cy:y+3,r:r+1,fill:'#121619'},g)
  g.insertBefore(foot,face)
  for(let i=-10;i<=10;i++){
    const mark=P.el('path',{d:`M${x} ${y-r-8}v${i%5?2:4}`,stroke:i%5?'#748084':'#a8b6b6','stroke-width':i%5?1:1.7,transform:`rotate(${i*13} ${x} ${y})`},g)
    g.insertBefore(mark,face)
  }
  k.ind.setAttribute('stroke','#f8f7ec')
}

const btnNames=['Reverse motion','Hold for fine changes, tap to park or snap','Morph spring','Sweep or hold','Edit drawing','Tuning and sweep time','Switch shape and XYZ controls','Save temporary scene','Change keyboard layout','Play or pause morph loop','Play or stop','Record a morph loop','Octave down','Octave up']
const modes=['Orbit','Ratio','Contour','Phase','Wire']
const pages=['Home','Edit','Global','XYZ']
const layouts=['Split','Notes','Morph']
const spins=['−4','−3','−2','−1','−½','0','½','1','2','3','4']
const legends=[]
const pitchName=n=>['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][n%12]
const letters=Array(27),keyMap={}
for(const [keys,map] of [[PANEL_WHITE_K,'qwertyuiasdfghjk'],[PANEL_BLACK_K,'1234567890-']]){
  keys.forEach((id,i)=>{letters[id]=map[i];keyMap[map[i]]=id})
}
const help=$('help'),magnify=$('magnify'),traceView=$('traceView')
$('labels').onclick=()=>{
  const on=!document.body.classList.toggle('bare')
  $('labels').setAttribute('aria-pressed',String(on))
}
$('guide').onclick=()=>{
  releaseAll()
  help.showModal()
  help.scrollTop=0
}
$('scope').onclick=()=>{traceView.showModal();big.drawImage($('field'),0,0)}
$('zoom').onclick=()=>{magnify.showModal();copyLCD()}
for(const dlg of [help,magnify,traceView]){
  dlg.querySelector('.close').onclick=()=>dlg.close()
  dlg.addEventListener('click',e=>{if(e.target===dlg&&e.clientX!==0){
    const b=dlg.getBoundingClientRect()
    if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)dlg.close()
  }})
}
function caption(g,x,y,txt,size=14,color='#d8dcdd'){
  const text=P.text(g,x,y,txt,size,color)
  text.setAttribute('class','overlay')
  return text
}
const kNames=P.byRole.slice(3).map(k=>caption(k.g,k.x,145,'',15))
caption(P.byRole[0].g,215,145,'Mode')
caption(P.byRole[1].g,215,249,'Spin')
const roles=['Reverse','Fine','Spring','Sweep','Shape','Tuning','Axes','Scene','Keys','Loop']
const bNames=roles.map((t,id)=>{
  const g=P.buttons[id].g,f=g.querySelector('.btnface')
  const x=+f.getAttribute('x')+27,y=+f.getAttribute('y')
  return caption(g,x,y+45,t,12,'#ced2d3')
})
// Secondary legends leave the printed hardware labels visible.
for(let id=0;id<10;id++)P.buttons[id].g.querySelector('.btn').setAttribute('dy',-6)
caption(P.buttons[12].g,113,332,'Lower')
caption(P.buttons[13].g,211,332,'Higher')
let info,msgTimer
const context2d=id=>$(id).getContext('2d',{alpha:false})
const lcd=context2d('lcd'),field=context2d('field'),large=context2d('large')
const imageData=lcd.createImageData(240,240)
const colorLut=new Uint32Array(65536),rgba=new Uint32Array(imageData.data.buffer)
for(let v=0;v<65536;v++){
  const p=((v>>8)|(v<<8))&65535
  colorLut[v]=0xff000000 | ((p&31)*255/31<<16) | ((p>>5&63)*255/63<<8) | ((p>>11)*255/31|0)
}
function say(msg){
  clearTimeout(msgTimer);$('status').textContent=msg
  msgTimer=setTimeout(()=>$('status').textContent='',2300)
}
function copyLCD(){large.drawImage($('lcd'),0,0)}
function label(el,val){if(el.textContent!==val)el.textContent=val}
function describe(g,val){
  if(g.getAttribute('aria-label')!==val){
    label(g.querySelector('title'),val);g.setAttribute('aria-label',val)
  }
}
const big=context2d('bigger')
function draw(trace){
  const w=field.canvas.width,c=w/2,gain=w*.48
  field.fillStyle='#041012';field.fillRect(0,0,w,w)
  field.beginPath()
  for(let i=-4;i<=4;i++){
    const r=i?5:15
    field.moveTo(c-r,c+i*90);field.lineTo(c+r,c+i*90)
    field.moveTo(c+i*90,c-r);field.lineTo(c+i*90,c+r)
  }
  field.strokeStyle='#294847';field.lineWidth=2;field.stroke()
  if(!trace.length)return
  field.beginPath()
  for(let i=0;i<trace.length;i+=2){
    const x=c+trace[i]*gain,y=c-trace[i+1]*gain
    if(i===0)field.moveTo(x,y);else field.lineTo(x,y)
  }
  field.lineCap='round';field.lineJoin='round'
  for(const [width,color] of [[22,'#48ffa00b'],[11,'#44ffac22'],[5,'#5bffb06b'],[2.6,'#bfffe6']]){
    field.strokeStyle=color;field.lineWidth=width;field.stroke()
  }
  if(traceView.open)big.drawImage(field.canvas,0,0)
}
function paint({pixels,trace,labels,notes,info:a,lights:[b,k,db,dk]}){
  for(let i=0;i<pixels.length;i++)rgba[i]=colorLut[pixels[i]]
  lcd.putImageData(imageData,0,0)
  if(magnify.open)copyLCD()
  draw(trace)
  P.lights(b|((b>>14&1)<<10),k,db,dk)
  const [page,patch,play,layout,mode,gate]=a
  const [drawing,action,note]=labels
  info=a
  label($('patchId'),patch===48?'RAM scene':'Drawing '+String(patch+1).padStart(2,'0'))
  label($('patch'),drawing)
  $('play').classList.toggle('on',!!play)
  label($('verb'),play?'Stop':'Play')
  label($('sound'),note)
  label($('mode'),modes[mode])
  label($('run'),action)
  $('run').classList.toggle('rec',action==='REC')
  label($('page'),pages[page])
  label($('steps'),layouts[layout]+(gate?' · Gate':''))
  const hint=[
    'K4 morphs the drawing. Press HOME for X, Y and Z rotation. Press LFO to animate or hold.',
    mode===4?'K1 chooses a solid. On Hypercube, try K2 and K4 together for two rotations through the fourth dimension.':'K3 sets the spin ratio. Try the black keys for exact locks. K4 morphs the shape.',
    'K3 sets the sweep time. Hold GLO and tap PLAY to switch between a continuous tone and a note gate.',
    'Drag K1–3 to rotate. K4 sets size. Tap SEL to park the axes. Press HOME for manual morph.'
  ][page]
  label($('hint'),!play?'Press Play at low volume. '+(layout===0?'Use A–K for pitch and Q–I for morph. Click the trace to enlarge it.':hint):gate?'Hold a note to hear the drawing. Hold GLO and tap PLAY to return to a continuous tone.':hint)
  label(bNames[6],page===3?'Shape':'Axes')
  label(bNames[3],mode===0||mode===3?'Hold':'Sweep')
  kNames.forEach((el,i)=>{
    const value=labels[i+3]+' '+labels[i+7]
    label(el,value)
    describe(P.byRole[i+3].g,'Knob '+(i+1)+' · '+value)
  })
  describe(P.byRole[2].g,'Select drawing · '+drawing)
  P.keys.forEach(({g},id)=>{
    const white=PANEL_WHITE_K.indexOf(id),black=PANEL_BLACK_K.indexOf(id)
    let value,desc
    if(layout===1){value=pitchName(53+id);desc='Note '+value}
    else if(black>=0){value=spins[black];desc='Spin '+value}
    else if(notes[white]){value=notes[white];desc='Note '+value}
    else{value=Math.round(white*100/(layout===0?7:15))+'%';desc='Morph '+value}
    label(legends[id],value)
    describe(g,desc+' · '+letters[id].toUpperCase())
  })
  label($('morphTip'),layout===1?'Play notes':'Morph')
  label($('noteTip'),layout===1?'Play notes':layout===0?'Play notes':'Morph')
}
function identify(g,name,role='button'){
  g.setAttribute('role',role);g.setAttribute('aria-label',name);g.setAttribute('tabindex','0')
  P.el('title',{},g).textContent=name
}
function tap(id){dispatch('tap',id)}
function turn(k,n){
  if(!n)return
  if(k.role==='master'){
    master=clamp(master+n*72,0,4096)
    dispatch('master',master)
    k.angle=master/4096*270-135
    say('Master '+Math.round(master/4096*100)+'%')
  }else{
    dispatch('enc',k.role,n)
    k.angle=(k.angle+n*11)%360
  }
  k.ind.setAttribute('transform',`rotate(${k.angle} ${k.x} ${k.y})`)
}
function wireKnob(el,k){
  let drag
  el.addEventListener('pointerdown',e=>{
    if(e.button!==0||drag)return
    el.setPointerCapture(e.pointerId);k.g.classList.add('pressed')
    drag={y:e.clientY,id:e.pointerId,moved:false}
    if(!context)startAudio()
  })
  el.addEventListener('pointermove',e=>{
    if(drag?.id!==e.pointerId)return
    const px=e.shiftKey?24:k.role<=2?18:info[0]===3?7:5
    let steps=Math.trunc((drag.y-e.clientY)/px)
    if(steps){drag.moved=true;drag.y-=steps*px;turn(k,steps)}
  })
  function drop(e){
    if(drag?.id!==e.pointerId)return
    if(!drag.moved&&e.type==='pointerup')turn(k,e.shiftKey?-1:1)
    drag=null;k.g.classList.remove('pressed')
  }
  for(const type of ['pointercancel','pointerup','lostpointercapture'])el.addEventListener(type,drop)
  let acc=0,prev=0
  el.addEventListener('wheel',e=>{
    if(e.ctrlKey)return
    e.preventDefault()
    let d=e.deltaY
    if(e.timeStamp-prev>130||Math.sign(d)!==Math.sign(acc))acc=0
    prev=e.timeStamp
    acc+=d*(e.deltaMode?16:1)
    const unit=k.role<=2?48:20
    if(Math.abs(acc)>=unit){
      turn(k,-Math.sign(acc)*Math.min(k.role<=2||e.shiftKey?1:4,Math.trunc(Math.abs(acc)/unit)))
      acc=0
    }
  },{passive:false})
  el.addEventListener('keydown',e=>{
    if(['ArrowRight','ArrowUp','Enter','ArrowLeft','ArrowDown'].includes(e.key)){
      e.preventDefault()
      turn(k,e.key==='ArrowLeft'||e.key==='ArrowDown'?-1:1)
    }
  })
}
for(const k of Object.values(P.knobs)){
  identify(k.g,({MASTER:'Master volume',SELECT:'Drawing mode',PRESETS:'Choose preset',ALGORITHM:'Spin lock'})[k.label]||k.name)
  wireKnob(k.g,k)
}
P.knobs.MASTER.ind.setAttribute('transform',`rotate(${master/4096*270-135} 105 100)`)
$('play').onclick=()=>tap(10)
$('prev').onclick=()=>turn(P.byRole[2],-1)
$('next').onclick=()=>turn(P.byRole[2],1)
const holds=new Map([[PANEL_BTN.GLO,new Set()],[PANEL_BTN.SEL,new Set()]])
function pressButton(bit,source){
  const sources=holds.get(bit)
  if(!sources.size){
    P.buttons[bit].g.classList.add('pressed')
    dispatch('button',bit,true)
  }
  sources.add(source)
}
function releaseButton(source){
  for(const [bit,sources] of holds){
    if(!sources.delete(source)||sources.size)continue
    P.buttons[bit].g.classList.remove('pressed')
    dispatch('button',bit,false)
  }
}
for(const {g,bit,label:name} of P.buttons){
  g.id='b'+bit
  identify(g,name+' · '+btnNames[bit])
  if(holds.has(bit)){
    g.setAttribute('aria-keyshortcuts',bit===PANEL_BTN.GLO?'Z Enter':'C Enter')
    g.addEventListener('contextmenu',e=>e.preventDefault())
    g.addEventListener('pointerdown',e=>{
      if(e.button!==0)return
      g.setPointerCapture(e.pointerId)
      pressButton(bit,e.pointerId)
    })
    for(const type of ['pointerup','pointercancel','lostpointercapture'])
      g.addEventListener(type,e=>releaseButton(e.pointerId))
    g.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)pressButton(bit,'enter')})
    g.addEventListener('blur',()=>releaseButton('enter'))
    continue
  }
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    g.setPointerCapture(e.pointerId)
    g.classList.add('pressed')
    tap(bit)
  })
  g.addEventListener('lostpointercapture',()=>g.classList.remove('pressed'))
  g.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)tap(bit)})
}
const held=new Map()
function release(id){
  const note=held.get(id)
  if(note===undefined)return
  held.delete(id)
  if([...held.values()].some(h=>h.i===note.i))return
  P.keys[note.i].g.classList.remove('pressed')
  dispatch('key',note.i,0,0)
}
function hold(id,i,p){
  let note=held.get(id)
  if(note?.i!==i){
    release(id)
    note={i,v:Math.round(43+p*84),force:-1}
    held.set(id,note)
    P.keys[i].g.classList.add('pressed')
  }
  const force=i<20?Math.round(p*950):0
  if(note.force!==force){
    note.force=force
    dispatch('key',i,note.v,force)
  }
}
function slide(e){
  const key=document.elementFromPoint(e.clientX,e.clientY)?.closest('[data-key]')
  let i=key?+key.dataset.key:held.get(e.pointerId)?.i
  if(i===undefined)return
  const old=held.get(e.pointerId)?.i
  // Avoid changing spin when gliding across the white keys.
  if(old!==undefined&&old!==i&&info[3]!==1&&(!PANEL_WHITE_K.includes(i)||!PANEL_WHITE_K.includes(old)))return
  const r=P.keys[i].g.querySelector('.keyface').getBoundingClientRect()
  hold(e.pointerId,i,clamp((e.clientY-r.top)/r.height,0,1))
}
P.keys.forEach(({g,name},i)=>{
  const f=g.querySelector('.keyface'),x=Number(f.getAttribute('x'))+Number(f.getAttribute('width'))/2
  const upper=f.classList.contains('black'),y=Number(f.getAttribute('y'))+Number(f.getAttribute('height'))-19



  legends[i]=caption(g,x,y-(upper?18:43),'',upper?18:20,'#18292b')
  caption(g,x,y,letters[i].toUpperCase(),upper?13:16,'#414448')
  g.dataset.key=i
  identify(g,name+' · '+letters[i].toUpperCase())
  g.setAttribute('aria-keyshortcuts',letters[i])
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    e.preventDefault()
    g.setPointerCapture(e.pointerId);slide(e)
  })
  g.addEventListener('pointermove',e=>{if(held.has(e.pointerId))slide(e)})
  for(const ev of ['lostpointercapture','pointerup','pointercancel'])g.addEventListener(ev,e=>release(e.pointerId))
  g.addEventListener('keydown',e=>{if(e.key==='Enter')hold('enter',i,.65)})
})
const keyId=e=>e.code==='Minus'?'-':e.code.replace(/^(Digit|Key)/,'').toLowerCase()
window.addEventListener('keydown',e=>{
  if(e.altKey||e.ctrlKey||e.metaKey||help.open)return

  if(e.code==='KeyZ'||e.code==='KeyC'){
    e.preventDefault();if(!e.repeat)pressButton(e.code==='KeyZ'?PANEL_BTN.GLO:PANEL_BTN.SEL,keyId(e));return
  }
  if(e.code==='Space'){
    e.preventDefault();if(!e.repeat)tap(10);return
  }
  const ch=keyId(e),i=keyMap[ch]
  if(i===undefined)return
  e.preventDefault()
  if(!e.repeat)hold(ch,i,e.shiftKey?.94:.58)
})
window.addEventListener('keyup',e=>{
  const id=e.key==='Enter'?'enter':keyId(e)
  releaseButton(id)
  release(id)
})
function releaseAll(){
  for(const sources of holds.values())for(const id of sources)releaseButton(id)
  for(const id of Array.from(held.keys()))release(id)
}
window.addEventListener('blur',releaseAll)
window.addEventListener('pagehide',releaseAll)
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()})

// Optional, input-only Web MIDI. No SysEx or MIDI output.
let access
const inputs=new Set()
function receive({data}){
  const [s,a,b]=data
  if(data.length!==3||![8,9,11].includes(s>>4))return
  if((s>>4)===11 && !(a>=16&&a<=19) && a!==120 && a!==123)return
  dispatch('midi',((s>>4)|(s<<8)|(a<<16)|(b<<24))>>>0)
}
function allOff(){
  for(let ch=0;ch<16;ch++)receive({data:[176+ch,123,0]})
}
function listen(){
  for(const input of inputs)if(input.state==='disconnected'){
    input.onmidimessage=null;inputs.delete(input);allOff()
  }
  for(const input of access.inputs.values()){
    if(input.state==='connected'&&!inputs.has(input)){
      inputs.add(input);input.onmidimessage=receive
    }
  }
  say(inputs.size?('MIDI inputs · '+inputs.size):'Waiting for a MIDI keyboard')
}
$('midi').onclick=async()=>{
  if(access){
    access.onstatechange=null
    for(const input of inputs){input.onmidimessage=null;input.close().catch(()=>{})}
    inputs.clear();access=null;allOff()
    $('midi').setAttribute('aria-pressed','false');say('MIDI off');return
  }
  if(!navigator.requestMIDIAccess){say('Web MIDI unavailable. Try desktop Chrome.');return}
  $('midi').disabled=true
  try{
    if(!context)startAudio()
    access=await navigator.requestMIDIAccess({sysex:false})
    access.onstatechange=listen;listen()
    $('midi').setAttribute('aria-pressed','true')
  }catch{say('MIDI unavailable. Use the on-screen keys.')}
  finally{$('midi').disabled=false}
}
new VectorBridge({module,master},paint)
