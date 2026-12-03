import { Grid } from '../world/grid.js';

// Perception rules for the Listener. No omniscience: every detection needs a valid reason
// (line of sight inside the view cone and range, proximity, or a heard noise).
//
// player: { x, z, hidden, visibility (0..1.4), crouched }
// returns { seen, reason, distance }
export function checkSight(ai, player, grid, diff) {
  const dx = player.x - ai.x, dz = player.z - ai.z;
  const d = Math.hypot(dx, dz);
  if (player.hidden) {
    // Hidden players are invisible unless the Listener watched them hide (handled by brain).
    return { seen: false, reason: 'hidden', distance: d };
  }
  // Proximity: brushing against the player inside 1.6 m, if not separated by a wall.
  if (d < 1.6 && grid.lineOfSight(ai.x, ai.z, player.x, player.z)) return { seen: true, reason: 'proximity', distance: d };
  let range = diff.sightRange * player.visibility * (player.crouched ? 0.65 : 1);
  if (d > range) return { seen: false, reason: 'range', distance: d };
  // View cone (wider while chasing).
  const fwdX = -Math.sin(ai.yaw), fwdZ = -Math.cos(ai.yaw);
  const cos = (fwdX * dx + fwdZ * dz) / (d || 1);
  const half = ((ai.state === 'chase' ? diff.fovDeg + 60 : diff.fovDeg) * Math.PI) / 360;
  if (cos < Math.cos(half)) return { seen: false, reason: 'cone', distance: d };
  if (!grid.lineOfSight(ai.x, ai.z, player.x, player.z)) return { seen: false, reason: 'occluded', distance: d };
  return { seen: true, reason: 'sight', distance: d };
}

// Noise: { x, z, radius, kind }. Walls between cut the effective radius by a third (sound leaks round doors).
export function checkHearing(ai, noise, grid, diff) {
  const d = Math.hypot(noise.x - ai.x, noise.z - ai.z);
  let radius = noise.radius * diff.hearing;
  if (!grid.lineOfSight(ai.x, ai.z, noise.x, noise.z)) radius *= 0.65;
  return d <= radius ? { heard: true, distance: d, loud: noise.radius >= 10 } : { heard: false, distance: d };
}

export const cellOf = (v) => Grid.toCell(v);
