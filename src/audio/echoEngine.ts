export type SyncDivision = '1/2' | '1/4' | '1/8' | '1/16';

export interface EchoParams {
  bpm: number;
  division: SyncDivision;
  dotted: boolean;
  feedback: number; // 0..95 (%)
  filter: number;   // 200..18000 (Hz)
  spread: number;   // 0..100 (%)
  dryWet: number;   // 0..100 (%)
  bypass: boolean;
  inPoint: number;  // 0..0.98
  outPoint: number; // 0.02..1
  c1x: number;      // 0.04..0.96
  c1y: number;      // 0..1
  c2x: number;      // 0.04..0.96
  c2y: number;      // 0..1
}

export const NUM_TAPS = 8;

export function evaluateBezierAtX(
  targetX: number,
  c1x: number,
  c1y: number,
  c2x: number,
  c2y: number
): number {
  const x = Math.min(1, Math.max(0, targetX));
  const p0y = 1.0;
  const p3y = 0.04;

  let lo = 0.0;
  let hi = 1.0;
  let u = x;

  for (let iter = 0; iter < 14; iter++) {
    u = 0.5 * (lo + hi);
    const inv = 1.0 - u;
    const bx = 3 * inv * inv * u * c1x + 3 * inv * u * u * c2x + u * u * u;
    if (bx < x) {
      lo = u;
    } else {
      hi = u;
    }
  }

  const inv = 1.0 - u;
  const by =
    inv * inv * inv * p0y +
    3 * inv * inv * u * c1y +
    3 * inv * u * u * c2y +
    u * u * u * p3y;

  return Math.min(1, Math.max(0, by));
}

export function getTapGains(params: Pick<EchoParams, 'c1x' | 'c1y' | 'c2x' | 'c2y'>): number[] {
  const gains: number[] = [];
  for (let i = 0; i < NUM_TAPS; i++) {
    const normX = i / (NUM_TAPS - 1);
    gains.push(evaluateBezierAtX(normX, params.c1x, params.c1y, params.c2x, params.c2y));
  }
  return gains;
}

export function getStepSeconds(bpm: number, division: SyncDivision, dotted: boolean): number {
  const safeBpm = Math.min(300, Math.max(30, bpm));
  let beats = 1.0;
  switch (division) {
    case '1/2':
      beats = 2.0;
      break;
    case '1/4':
      beats = 1.0;
      break;
    case '1/8':
      beats = 0.5;
      break;
    case '1/16':
      beats = 0.25;
      break;
  }
  if (dotted) beats *= 1.5;
  return (60.0 / safeBpm) * beats;
}

export function computeWaveformPeaks(buffer: AudioBuffer, numBins: number): number[] {
  const peaks = new Array<number>(numBins).fill(0);
  const totalSamples = buffer.length;
  if (totalSamples <= 0 || numBins <= 0) return peaks;

  const ch0 = buffer.getChannelData(0);
  const ch1 = buffer.numberOfChannels > 1 ? buffer.getChannelData(1) : ch0;

  for (let b = 0; b < numBins; b++) {
    const start = Math.floor((b * totalSamples) / numBins);
    const end = Math.max(start + 1, Math.floor(((b + 1) * totalSamples) / numBins));
    let maxVal = 0;
    for (let i = start; i < end; i++) {
      const amp = 0.5 * (Math.abs(ch0[i]) + Math.abs(ch1[i]));
      if (amp > maxVal) maxVal = amp;
    }
    peaks[b] = Math.min(1, maxVal);
  }
  return peaks;
}

