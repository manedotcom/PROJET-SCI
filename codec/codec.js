// ChirpStack v4 payload codec for the soil node.
// Uplink  (fPort 1, 6 bytes): [moisture %][relay 0/1][raw hi][raw lo][temp hi][temp lo]
//   temperature = int16 in 0.01 degC, 0x7FFF means "no sensor".
// Downlink (fPort 10, 2 bytes): [command][seconds]   command 1 = ON, 0 = OFF

function decodeUplink(input) {
  var b = input.bytes;
  if (input.fPort !== 1) {
    return { data: {}, warnings: [], errors: ['unexpected fPort ' + input.fPort] };
  }
  if (b.length !== 6) {
    return { data: {}, warnings: [], errors: ['expected 6 bytes, got ' + b.length] };
  }
  var data = {
    moisture: b[0],
    relay: b[1] === 1 ? 'on' : 'off',
    raw: (b[2] << 8) | b[3]
  };
  var t = (b[4] << 8) | b[5];
  if (t !== 0x7fff) {
    if (t > 0x7fff) { t -= 0x10000; }
    data.temperature = t / 100;
  }
  return { data: data, warnings: [], errors: [] };
}

function encodeDownlink(input) {
  var d = input.data || {};
  if (d.relay !== 'on' && d.relay !== 'off') {
    return { bytes: [], errors: ['relay must be "on" or "off"'], warnings: [] };
  }
  var seconds = 0;
  if (d.relay === 'on') {
    seconds = Number(d.seconds);
    if (!isFinite(seconds) || seconds < 1 || seconds > 15) {
      return { bytes: [], errors: ['seconds must be 1 to 15'], warnings: [] };
    }
    seconds = Math.floor(seconds);
  }
  return { bytes: [d.relay === 'on' ? 1 : 0, seconds], warnings: [], errors: [] };
}
