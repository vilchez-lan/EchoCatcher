import React, { useRef, useState } from 'react';
import { getTapGains, NUM_TAPS } from '../audio/echoEngine';

interface BezierEchoCurveProps {
  c1x: number;
  c1y: number;
  c2x: number;
  c2y: number;
  feedback: number;
  onChangeC1: (x: number, y: number) => void;
  onChangeC2: (x: number, y: number) => void;
}

type HandleTarget = 'none' | 'c1' | 'c2';

export const BezierEchoCurve: React.FC<BezierEchoCurveProps> = ({
  c1x,
  c1y,
  c2x,
  c2y,
  feedback,
  onChangeC1,
  onChangeC2,
}) => {
  const svgRef = useRef<SVGSVGElement>(null);
  const [dragging, setDragging] = useState<HandleTarget>('none');

  const W = 420;
  const H = 132;
  const padX = 18;
  const padY = 12;
  const plotW = W - padX * 2;
  const plotH = H - padY * 2;

  const toPlot = (nx: number, ny: number) => ({
    x: padX + Math.min(1, Math.max(0, nx)) * plotW,
    y: padY + plotH - Math.min(1, Math.max(0, ny)) * plotH,
  });

  const fromClient = (clientX: number, clientY: number) => {
    const svg = svgRef.current;
    if (!svg) return { x: 0.5, y: 0.5 };
    const rect = svg.getBoundingClientRect();
    const sx = ((clientX - rect.left) / rect.width) * W;
    const sy = ((clientY - rect.top) / rect.height) * H;
    const nx = Math.min(0.96, Math.max(0.04, (sx - padX) / plotW));
    const ny = Math.min(1, Math.max(0, (padY + plotH - sy) / plotH));
    return { x: nx, y: ny };
  };

  const p0 = toPlot(0, 1);
  const p1 = toPlot(c1x, c1y);
  const p2 = toPlot(c2x, c2y);
  const p3 = toPlot(1, 0.04);

  const tapGains = getTapGains({ c1x, c1y, c2x, c2y });
  const fbNorm = feedback / 100;

  const handlePointerDown = (e: React.PointerEvent<SVGSVGElement>) => {
    const svg = svgRef.current;
    if (!svg) return;
    const rect = svg.getBoundingClientRect();
    const sx = ((e.clientX - rect.left) / rect.width) * W;
    const sy = ((e.clientY - rect.top) / rect.height) * H;

    const d1 = Math.hypot(sx - p1.x, sy - p1.y);
    const d2 = Math.hypot(sx - p2.x, sy - p2.y);
    const target: HandleTarget = d1 <= d2 ? 'c1' : 'c2';

    e.currentTarget.setPointerCapture(e.pointerId);
    setDragging(target);

    const next = fromClient(e.clientX, e.clientY);
    if (target === 'c1') onChangeC1(next.x, next.y);
    else onChangeC2(next.x, next.y);
  };

  const handlePointerMove = (e: React.PointerEvent<SVGSVGElement>) => {
    if (dragging === 'none') return;
    const next = fromClient(e.clientX, e.clientY);
    if (dragging === 'c1') onChangeC1(next.x, next.y);
    else onChangeC2(next.x, next.y);
  };

  const handlePointerUp = (e: React.PointerEvent<SVGSVGElement>) => {
    if (dragging !== 'none') {
      e.currentTarget.releasePointerCapture(e.pointerId);
      setDragging('none');
    }
  };

  return (
    <div className="liquid-glass-panel rounded-2xl p-4 flex flex-col justify-between h-full">
      <div className="flex items-center justify-between gap-2 mb-2 px-1">
        <span className="text-xs font-bold tracking-wider text-[#F3FBF7] uppercase">
          Bezier 8-Tap Echo Decay
        </span>
        <span className="text-[11px] font-medium text-[#DDE88E]">
          Drag crystal nodes to sculpt tail
        </span>
      </div>

      <div className="rounded-xl bg-[#063B3C]/80 border border-[#24A9B8]/30 overflow-hidden">
        <svg
          ref={svgRef}
          viewBox={`0 0 ${W} ${H}`}
          onPointerDown={handlePointerDown}
          onPointerMove={handlePointerMove}
          onPointerUp={handlePointerUp}
          className="w-full h-[142px] block cursor-grab active:cursor-grabbing select-none touch-none"
        >
          <defs>
            <linearGradient id="tapBarGrad" x1="0" y1="0" x2="0" y2="1">
              <stop offset="0%" stopColor="#A7D76F" stopOpacity="0.82" />
              <stop offset="100%" stopColor="#24A9B8" stopOpacity="0.28" />
            </linearGradient>
            <linearGradient id="bezierStroke" x1="0%" y1="0%" x2="100%" y2="0%">
              <stop offset="0%" stopColor="#A7D76F" />
              <stop offset="55%" stopColor="#63C48E" />
              <stop offset="100%" stopColor="#24A9B8" />
            </linearGradient>
          </defs>

          {/* Subtle grid lines */}
          {[0.25, 0.5, 0.75].map((r) => (
            <line
              key={r}
              x1={padX}
              y1={padY + plotH * r}
              x2={padX + plotW}
              y2={padY + plotH * r}
              stroke="#24A9B8"
              strokeOpacity="0.16"
              strokeWidth="1"
            />
          ))}

          {/* 8 rhythmic echo tap bars */}
          {tapGains.map((gain, i) => {
            const barW = 20;
            const normX = i / (NUM_TAPS - 1);
            const cx = padX + normX * (plotW - barW) + barW * 0.5;
            const barH = gain * fbNorm * plotH;
            const y = padY + plotH - barH;
            return (
              <g key={i}>
                {barH > 2 && (
                  <>
                    <rect
                      x={cx - barW * 0.5}
                      y={y}
                      width={barW}
                      height={barH}
                      rx="4"
                      fill="url(#tapBarGrad)"
                    />
                    <rect
                      x={cx - barW * 0.5}
                      y={y}
                      width={barW}
                      height="2.5"
                      rx="1.2"
                      fill="#DDE88E"
                      fillOpacity="0.92"
                    />
                  </>
                )}
                <text
                  x={cx}
                  y={padY + plotH - 4}
                  textAnchor="middle"
                  fontSize="9.5"
                  fontWeight="700"
                  fill="#F3FBF7"
                  fillOpacity="0.6"
                >
                  {i + 1}
                </text>
              </g>
            );
          })}

          {/* Guide tethers */}
          <line x1={p0.x} y1={p0.y} x2={p1.x} y2={p1.y} stroke="#DDE88E" strokeOpacity="0.35" strokeWidth="1.2" />
          <line x1={p3.x} y1={p3.y} x2={p2.x} y2={p2.y} stroke="#DDE88E" strokeOpacity="0.35" strokeWidth="1.2" />

          {/* Cubic Bezier glow + curve */}
          <path
            d={`M ${p0.x} ${p0.y} C ${p1.x} ${p1.y}, ${p2.x} ${p2.y}, ${p3.x} ${p3.y}`}
            fill="none"
            stroke="#63C48E"
            strokeOpacity="0.32"
            strokeWidth="6"
            strokeLinecap="round"
          />
          <path
            d={`M ${p0.x} ${p0.y} C ${p1.x} ${p1.y}, ${p2.x} ${p2.y}, ${p3.x} ${p3.y}`}
            fill="none"
            stroke="url(#bezierStroke)"
            strokeWidth="2.6"
            strokeLinecap="round"
          />

          {/* Interactive crystal control nodes */}
          {[
            { pt: p1, active: dragging === 'c1' },
            { pt: p2, active: dragging === 'c2' },
          ].map((node, idx) => (
            <g key={idx}>
              <circle
                cx={node.pt.x}
                cy={node.pt.y}
                r={node.active ? 8.5 : 7}
                fill="#0B6D6E"
                fillOpacity="0.88"
                stroke="#DDE88E"
                strokeWidth="1.5"
              />
              <circle
                cx={node.pt.x}
                cy={node.pt.y}
                r="2.6"
                fill={node.active ? '#F3FBF7' : '#DDE88E'}
              />
            </g>
          ))}
        </svg>
      </div>
    </div>
  );
};
