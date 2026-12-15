// Link the original game code into the fixed address layout used by the
// Windows adapter. Each entry supplies its destination and external fixups.
'use strict'
const fs = require('node:fs')
const hex = n => n.toString(16).padStart(8,'0')
const { bridge } = require('./bridge.cjs')
const { readObjects } = require('./coff.cjs')
const plan = require('./results/placements.json')
const media = readObjects('SteamMedia.obj')
const overrides = bridge('SteamBridge.obj')
const objects = new Map(require('./work/objects.json').map(o => [hex(o.va), o]))
const start = 0x401000, end = 0x529fc2
const text = Buffer.alloc(end-start), used = Buffer.alloc(text.length)
function place(address, bytes, overlay=false) {
  const offset = address-start
  if (offset<0 || offset+bytes.length>text.length) throw Error('Code outside game section')
  for (let i=0; i<bytes.length; ++i) {
    const at=offset+i
    if (used[at] && (!overlay || text[at]!==bytes[i])) throw Error('Overlap at '+hex(start+at))
    text[at]=bytes[i]
    used[at]=1
  }
}
for (const [key,{b,name,targets,size}] of Object.entries(plan)) {
  const original=objects.get(key)
  let source=original
  if (name==='media') {
    const symbol=original.symbol
    source=media.find(o => o.symbol===symbol ||
      (o.symbol.split('@@')[0]===symbol.split('@@')[0] && !symbol.includes('CacheRectangle')))
  } else if (!original) {
    source=media.find(o => o.symbol.startsWith('?'+name+'@'))
  }
  if (!source) throw Error('Missing game routine '+key)
  const body=Buffer.from(source.body,'base64')
  if (body.length!==size) throw Error('Unexpected size at '+key)
  const edits=overrides.filter(o => o.va>=b && o.va<b+size)
  for (const f of source.fixups) {
    const site=b+f.at
    if (edits.some(o => site>=o.va && site+4<=o.va+o.source.length)) continue
    if (f.kind!==6 && f.kind!==20) throw Error('Unknown relocation at '+key)
    const to=f.name==='__except_list' ? 0 : f.local!=null ? b+f.local : targets[f.at]
    if (!Number.isInteger(to)) throw Error('Unresolved relocation at '+key)
    const addend=body.readUInt32LE(f.at)
    body.writeUInt32LE((addend+to-(f.kind===20 ? site+4 : 0))>>>0,f.at)
  }
  for (const o of edits) o.source.copy(body,o.va-b)
  place(b,body)
}
for (const [file,count] of [['SteamDelta',762],['SteamTables',848]])
  for (const o of bridge(file+'.obj',count)) place(o.va,o.source)
for (const o of overrides) place(o.va,o.source,true)
if (used.includes(0)) throw Error('Missing game code at '+hex(start+used.indexOf(0)))
fs.mkdirSync('render/build',{recursive:true})
fs.writeFileSync('render/build/game.text',text)
