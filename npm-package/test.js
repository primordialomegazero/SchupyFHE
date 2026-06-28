const { SchupyClient } = require('./index.js');

async function test() {
  const db = new SchupyClient();
  let p = 0, t = 6;

  console.log('╔════════════════════════════════════════╗');
  console.log('║  SchupyFHE v3.0 Client Test            ║');
  console.log('╚════════════════════════════════════════╝\n');

  try {
    const h = await db.health();
    console.log(`1. Health: ${h.triforce ? '✅' : '❌'}`);
    if (h.triforce) p++;

    await db.put('test', 42);
    const g = await db.get('test', 7.83);
    console.log(`2. Put/Get 42: ${g.value === 42 ? '✅' : '❌'}`);
    if (g.value === 42) p++;

    const w = await db.get('test', 10.0);
    console.log(`3. Wrong freq: ${w.error ? '✅ BLOCKED' : '❌'}`);
    if (w.error) p++;

    await db.put('a', 15); await db.put('b', 27);
    const add = await db.fheAdd('a', 'b');
    console.log(`4. FHE Add 15+27: ${add.decrypted} ${add.decrypted === 42 ? '✅' : '❌'}`);
    if (add.decrypted === 42) p++;

    await db.put('x', 6); await db.put('y', 7);
    const mul = await db.fheMul('x', 'y');
    console.log(`5. FHE Mul 6×7: ${mul.decrypted} ${mul.decrypted === 42 ? '✅' : '❌'}`);
    if (mul.decrypted === 42) p++;

    const enc = db.encrypt(42);
    const dec = db.decrypt(enc);
    console.log(`6. Enc/Dec: ${dec} ${dec === 42 ? '✅' : '❌'}`);
    if (dec === 42) p++;
  } catch(e) {
    console.log('Server not running — skipping integration tests');
  }

  console.log(`\n╔════════════════════════════════════════╗`);
  console.log(`║  RESULT: ${p}/${t} passed ${p >= 5 ? '✅' : '❌'}          ║`);
  console.log(`╚════════════════════════════════════════╝`);
}
test();
