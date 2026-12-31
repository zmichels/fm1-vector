/* SPDX-License-Identifier: MPL-2.0 */
// The UI preview and the audio thread initialize the same fm1-base program.
// Inputs reach the C app only through the simulator's public panel API.
class VectorBridge {
  constructor({module, master},publish){
    const stub=()=>0
    const e=this.e=new WebAssembly.Instance(module,{wasi_snapshot_preview1:{clock_time_get:stub,fd_write:stub}}).exports
    this.publish=publish
    e._initialize()
    const mem=e.memory.buffer
    e.web_master(master)
    e.web_boot()
    for(let i=0;i<8;i++)e.web_render(512)
    this.l=new Float32Array(mem,e.web_out_l(),128)
    this.r=new Float32Array(mem,e.web_out_r(),128)
    this.lcd=new Uint16Array(mem,e.web_fb(),57600)
    this.frames=0
    this.changed=-1
    this.buttons=new Float64Array(14)
    this.taps=new Int32Array(14)
    this.heldButtons=0
    this.holds=new Float64Array(27)
    this.keys=0
    this.release=0
    this.report()
  }
  report(){
    const e=this.e
    if(e.web_blits()===this.changed)return
    this.changed=e.web_blits()
    const pixels=this.lcd.slice()
    const mem=e.memory.buffer
    const info=new Int32Array(mem,e.vector_info(),23)
    const str=pointer=>{
      const bytes=new Uint8Array(mem,pointer,24)
      let s=''
      for(const c of bytes){if(!c)break;s+=String.fromCharCode(c)}
      return s
    }
    const labels=Array.from(info.subarray(8,19),str)
    const notes=Array.from({length:16},(_,i)=>str(info[19]+12*i))
    const ring=new Float32Array(mem,info[20],8192)
    const count=info[22],trace=new Float32Array(2*count)
    for(let i=0;i<count;i++){
      const j=(info[21]-count+i)&4095
      trace[2*i]=ring[2*j];trace[2*i+1]=ring[2*j+1]
    }
    this.publish({pixels,trace,labels,notes,info:info.slice(0,8),
      lights:[e.web_lit_buttons(),e.web_lit_keys(),e.web_dim_buttons(),e.web_dim_keys()]},[pixels.buffer,trace.buffer])
  }
  event([kind,id,a,b]){
    const e=this.e
    if(kind==='midi')e.web_midi_in(0,id)
    if(kind==='enc')e.web_enc(id,a)
    if(kind==='master')e.web_master(id)
    if(kind==='tap')this.taps[id]++
    if(kind==='button'){
      // Keep even a quick click down long enough for the panel to scan.
      // A sustained press goes straight to the firmware's own hold detector.
      if(a){
        this.heldButtons|=1<<id
        this.buttons[id]=this.frames+2688
      }else this.heldButtons&=~(1<<id)
    }
    if(kind==='key'){
      const bit=1<<id
      if(a){
        if(!(this.keys&bit))this.holds[id]=this.frames+2048
        this.keys|=bit
        this.release&=~bit
        e.web_key(id,a,b)
      }else this.release|=bit
    }
  }
  tick(left,right,start){
    const e=this.e
    let mask=this.heldButtons
    for(let i=0;i<14;i++){
      // Button presses and gaps each have to cross a 16 ms panel scan.
      if(this.taps[i]&&this.frames>=this.buttons[i]){
        this.buttons[i]=this.frames+2688
        this.taps[i]--
      }
      if(this.frames+1024<this.buttons[i])mask|=1<<i
    }
    e.web_buttons(mask)
    if(this.release)for(let i=0;i<27;i++){
      const bit=1<<i
      if((this.release&bit)&&this.frames>=this.holds[i]){
        e.web_key(i,0,0)
        this.keys&=~bit
        this.release&=~bit
      }
    }
    e.web_render(128)
    left.set(this.l,start)
    right.set(this.r,start)
    this.frames+=128
    if(!(this.frames%1024))this.report()
  }
}
const workletCode=VectorBridge.toString()+`
class Renderer extends AudioWorkletProcessor{
  constructor(options){
    super()
    this.bridge=new VectorBridge(options.processorOptions,(m,t)=>this.port.postMessage(m,t))
    this.port.onmessage=e=>this.bridge.event(e.data)
  }
  process(inputs,outputs){
    const [l,r]=outputs[0]
    for(let i=0;i<l.length;i+=128)this.bridge.tick(l,r,i)
    return true
  }
}
registerProcessor("vector-panel",Renderer)`
const module=new WebAssembly.Module(Uint8Array.from(atob("__WASM__"),v=>v.charCodeAt(0)))
const $=id=>document.getElementById(id), clamp=(x,min,max)=>Math.min(max,Math.max(min,x))
let master=1420,context,node,sendEvent,queued=[],loading=false
function warn(message){$('warning').hidden=false;$('warning').textContent=message}
function dispatch(...event){
  if(sendEvent)sendEvent(event)
  else queued.push(event)
  if(!context)startAudio()
  else if(context.state!=='running')context.resume().catch(()=>{})
}
async function startAudio(){
  if(loading)return
  loading=true
  try{
    context=new AudioContext({sampleRate:44100,latencyHint:'interactive'})
    const ready=context.resume()
    const options={module,master}
    if(context.sampleRate!==44100)throw Error('Select 44.1 kHz output or try Chrome.')
    try{
      if(!context.audioWorklet)throw Error()
      const url=URL.createObjectURL(new Blob([workletCode],{type:'text/javascript'}))
      try{await context.audioWorklet.addModule(url)}finally{URL.revokeObjectURL(url)}
      node=new AudioWorkletNode(context,'vector-panel',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:options})
      node.onprocessorerror=()=>warn('Audio stopped. Reload this page to restart the synth.')
      node.port.onmessage=event=>paint(event.data)
      sendEvent=ev=>node.port.postMessage(ev)
    }catch{
      // An offline browser that disallows blob worklets can still drive the same app.
      node=context.createScriptProcessor(1024,0,2)
      const engine=new VectorBridge(options,paint)
      node.onaudioprocess=({outputBuffer:b})=>{
        for(let i=0;i<b.length;i+=128)engine.tick(b.getChannelData(0),b.getChannelData(1),i)
      }
      sendEvent=ev=>engine.event(ev)
    }
    node.connect(context.destination)
    queued.forEach(sendEvent);queued=[]
    await ready
  }catch(err){
    warn('Audio could not start. Try the latest Chrome with sound enabled. '+err.message)
    loading=false;context=null;sendEvent=null
  }
}
