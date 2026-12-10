import React, { useRef, useState } from 'react';

interface LiquidGlassKnobProps {
  label: string;
  value: number;
  min: number;
  max: number;
  defaultValue: number;
  logarithmic?: boolean;
  disabled?: boolean;
  formatValue: (val: number) => string;
  onChange: (val: number) => void;
}

export const LiquidGlassKnob: React.FC<LiquidGlassKnobProps> = ({
  label,
  value,
  min,
  max,
  defaultValue,
  logarithmic = false,
  disabled = false,
  formatValue,
  onChange,
}) => {
  const [dragging, setDragging] = useState(false);
  const dragStartRef = useRef<{ y: number; norm: number }>({ y: 0, norm: 0 });

  const toNorm = (v: number): number => {
    const clamped = Math.min(max, Math.max(min, v));
    if (logarithmic && min > 0) {
      return Math.log(clamped / min) / Math.log(max / min);
    }
    return (clamped - min) / (max - min);
  };

  const fromNorm = (n: number): number => {
    const clamped = Math.min(1, Math.max(0, n));
    if (logarithmic && min > 0) {
      return min * Math.pow(max / min, clamped);
    }
    return min + clamped * (max - min);
  };

  const norm = toNorm(value);
  const startAngleDeg = -135;
  const endAngleDeg = 135;
  const currentAngleDeg = startAngleDeg + norm * (endAngleDeg - startAngleDeg);

  const describeArc = (cx: number, cy: number, r: number, startDeg: number, endDeg: number) => {
    const toRad = (deg: number) => ((deg - 90) * Math.PI) / 180;
    const x1 = cx + r * Math.cos(toRad(startDeg));
    const y1 = cy + r * Math.sin(toRad(startDeg));
    const x2 = cx + r * Math.cos(toRad(endDeg));
    const y2 = cy + r * Math.sin(toRad(endDeg));
    const largeArc = Math.abs(endDeg - startDeg) > 180 ? 1 : 0;
    return `M ${x1} ${y1} A ${r} ${r} 0 ${largeArc} 1 ${x2} ${y2}`;
  };

  const handlePointerDown = (e: React.PointerEvent<HTMLDivElement>) => {
    if (disabled) return;
    e.currentTarget.setPointerCapture(e.pointerId);
    setDragging(true);
    dragStartRef.current = { y: e.clientY, norm };
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!dragging || disabled) return;
    const deltaY = dragStartRef.current.y - e.clientY;
    const sensitivity = e.shiftKey ? 450 : 170;
    const nextNorm = Math.min(1, Math.max(0, dragStartRef.current.norm + deltaY / sensitivity));
    onChange(fromNorm(nextNorm));
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLDivElement>) => {
    if (dragging) {
      e.currentTarget.releasePointerCapture(e.pointerId);
      setDragging(false);
    }
  };

  const handleWheel = (e: React.WheelEvent<HTMLDivElement>) => {
    if (disabled) return;
    e.preventDefault();
    const step = e.deltaY < 0 ? 0.025 : -0.025;
    onChange(fromNorm(norm + step));
  };

  const rad = ((currentAngleDeg - 90) * Math.PI) / 180;
  const cx = 44;
  const cy = 44;
  const indicatorR = 20;
  const ix = cx + indicatorR * Math.cos(rad);
  const iy = cy + indicatorR * Math.sin(rad);
  const sx = cx + 7 * Math.cos(rad);
  const sy = cy + 7 * Math.sin(rad);

  return (
    <div
      className={`flex flex-col items-center select-none transition-opacity duration-150 ${
        disabled ? 'opacity-45' : 'opacity-100'
      }`}
    >
      <span className="text-[11px] font-bold tracking-[0.09em] text-[#F3FBF7] mb-1.5 uppercase">
        {label}
      </span>

      <div
        role="slider"
        tabIndex={disabled ? -1 : 0}
        aria-label={label}
        aria-valuemin={min}
        aria-valuemax={max}
        aria-valuenow={Math.round(value)}
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        onWheel={handleWheel}
        onDoubleClick={() => !disabled && onChange(defaultValue)}
        onKeyDown={(e) => {
          if (disabled) return;
          if (e.key === 'ArrowUp' || e.key === 'ArrowRight') {
            e.preventDefault();
            onChange(fromNorm(norm + 0.03));
          } else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') {
            e.preventDefault();
            onChange(fromNorm(norm - 0.03));
          }
        }}
        className="relative w-[88px] h-[88px] cursor-ns-resize touch-none rounded-full focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[#DDE88E]"
      >
        <svg width="88" height="88" viewBox="0 0 88 88" className="overflow-visible">
          <defs>
            <linearGradient id={`arc-${label}`} x1="0%" y1="100%" x2="100%" y2="0%">
              <stop offset="0%" stopColor="#24A9B8" />
              <stop offset="55%" stopColor="#63C48E" />
              <stop offset="100%" stopColor="#A7D76F" />
            </linearGradient>
            <linearGradient id={`rim-${label}`} x1="0%" y1="0%" x2="100%" y2="100%">
              <stop offset="0%" stopColor="#DDE88E" stopOpacity="0.85" />
              <stop offset="45%" stopColor="#24A9B8" stopOpacity="0.45" />
              <stop offset="100%" stopColor="#F3FBF7" stopOpacity="0.24" />
            </linearGradient>
            <linearGradient id={`glass-${label}`} x1="0%" y1="0%" x2="0%" y2="100%">
              <stop offset="0%" stopColor="#0B6D6E" stopOpacity="0.82" />
              <stop offset="100%" stopColor="#063B3C" stopOpacity="0.95" />
            </linearGradient>
          </defs>

          {/* Background track */}
          <path
            d={describeArc(cx, cy, 38, startAngleDeg, endAngleDeg)}
            fill="none"
            stroke="#063B3C"
            strokeOpacity="0.9"
            strokeWidth="4.5"
            strokeLinecap="round"
          />

          {/* Active arc */}
          {norm > 0.004 && (
            <path
              d={describeArc(cx, cy, 38, startAngleDeg, currentAngleDeg)}
              fill="none"
              stroke={`url(#arc-${label})`}
              strokeWidth="4.5"
              strokeLinecap="round"
            />
          )}

          {/* Liquid glass dial core */}
          <circle
            cx={cx}
            cy={cy}
            r="29"
            fill={`url(#glass-${label})`}
            stroke={`url(#rim-${label})`}
            strokeWidth="1.5"
          />

          {/* Specular top meniscus sheen */}
          <ellipse cx={cx} cy={cy - 13} rx="18" ry="8" fill="#DDE88E" fillOpacity="0.14" />

          {/* Indicator line & luminous pip */}
          <line
            x1={sx}
            y1={sy}
            x2={ix}
            y2={iy}
            stroke="#F3FBF7"
            strokeWidth="2.3"
            strokeLinecap="round"
          />
          <circle cx={ix} cy={iy} r="2.8" fill="#DDE88E" />
        </svg>
      </div>

      <span className="font-mono-tabular mt-1 px-2.5 py-0.5 rounded-full text-[11px] font-semibold text-[#F3FBF7] bg-[#063B3C]/80 border border-[#24A9B8]/40">
        {formatValue(value)}
      </span>
    </div>
  );
};
