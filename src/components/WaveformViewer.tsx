import React, { useEffect, useRef, useState } from 'react';
import { computeWaveformPeaks } from '../audio/echoEngine';

interface WaveformViewerProps {
  audioBuffer: AudioBuffer | null;
  sourceLabel: string;
  inPoint: number;
  outPoint: number;
  isAuditioning: boolean;
  playheadNorm: number;
  onChangeInPoint: (val: number) => void;
  onChangeOutPoint: (val: number) => void;
  onDropAudioFile: (file: File) => void;
}

type DragTarget = 'none' | 'in' | 'out';

export const WaveformViewer: React.FC<WaveformViewerProps> = ({
  audioBuffer,
  sourceLabel,
  inPoint,
  outPoint,
  isAuditioning,
  playheadNorm,
  onChangeInPoint,
  onChangeOutPoint,
  onDropAudioFile,
}) => {
  const containerRef = useRef<HTMLDivElement>(null);
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const [dragTarget, setDragTarget] = useState<DragTarget>('none');
  const [fileDragOver, setFileDragOver] = useState(false);

  const peaks = React.useMemo(() => {
    if (!audioBuffer) return [];
    return computeWaveformPeaks(audioBuffer, 240);
  }, [audioBuffer]);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();
    const dpr = window.devicePixelRatio || 1;
    canvas.width = Math.max(1, Math.floor(rect.width * dpr));
    canvas.height = Math.max(1, Math.floor(rect.height * dpr));

    const ctx = canvas.getContext('2d');
    if (!ctx) return;
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const w = rect.width;
    const h = rect.height;
    ctx.clearRect(0, 0, w, h);

    // Center line
    ctx.strokeStyle = 'rgba(36, 169, 184, 0.22)';
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(0, h * 0.5);
    ctx.lineTo(w, h * 0.5);
    ctx.stroke();

    const inX = inPoint * w;
    const outX = outPoint * w;

    // Selected slice highlight
    ctx.fillStyle = 'rgba(99, 196, 142, 0.12)';
    ctx.fillRect(inX, 0, Math.max(2, outX - inX), h);

    // Waveform bars
    if (peaks.length > 0) {
      const binW = w / peaks.length;
      const midY = h * 0.5;
      const maxHalfH = h * 0.44;

      for (let i = 0; i < peaks.length; i++) {
        const normX = (i + 0.5) / peaks.length;
        const inside = normX >= inPoint && normX <= outPoint;
        const amp = Math.max(0.04, peaks[i]);
        const barH = amp * maxHalfH;
        const x = i * binW;
        const bw = Math.max(1.5, binW - 1.2);

        ctx.fillStyle = inside ? '#24A9B8' : 'rgba(11, 109, 110, 0.55)';
        ctx.fillRect(x, midY - barH, bw, barH * 2);

        if (inside && amp > 0.22) {
          ctx.fillStyle = 'rgba(167, 215, 111, 0.40)';
          ctx.fillRect(x, midY - barH * 0.42, bw, barH * 0.84);
        }
      }
    }

    // 5ms visual micro-fade shoulder ramps
    const fadePx = Math.min(14, (outX - inX) * 0.2);
    if (fadePx > 2) {
      ctx.fillStyle = 'rgba(6, 59, 60, 0.58)';
      ctx.beginPath();
      ctx.moveTo(inX, h);
      ctx.lineTo(inX + fadePx, 0);
      ctx.lineTo(inX, 0);
      ctx.closePath();
      ctx.fill();

      ctx.beginPath();
      ctx.moveTo(outX, h);
      ctx.lineTo(outX - fadePx, 0);
      ctx.lineTo(outX, 0);
      ctx.closePath();
      ctx.fill();
    }

    // Audition playhead
    if (isAuditioning) {
      const playX = inX + playheadNorm * (outX - inX);
      ctx.strokeStyle = '#F3FBF7';
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.moveTo(playX, 0);
      ctx.lineTo(playX, h);
      ctx.stroke();
    }
  }, [peaks, inPoint, outPoint, isAuditioning, playheadNorm]);

  const clientXToNorm = (clientX: number): number => {
    const el = containerRef.current;
    if (!el) return 0;
    const rect = el.getBoundingClientRect();
    return Math.min(1, Math.max(0, (clientX - rect.left) / rect.width));
  };

  const handlePointerDown = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!audioBuffer) return;
    const norm = clientXToNorm(e.clientX);
    const distIn = Math.abs(norm - inPoint);
    const distOut = Math.abs(norm - outPoint);
    const target: DragTarget = distIn <= distOut ? 'in' : 'out';

    e.currentTarget.setPointerCapture(e.pointerId);
    setDragTarget(target);

    if (target === 'in') {
      onChangeInPoint(Math.min(Math.max(0, outPoint - 0.02), norm));
    } else {
      onChangeOutPoint(Math.max(Math.min(1, inPoint + 0.02), norm));
    }
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLDivElement>) => {
    if (dragTarget === 'none') return;
    const norm = clientXToNorm(e.clientX);
    if (dragTarget === 'in') {
      onChangeInPoint(Math.min(Math.max(0, outPoint - 0.02), norm));
    } else {
      onChangeOutPoint(Math.max(Math.min(1, inPoint + 0.02), norm));
    }
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLDivElement>) => {
    if (dragTarget !== 'none') {
      e.currentTarget.releasePointerCapture(e.pointerId);
      setDragTarget('none');
    }
  };

  const sliceMs = audioBuffer
    ? Math.round(audioBuffer.duration * Math.max(0.01, outPoint - inPoint) * 1000)
    : 0;

  return (
    <div
      onDragOver={(e) => {
        e.preventDefault();
        setFileDragOver(true);
      }}
      onDragLeave={() => setFileDragOver(false)}
      onDrop={(e) => {
        e.preventDefault();
        setFileDragOver(false);
        const file = e.dataTransfer.files?.[0];
        if (file) onDropAudioFile(file);
      }}
      className={`liquid-glass-panel rounded-2xl p-4 transition-all duration-150 ${
        fileDragOver ? 'border-[#DDE88E] shadow-[0_0_24px_rgba(221,232,142,0.3)]' : ''
      }`}
    >
      <div className="flex flex-wrap items-center justify-between gap-2 mb-2.5 px-1">
        <span className="text-xs font-bold tracking-wide text-[#F3FBF7] truncate max-w-[60%]">
          {sourceLabel}
        </span>
        <span className="font-mono-tabular text-[11px] font-semibold text-[#DDE88E]">
          {audioBuffer
            ? `SLICE: ${sliceMs} ms · 5ms MICRO-FADE`
            : 'READY FOR .WAV / .MP3 OR LIVE MIC'}
        </span>
      </div>

      <div
        ref={containerRef}
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        className="relative h-36 w-full rounded-xl bg-[#063B3C]/85 border border-[#24A9B8]/30 overflow-hidden cursor-ew-resize select-none touch-none"
      >
        <canvas ref={canvasRef} className="w-full h-full block" />

        {!audioBuffer && (
          <div className="absolute inset-0 flex items-center justify-center pointer-events-none px-4 text-center">
            <p className="text-sm font-semibold text-[#F3FBF7]/80">
              {fileDragOver
                ? 'Drop .WAV, .MP3, or .AIFF file here'
                : 'Drag & drop .WAV / .MP3 here, press Demo Vocal, or hit REC / Capture'}
            </p>
          </div>
        )}

        {/* IN Marker Handle */}
        <div
          style={{ left: `${inPoint * 100}%` }}
          className="absolute top-0 bottom-0 -translate-x-1/2 pointer-events-none flex flex-col items-center"
        >
          <span className="mt-1 px-2 py-0.5 rounded-full text-[10px] font-bold bg-[#63C48E]/85 text-[#063B3C] border border-[#DDE88E]/80 shadow">
            IN
          </span>
          <div className="w-[2px] flex-1 bg-[#63C48E]" />
        </div>

        {/* OUT Marker Handle */}
        <div
          style={{ left: `${outPoint * 100}%` }}
          className="absolute top-0 bottom-0 -translate-x-1/2 pointer-events-none flex flex-col items-center"
        >
          <span className="mt-1 px-2 py-0.5 rounded-full text-[10px] font-bold bg-[#A7D76F]/90 text-[#063B3C] border border-[#DDE88E]/80 shadow">
            OUT
          </span>
          <div className="w-[2px] flex-1 bg-[#A7D76F]" />
        </div>
      </div>
    </div>
  );
};