export function createDemoVocalBuffer(ctx: BaseAudioContext): AudioBuffer {
  const sr = ctx.sampleRate;
  const durationSec = 1.35;
  const length = Math.floor(sr * durationSec);
  const buffer = ctx.createBuffer(2, length, sr);
  const left = buffer.getChannelData(0);
  const right = buffer.getChannelData(1);

  // Two musical vocal-like harmonic syllables ("Ah" -> "Oh") for immediate auditioning
  for (let i = 0; i < length; i++) {
    const t = i / sr;
    let env = 0;
    let f0 = 220;
    let formant1 = 720;
    let formant2 = 1280;

    if (t >= 0.08 && t < 0.44) {
      const local = (t - 0.08) / 0.36;
      env = Math.sin(Math.PI * local) ** 0.75 * 0.88;
      f0 = 246.94 + Math.sin(t * 28) * 3.5; // B3 with gentle vibrato
      formant1 = 750;
      formant2 = 1380;
    } else if (t >= 0.56 && t < 1.12) {
      const local = (t - 0.56) / 0.56;
      env = Math.sin(Math.PI * local) ** 0.85 * 0.95;
      f0 = 293.66 + Math.sin(t * 32) * 4.5; // D4 with vibrato
      formant1 = 520;
      formant2 = 980;
    }

    if (env > 0.0001) {
      let sig = 0;
      for (let h = 1; h <= 14; h++) {
        const freq = f0 * h;
        const d1 = (freq - formant1) / 140;
        const d2 = (freq - formant2) / 210;
        const formantGain = Math.exp(-d1 * d1) * 0.75 + Math.exp(-d2 * d2) * 0.5 + 0.14 / h;
        sig += Math.sin(2 * Math.PI * freq * t) * formantGain;
      }
      const sample = Math.tanh(sig * 0.28) * env;
      left[i] = sample;
      right[i] = sample * 0.96;
    }
  }

  return buffer;
}

export function extractSliceWithMicroFade(
  ctx: BaseAudioContext,
  src: AudioBuffer,
  inPoint: number,
  outPoint: number
): AudioBuffer {
  const total = src.length;
  const inNorm = Math.min(0.98, Math.max(0, inPoint));
  const outNorm = Math.min(1, Math.max(inNorm + 0.01, outPoint));

  const startIdx = Math.min(total - 1, Math.max(0, Math.floor(inNorm * total)));
  const endIdx = Math.min(total, Math.max(startIdx + 1, Math.floor(outNorm * total)));
  const sliceLen = endIdx - startIdx;

  const slice = ctx.createBuffer(2, sliceLen, src.sampleRate);
  const srcL = src.getChannelData(0);
  const srcR = src.numberOfChannels > 1 ? src.getChannelData(1) : srcL;
  const dstL = slice.getChannelData(0);
  const dstR = slice.getChannelData(1);

  const fadeSamples = Math.min(Math.floor(sliceLen / 2), Math.round(0.005 * src.sampleRate));

  for (let i = 0; i < sliceLen; i++) {
    let gain = 1.0;
    if (fadeSamples > 0) {
      if (i < fadeSamples) {
        gain = 0.5 * (1.0 - Math.cos((Math.PI * i) / fadeSamples));
      } else if (i >= sliceLen - fadeSamples) {
        const tail = sliceLen - 1 - i;
        gain = 0.5 * (1.0 - Math.cos((Math.PI * tail) / fadeSamples));
      }
    }
    dstL[i] = srcL[startIdx + i] * gain;
    dstR[i] = srcR[startIdx + i] * gain;
  }

  return slice;
}

function makeTanhCurve(): Float32Array<ArrayBuffer> {
  const samples = 2048;
  const curve = new Float32Array(new ArrayBuffer(samples * 4));
  for (let i = 0; i < samples; i++) {
    const x = (i * 2) / (samples - 1) - 1;
    curve[i] = Math.tanh(x * 1.15);
  }
  return curve;
}

export interface AuditionHandle {
  stop: () => void;
}

