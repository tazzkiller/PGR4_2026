// The game's depth of field, the photo mode's focus (pixel shader 63995FAA5051473E, local change,
// 23/11/2026, put back on 23/12/2026). sub_8283D2A8 draws it twice, along x then along y, over the
// whole 1280x720 image. The game's shader, at each pixel: the depth of tf1 made a distance z
// (z = c154.x / (c154.y - depth)), the blur's size |1/z - c155.x| (c155.x the focus's 1/distance,
// Camera.Photo.InvDepth), five taps of tf0 at uv + size * c156 to c160 (the game's
// (i - 2) * (20 / FStop) / (its width / 2)), their mean by c255.x.
//
// Its taps are spaced for its own 1280x720 image (the probe, 23/11: 7.7 of its texels per unit of
// the size, as many host texels times the scale). At a draw resolution scale N the image under them
// is N times as fine, and a tap, one host texel's sample, misses what lies between: five copies
// where the game had a blur. Here each tap is the mean of N x N samples spread over one of the
// game's texels around it, the footprint the game's sample of its own image took: at the scale 1
// one sample, the game's shader exactly. N is the bound image's width over the game's (its fetch
// constant), so any scale. pgr4_dof_scale_taps (ShaderReplacer::ClassifyFiles): drawn only while
// pgr4_native_dof_scale_taps is on, the game's shader otherwise.
//
// That footprint is never wider than the gap between two taps (24/12/2026, Tazz: the point in focus
// less sharp than before), as it is there to fill that gap. In focus the size is 0: the game's five
// taps fall on the pixel itself and leave it as it is, while a whole texel of the game's took 60 %
// of its fine detail at the scale 2 (computed on a capture). From a gap of one of the game's texels
// on, nothing changes.

// In the photo mode (24/12/2026, Tazz: the dashboard's blur made of separate copies, then « oui
// comble »): the gaps between the five taps are read too, along the pass's axis. The game's five
// copies are up to dozens of its pixels apart on what is far from the focus (6.6 for a dashboard at
// 0.6 m, focus at 103 m, aperture 10; as much of the far background with the focus near) and show as
// copies, on the console too. Each tap is then the mean of the samples, one per host texel, over the
// gap around it: the same extent and centers, no gap. A gap of one host texel or less is the game's
// five taps exactly, so the point in focus stays as it is. Not the game's look, so a choice of its
// own: pgr4_native_dof_fill (draw.cpp gives it in pgr4_dirt.z, 1 in the photo mode only; the game's
// other cameras may have a focus of their own, sub_824BF840). Cost on an RTX 4070 Ti, both passes,
// the whole image a dashboard: 0.38 to 0.85 ms at 2560x1440, 1.68 to 2.74 ms at 3840x2160.

// Up to the largest scale (pgr4_native_resolution_scale 1 to 4).
static const uint kMaxScale = 4;
// Samples per tap at most, to bound the cost of what almost touches the camera (over 64 host texels
// between two taps, the samples are more than one apart).
static const uint kMaxFill = 64;

float4 Tap(float2 uv, uint n, float2 texel) {
  float4 sum = 0;  // n 1, or in focus: o * texel is 0, the game's own read
  [loop] for (uint y = 0; y < n; ++y)
  [loop] for (uint x = 0; x < n; ++x) {
    const float2 o = (float2(x, y) + 0.5) / float(n) - 0.5;  // within one of the game's texels
    sum += TEX2D(0, uv + o * texel);
  }
  return sum / float(n * n);
}

float4 Shade(XeInput i) {
  const float2 uv = i.r0.xy;
  // The game's: the blur's size from the pixel's own depth.
  const float depth = TEX2D(1, uv).x;
  const float z = c154.x / (c154.y - depth);
  const float size = abs(1.0 / z - c155.x);
  // The scale: the bound image's host width over the game's (fetch constant 0, dword 2: its
  // width - 1 in bits 0-12, its height - 1 in bits 13-25).
  uint w, h, layers;
  XE_TEXTURE_TF0.GetDimensions(w, h, layers);
  const uint fetch_size = xe_fetch_constants[0].z;
  const float2 guest = float2((fetch_size & 0x1FFFu) + 1u, ((fetch_size >> 13) & 0x1FFFu) + 1u);
  const uint n = clamp(uint(round(float(w) / guest.x)), 1u, kMaxScale);
  float4 sum = 0;
  if (pgr4_dirt.z > 0.5) {
    const float2 apart = size * (c157.xy - c156.xy);  // between two taps, along the pass's axis
    const uint m = clamp(uint(ceil(length(apart * float2(w, h)))), 1u, kMaxFill);
    [loop] for (uint k = 0; k < 5u * m; ++k)
      sum += TEX2D_LEVEL(0, uv + size * c156.xy + apart * ((float(k) + 0.5) / float(m) - 0.5), 0.0);
    sum /= float(m);
  } else {
    // One of the game's texels, or the gap between two taps where that is less (0 in focus).
    const float gap = size * length((c157.xy - c156.xy) * guest);
    const float2 texel = min(gap, 1.0) / guest;
    sum = Tap(uv + size * c156.xy, n, texel);
    sum += Tap(uv + size * c157.xy, n, texel);
    sum += Tap(uv + size * c158.xy, n, texel);
    sum += Tap(uv + size * c159.xy, n, texel);
    sum += Tap(uv + size * c160.xy, n, texel);
  }
  return sum * c255.x;
}
