# SchupyFHE Client v3.0

**Frequency-Based Fully Homomorphic Encryption** — The Earth is the key.

## Install

```bash
npm install @primordialomegazero/schupy-fhe-client@3.0.0
```

## Quick Start

```javascript
const { SchupyClient } = require('@primordialomegazero/schupy-fhe-client');
const db = new SchupyClient();

await db.put('message', 42);
const { value } = await db.get('message', 7.83);

await db.put('a', 15);
await db.put('b', 27);
const { decrypted } = await db.fheAdd('a', 'b');
console.log(decrypted); // 42
```

## License

MIT — Dan Fernandez / Primordial Omega Zero
