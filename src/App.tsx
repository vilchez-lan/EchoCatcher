import React, { useEffect, useRef, useState } from 'react';
import { Download, Mic, Play, Power, Square, Upload, Waves } from 'lucide-react';
import {
  AuditionHandle,
  createDemoVocalBuffer,
  EchoParams,
  playAudition,
  renderEchoToWavBlob,
  SyncDivision,
} from './audio/echoEngine';
import { BezierEchoCurve } from './components/BezierEchoCurve';
import { LiquidGlassKnob } from './components/LiquidGlassKnob';
import { WaveformViewer } from './components/WaveformViewer';

const DIVISIONS: SyncDivision[] = ['1/2', '1/4', '1/8', '1/16'];

export default function App() {
  const audioCtxRef = useRef<AudioContext | null>(null);
  const auditionRef = useRef<AuditionHandle | null>(null);
  const mediaRecorderRef = useRef<MediaRecorder | null>(null);
  const mediaStreamRef = useRef<MediaStream | null>(null);
  const fileInputRef = useRef<HTMLInputElement | null>(null);

  const [audioBuffer, setAudioBuffer] = useState<AudioBuffer | null>(null);
  const [sourceLabel, setSourceLabel] = useState('SYNTH VOCAL DEMO ("AH-OH")');
  const [isRecording, setIsRecording] = useState(false);
  const [isAuditioning, setIsAuditioning] = useState(false);
  const [playheadNorm, setPlayheadNorm] = useState(0);
  const [isExporting, setIsExporting] = useState(false);
  const [feedbackNotice, setFeedbackNotice] = useState<string | null>(null);

  const [params, setParams] = useState<EchoParams>({
    bpm: 120,
    division: '1/4',
    dotted: false,
    feedback: 55,
    filter: 5200,
    spread: 60,
    dryWet: 45,
    bypass: false,
    inPoint: 0.04,
    outPoint: 0.92,
    c1x: 0.25,
    c1y: 0.78,
    c2x: 0.70,
    c2y: 0.22,
  });

  const getAudioContext = async (): Promise<AudioContext> => {
    if (!audioCtxRef.current) {
      const AudioCtx = window.AudioContext || (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
      audioCtxRef.current = new AudioCtx();
    }
    if (audioCtxRef.current.state === 'suspended') {
      await audioCtxRef.current.resume();
    }
    return audioCtxRef.current;
  };

  // Preload clean synthesized vocal throw sample on mount so the UI is immediately interactive
  useEffect(() => {
    const offline = new OfflineAudioContext(2, Math.floor(44100 * 1.35), 44100);
    setAudioBuffer(createDemoVocalBuffer(offline));
  }, []);

  useEffect(() => {
    return () => {
      auditionRef.current?.stop();
      mediaStreamRef.current?.getTracks().forEach((t) => t.stop());
      audioCtxRef.current?.close().catch(() => undefined);
    };
  }, []);

  const stopAudition = () => {
    auditionRef.current?.stop();
    auditionRef.current = null;
    setIsAuditioning(false);
    setPlayheadNorm(0);
  };

  const handleToggleAudition = async () => {
    if (isAuditioning) {
      stopAudition();
      return;
    }
    if (!audioBuffer) return;

    const ctx = await getAudioContext();
    setIsAuditioning(true);
    setPlayheadNorm(0);

    auditionRef.current = playAudition(
      ctx,
      audioBuffer,
      params,
      (pos) => setPlayheadNorm(pos),
      () => {
        setIsAuditioning(false);
        setPlayheadNorm(0);
        auditionRef.current = null;
      }
    );
  };

  const handleLoadAudioFile = async (file: File) => {
    stopAudition();
    setFeedbackNotice(null);
    try {
      const arrayBuf = await file.arrayBuffer();
      const ctx = await getAudioContext();
      const decoded = await ctx.decodeAudioData(arrayBuf.slice(0));
      setAudioBuffer(decoded);
      setSourceLabel(file.name.toUpperCase());
      setParams((prev) => ({ ...prev, inPoint: 0.0, outPoint: 1.0 }));
    } catch {
      setFeedbackNotice('Could not decode file. Please use a valid .WAV, .MP3, or .AIFF file.');
    }
  };

  const handleLoadDemoVocal = async () => {
    stopAudition();
    setFeedbackNotice(null);
    const offline = new OfflineAudioContext(2, Math.floor(44100 * 1.35), 44100);
    setAudioBuffer(createDemoVocalBuffer(offline));
    setSourceLabel('SYNTH VOCAL DEMO ("AH-OH")');
    setParams((prev) => ({ ...prev, inPoint: 0.04, outPoint: 0.92 }));
  };

  const handleToggleCapture = async () => {
    if (isRecording) {
      mediaRecorderRef.current?.stop();
      return;
    }

    stopAudition();
    setFeedbackNotice(null);

    if (!navigator.mediaDevices?.getUserMedia) {
      setFeedbackNotice('Microphone capture is not supported in this browser.');
      return;
    }

    try {
      const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
      mediaStreamRef.current = stream;
      const chunks: BlobPart[] = [];
      const recorder = new MediaRecorder(stream);
      mediaRecorderRef.current = recorder;

      recorder.ondataavailable = (ev) => {
        if (ev.data.size > 0) chunks.push(ev.data);
      };

      recorder.onstop = async () => {
        setIsRecording(false);
        stream.getTracks().forEach((t) => t.stop());
        mediaStreamRef.current = null;
        try {
          const blob = new Blob(chunks, { type: recorder.mimeType || 'audio/webm' });
          const ab = await blob.arrayBuffer();
          const ctx = await getAudioContext();
          const decoded = await ctx.decodeAudioData(ab);
          setAudioBuffer(decoded);
          setSourceLabel(`LIVE CAPTURE (${decoded.duration.toFixed(2)} s)`);
          setParams((prev) => ({ ...prev, inPoint: 0.0, outPoint: 1.0 }));
        } catch {
          setFeedbackNotice('Captured audio could not be decoded.');
        }
      };

      recorder.start();
      setIsRecording(true);
    } catch {
      setFeedbackNotice('Microphone access denied. Load a .WAV/.MP3 or use Demo Vocal.');
    }
  };

  const handleExportWav = async () => {
    if (!audioBuffer || isExporting) return;
    setIsExporting(true);
    setFeedbackNotice(null);
    try {
      const wavBlob = await renderEchoToWavBlob(audioBuffer, params);
      const url = URL.createObjectURL(wavBlob);
      const a = document.createElement('a');
      a.href = url;
      a.download = `EchoCatcher_${Math.round(params.bpm)}BPM_${params.division.replace('/', '-')}.wav`;
      document.body.appendChild(a);
      a.click();
      a.remove();
      URL.revokeObjectURL(url);
      setFeedbackNotice('24-bit WAV rendered and downloaded.');
    } catch {
      setFeedbackNotice('Failed to render WAV export.');
    } finally {
      setIsExporting(false);
    }
  };

  return (
    <div
      className="min-h-screen w-full flex flex-col items-center justify-center p-4 sm:p-6 lg:p-8"
      style={{
        background:
          'radial-gradient(circle at 16% 18%, rgba(36, 169, 184, 0.25) 0%, transparent 45%), radial-gradient(circle at 86% 82%, rgba(99, 196, 142, 0.18) 0%, transparent 48%), linear-gradient(155deg, #0B6D6E 0%, #063B3C 100%)',
      }}
    >
      <main className="w-full max-w-[1040px] liquid-glass-panel rounded-[26px] p-5 sm:p-7 space-y-5">
        {/* Top Header */}
        <header className="flex flex-wrap items-center justify-between gap-4">
          <div className="flex items-center gap-4">
            <div className="w-10 h-10 rounded-2xl liquid-glass-capsule-active flex items-center justify-center shrink-0">
              <Waves className="w-5 h-5 text-[#F3FBF7]" />
            </div>
            <div>
              <h1 className="text-xl sm:text-2xl font-extrabold tracking-tight text-[#F3FBF7] leading-none">
                ECHO CATCHER
              </h1>
              <p className="text-[11px] font-semibold tracking-[0.12em] text-[#A7D76F] mt-1 uppercase">
                Liquid Glass Vocal Throw · Ocean Breeze
              </p>
            </div>
          </div>

          <div className="flex flex-wrap items-center gap-2.5">
            {/* BPM Control */}
            <label className="liquid-glass-capsule rounded-full px-3.5 py-1.5 flex items-center gap-2 text-xs font-bold text-[#DDE88E]">
              <span>BPM</span>
              <input
                type="number"
                min={40}
                max={240}
                value={params.bpm}
                onChange={(e) => {
                  const val = Number(e.target.value);
                  if (!Number.isNaN(val)) {
                    setParams((prev) => ({ ...prev, bpm: Math.min(240, Math.max(40, val)) }));
                  }
                }}
                className="font-mono-tabular w-12 bg-transparent text-right text-[#F3FBF7] focus:outline-none"
              />
            </label>

            <button
              type="button"
              onClick={handleToggleCapture}
              className={`rounded-full px-4 py-2 text-xs font-bold flex items-center gap-1.5 whitespace-nowrap cursor-pointer ${
                isRecording ? 'liquid-glass-capsule-active text-[#F3FBF7]' : 'liquid-glass-capsule text-[#F3FBF7]'
              }`}
            >
              {isRecording ? <Square className="w-3.5 h-3.5" /> : <Mic className="w-3.5 h-3.5 text-[#A7D76F]" />}
              {isRecording ? 'Stop Capture' : 'REC / Capture'}
            </button>

            <button
              type="button"
              onClick={() => fileInputRef.current?.click()}
              className="liquid-glass-capsule rounded-full px-4 py-2 text-xs font-bold text-[#F3FBF7] flex items-center gap-1.5 whitespace-nowrap cursor-pointer"
            >
              <Upload className="w-3.5 h-3.5 text-[#24A9B8]" />
              Load WAV / MP3
            </button>
            <input
              ref={fileInputRef}
              type="file"
              accept=".wav,.mp3,.aif,.aiff,audio/*"
              className="hidden"
              onChange={(e) => {
                const file = e.target.files?.[0];
                if (file) handleLoadAudioFile(file);
                e.target.value = '';
              }}
            />

            <button
              type="button"
              onClick={handleLoadDemoVocal}
              className="liquid-glass-capsule rounded-full px-3.5 py-2 text-xs font-bold text-[#DDE88E] whitespace-nowrap cursor-pointer"
            >
              Demo Vocal
            </button>

            <button
              type="button"
              onClick={handleToggleAudition}
              disabled={!audioBuffer}
              className={`rounded-full px-4 py-2 text-xs font-bold flex items-center gap-1.5 whitespace-nowrap cursor-pointer disabled:opacity-45 ${
                isAuditioning ? 'liquid-glass-capsule-active text-[#F3FBF7]' : 'liquid-glass-capsule text-[#F3FBF7]'
              }`}
            >
              {isAuditioning ? <Square className="w-3.5 h-3.5" /> : <Play className="w-3.5 h-3.5 text-[#63C48E]" />}
              {isAuditioning ? 'Stop' : 'Audition'}
            </button>

            <button
              type="button"
              onClick={() => setParams((prev) => ({ ...prev, bypass: !prev.bypass }))}
              className={`rounded-full px-4 py-2 text-xs font-bold flex items-center gap-1.5 whitespace-nowrap cursor-pointer ${
                params.bypass ? 'liquid-glass-capsule-active text-[#DDE88E]' : 'liquid-glass-capsule text-[#F3FBF7]'
              }`}
            >
              <Power className="w-3.5 h-3.5" />
              Bypass
            </button>
          </div>
        </header>

        {/* Waveform Slice Viewer */}
        <WaveformViewer
          audioBuffer={audioBuffer}
          sourceLabel={sourceLabel}
          inPoint={params.inPoint}
          outPoint={params.outPoint}
          isAuditioning={isAuditioning}
          playheadNorm={playheadNorm}
          onChangeInPoint={(val) => setParams((prev) => ({ ...prev, inPoint: val }))}
          onChangeOutPoint={(val) => setParams((prev) => ({ ...prev, outPoint: val }))}
          onDropAudioFile={handleLoadAudioFile}
        />

        {/* Middle Split: Bezier Curve + Host Sync & WAV Export */}
        <section className="grid grid-cols-1 lg:grid-cols-12 gap-4 items-stretch">
          <div className="lg:col-span-7">
            <BezierEchoCurve
              c1x={params.c1x}
              c1y={params.c1y}
              c2x={params.c2x}
              c2y={params.c2y}
              feedback={params.feedback}
              onChangeC1={(x, y) => setParams((prev) => ({ ...prev, c1x: x, c1y: y }))}
              onChangeC2={(x, y) => setParams((prev) => ({ ...prev, c2x: x, c2y: y }))}
            />
          </div>

          <div className="lg:col-span-5 liquid-glass-panel rounded-2xl p-4 flex flex-col justify-between gap-4">
            <div>
              <div className="flex items-center justify-between mb-2.5 px-1">
                <span className="text-xs font-bold tracking-wider text-[#F3FBF7] uppercase">
                  Rhythmic Sync Division
                </span>
                <span className="font-mono-tabular text-[11px] font-semibold text-[#DDE88E]">
                  {params.division}
                  {params.dotted ? ' DOTTED' : ''}
                </span>
              </div>

              <div className="grid grid-cols-5 gap-2">
                {DIVISIONS.map((div) => {
                  const active = params.division === div;
                  return (
                    <button
                      key={div}
                      type="button"
                      onClick={() => setParams((prev) => ({ ...prev, division: div }))}
                      className={`rounded-full py-2 text-xs font-bold cursor-pointer ${
                        active ? 'liquid-glass-capsule-active text-[#F3FBF7]' : 'liquid-glass-capsule text-[#F3FBF7]/85'
                      }`}
                    >
                      {div}
                    </button>
                  );
                })}
                <button
                  type="button"
                  onClick={() => setParams((prev) => ({ ...prev, dotted: !prev.dotted }))}
                  className={`rounded-full py-2 text-[11px] font-bold cursor-pointer ${
                    params.dotted
                      ? 'liquid-glass-capsule-active text-[#DDE88E]'
                      : 'liquid-glass-capsule text-[#F3FBF7]/85'
                  }`}
                >
                  DOTTED
                </button>
              </div>
            </div>

            <button
              type="button"
              onClick={handleExportWav}
              disabled={!audioBuffer || isExporting}
              className="liquid-glass-capsule-active rounded-full px-5 py-3.5 flex items-center gap-3.5 text-left cursor-pointer disabled:opacity-45"
            >
              <div className="w-9 h-9 rounded-xl border border-[#DDE88E]/70 bg-[#063B3C]/65 flex items-center justify-center shrink-0">
                <Download className="w-4 h-4 text-[#DDE88E]" />
              </div>
              <div className="min-w-0">
                <div className="text-sm font-extrabold tracking-wide text-[#F3FBF7]">
                  {isExporting ? 'RENDERING 24-BIT WAV...' : 'EXPORT PROCESSED .WAV'}
                </div>
                <div className="text-[11px] font-medium text-[#DDE88E] truncate">
                  {feedbackNotice ?? 'Renders slice + 8 Bezier echoes offline for FL Studio'}
                </div>
              </div>
            </button>
          </div>
        </section>

        {/* Bottom Strip: 4 Liquid Glass Rotary Knobs */}
        <section className="liquid-glass-panel rounded-2xl py-4 px-6">
          <div className="grid grid-cols-2 sm:grid-cols-4 gap-6 justify-items-center">
            <LiquidGlassKnob
              label="Feedback"
              value={params.feedback}
              min={0}
              max={95}
              defaultValue={55}
              disabled={params.bypass}
              formatValue={(v) => `${v.toFixed(0)} %`}
              onChange={(v) => setParams((prev) => ({ ...prev, feedback: v }))}
            />
            <LiquidGlassKnob
              label="Filter"
              value={params.filter}
              min={200}
              max={18000}
              defaultValue={5200}
              logarithmic
              disabled={params.bypass}
              formatValue={(v) => (v >= 1000 ? `${(v / 1000).toFixed(2)} kHz` : `${Math.round(v)} Hz`)}
              onChange={(v) => setParams((prev) => ({ ...prev, filter: v }))}
            />
            <LiquidGlassKnob
              label="Spread"
              value={params.spread}
              min={0}
              max={100}
              defaultValue={60}
              disabled={params.bypass}
              formatValue={(v) => `${v.toFixed(0)} %`}
              onChange={(v) => setParams((prev) => ({ ...prev, spread: v }))}
            />
            <LiquidGlassKnob
              label="Dry / Wet"
              value={params.dryWet}
              min={0}
              max={100}
              defaultValue={45}
              disabled={params.bypass}
              formatValue={(v) => `${v.toFixed(0)} %`}
              onChange={(v) => setParams((prev) => ({ ...prev, dryWet: v }))}
            />
          </div>
        </section>
      </main>
    </div>
  );
}
