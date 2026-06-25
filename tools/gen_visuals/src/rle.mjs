// Byte-level PackBits RLE, matched to the on-device decoder in jupi_display.h.
//
// Control byte n (read as signed int8):
//   0..127   => copy the next (n + 1) literal bytes
//   -1..-127 => repeat the next single byte (1 - n) times
//   -128     => no-op (never emitted)

export function packbits(data) {
  const out = [];
  const L = data.length;
  let i = 0;
  while (i < L) {
    // Length of the run starting at i (cap 128).
    let run = 1;
    while (i + run < L && data[i + run] === data[i] && run < 128) run++;
    if (run >= 2) {
      out.push(257 - run); // -(run-1) as unsigned byte => 129..255
      out.push(data[i]);
      i += run;
    } else {
      // Gather literals until a run of >=2 appears (or we hit 128).
      const lit = [];
      let j = i;
      while (j < L && lit.length < 128) {
        let r = 1;
        while (j + r < L && data[j + r] === data[j] && r < 2) r++;
        if (r >= 2) break;
        lit.push(data[j]);
        j++;
      }
      out.push(lit.length - 1); // 0..127
      for (const v of lit) out.push(v);
      i = j;
    }
  }
  return Uint8Array.from(out);
}

export function unpackbits(data, outLen) {
  const out = new Uint8Array(outLen);
  let o = 0, i = 0;
  while (o < outLen) {
    let n = data[i++];
    if (n >= 128) n -= 256; // to signed
    if (n >= 0) {
      for (let k = 0; k <= n && o < outLen; k++) out[o++] = data[i++];
    } else if (n !== -128) {
      const v = data[i++];
      for (let k = 0; k < 1 - n && o < outLen; k++) out[o++] = v;
    }
  }
  return out;
}

// Encode one frame as the on-device blob: [flag][payload...].
//   flag 0 => raw: the literal `raw` bytes follow.
//   flag 1 => packbits: the compressed payload follows.
// Whichever is smaller wins (ties go to raw for a simpler/faster decode).
export function encodeFrame(raw) {
  const packed = packbits(raw);
  if (packed.length < raw.length) {
    return { flag: 1, bytes: Uint8Array.from([1, ...packed]) };
  }
  return { flag: 0, bytes: Uint8Array.from([0, ...raw]) };
}