export function playAudition(
  ctx: AudioContext,
  sourceBuffer: AudioBuffer,
  params: EchoParams,
  onProgress: (normPos: number) => void,
  onComplete: () => void
): AuditionHandle {
  const slice = extractSliceWithMicroFade(ctx, sourceBuffer, params.inPoint, params.outPoint);
  const stepSec = getStepSeconds(params.bpm, params.division, params.dotted);
  const totalWaitSec = slice.duration + (params.bypass ? 0.05 : stepSec * NUM_TAPS + 0.3);

  const srcNode = ctx.createBufferSource();
  srcNode.buffer = slice;

  const masterOut = ctx.createGain();
  masterOut.gain.value = 0.92;
  masterOut.connect(ctx.destination);

  const mixNorm = params.bypass ? 0 : params.dryWet / 100;
  const dryGain = ctx.createGain();
  dryGain.gain.value = 1 - mixNorm;
  srcNode.connect(dryGain);
  dryGain.connect(masterOut);

  if (!params.bypass && mixNorm > 0.001) {
    const wetSum = ctx.createGain();
    const shaper = ctx.createWaveShaper();
    shaper.curve = makeTanhCurve();

    const hpf = ctx.createBiquadFilter();
    hpf.type = 'highpass';
    hpf.frequency.value = 95;
    hpf.Q.value = 0.707;

    const lpf = ctx.createBiquadFilter();
    lpf.type = 'lowpass';
    lpf.frequency.value = params.filter;
    lpf.Q.value = 0.707;

    const wetGain = ctx.createGain();
    wetGain.gain.value = mixNorm;

    wetSum.connect(shaper);
    shaper.connect(hpf);
    hpf.connect(lpf);
    lpf.connect(wetGain);
    wetGain.connect(masterOut);

    const tapGains = getTapGains(params);
    const fb = params.feedback / 100;
    const spreadNorm = params.spread / 100;

    for (let tap = 0; tap < NUM_TAPS; tap++) {
      const delay = ctx.createDelay(Math.max(0.05, stepSec * (tap + 1) + 0.25));
      delay.delayTime.value = stepSec * (tap + 1);

      const tapGain = ctx.createGain();
      tapGain.gain.value = tapGains[tap] * fb;

      const panner = ctx.createStereoPanner();
      const sign = tap % 2 === 0 ? -1 : 1;
      panner.pan.value = sign * spreadNorm;

      srcNode.connect(delay);
      delay.connect(tapGain);
      tapGain.connect(panner);
      panner.connect(wetSum);
    }
  }

  let stopped = false;
  let rafId = 0;
  const startTime = ctx.currentTime;

  const tick = () => {
    if (stopped) return;
    const elapsed = ctx.currentTime - startTime;
    const sliceProgress = Math.min(1, Math.max(0, elapsed / Math.max(0.01, slice.duration)));
    onProgress(sliceProgress);

    if (elapsed >= totalWaitSec) {
      stopped = true;
      onComplete();
      return;
    }
    rafId = requestAnimationFrame(tick);
  };

  srcNode.start(startTime);
  rafId = requestAnimationFrame(tick);

  return {
    stop: () => {
      if (stopped) return;
      stopped = true;
      cancelAnimationFrame(rafId);
      try {
        srcNode.stop();
        srcNode.disconnect();
        masterOut.disconnect();
      } catch {
        // already stopped
      }
      onComplete();
    },
  };
}

