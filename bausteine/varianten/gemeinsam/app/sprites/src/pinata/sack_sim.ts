// Sandsack-Pendel mit dem pinata-Loeser (XPBD, src/sim/solver.ts). Einheiten: Pixel, Sekunden.
// Aufruf: node sack_sim.ts <pinata-src> <out.json> [bpm] [Bilder je Viertel] [Stoss px/s]
const [src, out, bpmS, fpqS, kickS] = process.argv.slice(2)
const { step } = await import(src + '/sim/solver.ts')
const bpm = Number(bpmS ?? 120), fpq = Number(fpqS ?? 4), kick = Number(kickS ?? 60)
const hook = [0, 0, 0], chainY = 20, sackY = 72          // Haken, Sackoberkante, Sackunterkante (px)
const pts: number[][] = [[0, 0], [0, 7], [0, 14], [0, chainY], [0, 46], [0, sackY]]
const n = pts.length
const position = new Float64Array(3 * n), inverseMass = new Float64Array(n)
pts.forEach((p, i) => { position.set([p[0], p[1], 0], 3 * i); inverseMass[i] = i === 0 ? 0 : (i >= 3 ? 1 / 6 : 1) })
const cons: any[] = []
const link = (a: number, b: number, c: number) => cons.push({ a, b, rest: Math.hypot(pts[a][0] - pts[b][0], pts[a][1] - pts[b][1]), compliance: c })
for (let i = 0; i < n - 1; i++) link(i, i + 1, i >= 3 ? 0 : 1e-9)   // Kette fast starr, Sack starr
link(3, 5, 0)                                                     // Sack biegt nicht
const sys = { particles: { position, previous: position.slice(), inverseMass, materialIndex: new Uint32Array(n), count: n },
  constraints: cons, pins: [{ particle: 0, joint: 'hook', offset: [0, 0, 0] }],
  material: [{ name: 'sack', particleMass: 1, stretchCompliance: 0, bendCompliance: 0, damping: 0.6, drag: 0 }] }
const body = { joints: { hook }, parts: [] } as any
const root = { position: [0, 0, 0], velocity: [0, 0, 0], angularVelocity: 0, yaw: 0 } as any
const env = { gravity: [0, 981, 0], particleRadius: 0.5 }        // y nach unten, 1 px ~ 1 cm
const quarter = 60 / bpm, frame = quarter / fpq, sub = 40, dt = frame / sub
const hitFrames = [0, 4]                                         // Schlag trifft in Bild 1 und 5
const loops = 30, frames: number[][][] = []
let t = 0
for (let L = 0; L < loops; L++) for (let f = 0; f < 2 * fpq; f++) {
  if (hitFrames.includes(f)) for (const i of [3, 4, 5]) {          // Stoss in +x, unten staerker
    const w = (pts[i][1] - chainY) / (sackY - chainY) * 0.6 + 0.4
    sys.particles.previous[3 * i] -= kick * w * dt
  }
  for (let s = 0; s < sub; s++) { step(sys, { env, body, exclude: [], track: () => root, t, dt, collisionPasses: 0 }); t += dt }
  if (L === loops - 1) frames.push(Array.from({ length: n }, (_, i) => [position[3 * i], position[3 * i + 1]]))
}
const { writeFileSync } = await import('node:fs')
writeFileSync(out, JSON.stringify({ bpm, fpq, frames }, null, 1))
console.log(frames.map(f => f.map(p => p[0].toFixed(1)).join(' ')).join('\n'))
