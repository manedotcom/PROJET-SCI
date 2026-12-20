const fs = require('fs'), vm = require('vm'), assert = require('assert');
const ctx = {}; vm.createContext(ctx);
vm.runInContext(fs.readFileSync(process.argv[2] + '/codec.js', 'utf8'), ctx);
const up = (bytes, fPort = 1) => ctx.decodeUplink({ bytes, fPort });
const dn = (data) => JSON.parse(JSON.stringify(ctx.encodeDownlink({ data })));
let r = up([0x1b, 0x00, 0x08, 0x34, 0x7f, 0xff]);
assert.deepStrictEqual(JSON.parse(JSON.stringify(r)), { data: { moisture: 27, relay: 'off', raw: 2100 }, warnings: [], errors: [] });
r = up([0x64, 0x01, 0x05, 0x14, 0x09, 0x29]);          // 100 %, relay on, raw 1300, 23.45 C
assert.strictEqual(r.data.moisture, 100); assert.strictEqual(r.data.relay, 'on'); assert.strictEqual(r.data.raw, 1300); assert.strictEqual(r.data.temperature, 23.45);
r = up([0, 0, 0, 0, 0xff, 0x38]);                      // -2.00 C
assert.strictEqual(r.data.temperature, -2);
assert.strictEqual(up([1, 2, 3]).errors.length, 1);
assert.strictEqual(up([0,0,0,0,0,0], 5).errors.length, 1);
assert.deepStrictEqual(JSON.parse(JSON.stringify(dn({ relay: 'on', seconds: 10 }))), { bytes: [1, 10], warnings: [], errors: [] });
assert.deepStrictEqual(dn({ relay: 'off' }).bytes, [0, 0]);
assert.strictEqual(dn({ relay: 'on', seconds: 16 }).errors.length, 1);
assert.strictEqual(dn({ relay: 'on' }).errors.length, 1);
assert.strictEqual(dn({ relay: 'maybe' }).errors.length, 1);
assert.deepStrictEqual(dn({ relay: 'on', seconds: 15 }).bytes, [1, 15]);
console.log('codec tests passed');