export async function renderEchoToWavBlob(
  sourceBuffer: AudioBuffer,
  params: EchoParams
): Promise<Blob> {
  const sr = sourceBuffer.sampleRate;
  const slice = extractSliceWithMicroFade(
    new OfflineAudioContext(2, 1, sr),
    sourceBuffer,
    params.inPoint,
    params.outPoint
  );

  const stepSec = getStepSeconds(params.bpm, params.division, params.dotted);
  const tailSec = params.bypass ? 0.05 : stepSec * NUM_TAPS + 0.25;
  const totalFrames = Math.ceil((slice.duration + tailSec) * sr);

  const offline = new OfflineAudioContext(2, totalFrames, sr);
  const srcNode = offline.createBufferSource();
  srcNode.buffer = slice;

  const mixNorm = params.bypass ? 0 : params.dryWet / 100;
  const dryGain = offline.createGain();
  dryGain.gain.value = 1 - mixNorm;
  srcNode.connect(dryGain);
  dryGain.connect(offline.destination);

  if (!params.bypass && mixNorm > 0.001) {
    const wetSum = offline.createGain();
    const shaper = offline.createWaveShaper();
    shaper.curve = makeTanhCurve();

    const hpf = offline.createBiquadFilter();
    hpf.type = 'highpass';
    hpf.frequency.value = 95;
    hpf.Q.value = 0.707;

    const lpf = offline.createBiquadFilter();
    lpf.type = 'lowpass';
    lpf.frequency.value = params.filter;
    lpf.Q.value = 0.707;

    const wetGain = offline.createGain();
    wetGain.gain.value = mixNorm;

    wetSum.connect(shaper);
    shaper.connect(hpf);
    hpf.connect(lpf);
    lpf.connect(wetGain);
    wetGain.connect(offline.destination);

    const tapGains = getTapGains(params);
    const fb = params.feedback / 100;
    const spreadNorm = params.spread / 100;

    for (let tap = 0; tap < NUM_TAPS; tap++) {
      const delay = offline.createDelay(Math.max(0.05, stepSec * (tap + 1) + 0.25));
      delay.delayTime.value = stepSec * (tap + 1);

      const tapGain = offline.createGain();
      tapGain.gain.value = tapGains[tap] * fb;

      const panner = offline.createStereoPanner();
      const sign = tap % 2 === 0 ? -1 : 1;
      panner.pan.value = sign * spreadNorm;

      srcNode.connect(delay);
      delay.connect(tapGain);
      tapGain.connect(panner);
      panner.connect(wetSum);
    }
  }

  srcNode.start(0);
  const rendered = await offline.startRendering();
  return encodeAudioBufferTo24BitWav(rendered);
}

function encodeAudioBufferTo24BitWav(buffer: AudioBuffer): Blob {
  const numChannels = 2;
  const numFrames = buffer.length;
  const sampleRate = buffer.sampleRate;
  const bytesPerSample = 3;
  const blockAlign = numChannels * bytesPerSample;
  const dataSize = numFrames * blockAlign;
  const headerSize = 44;

  const ab = new ArrayBuffer(headerSize + dataSize);
  const view = new DataView(ab);

  const writeAscii = (offset: number, str: string) => {
    for (let i = 0; i < str.length; i++) {
      view.setUint8(offset + i, str.charCodeAt(i));
    }
  };

  writeAscii(0, 'RIFF');
  view.setUint32(4, 36 + dataSize, true);
  writeAscii(8, 'WAVE');
  writeAscii(12, 'fmt ');
  view.setUint32(16, 16, true);
  view.setUint16(20, 1, true); // PCM
  view.setUint16(22, numChannels, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * blockAlign, true);
  view.setUint16(32, blockAlign, true);
  view.setUint16(34, 24, true);
  writeAscii(36, 'data');
  view.setUint32(40, dataSize, true);

  const ch0 = buffer.getChannelData(0);
  const ch1 = buffer.numberOfChannels > 1 ? buffer.getChannelData(1) : ch0;

  let offset = headerSize;
  const maxInt24 = 8388607;
  for (let i = 0; i < numFrames; i++) {
    for (let c = 0; c < 2; c++) {
      const sample = c === 0 ? ch0[i] : ch1[i];
      const clamped = Math.max(-0.999999, Math.min(0.999999, sample));
      const intVal = Math.round(clamped * maxInt24);
      view.setUint8(offset, intVal & 0xff);
      view.setUint8(offset + 1, (intVal >> 8) & 0xff);
      view.setUint8(offset + 2, (intVal >> 16) & 0xff);
      offset += 3;
    }
  }

  return new Blob([ab], { type: 'audio/wav' });
}
