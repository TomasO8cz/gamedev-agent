import * as THREE from 'three';

// Visual body of THE LISTENER: tall, thin, faceless, with an enlarged listening head.
// Pure view: copies position/state from ListenerBrain each frame.
export function createListenerView() {
  const root = new THREE.Group();
  root.visible = false;
  const skin = new THREE.MeshLambertMaterial({ color: 0x0b0b0d, transparent: true, opacity: 1 });
  const add = (geo, x, y, z) => { const m = new THREE.Mesh(geo, skin); m.position.set(x, y, z); root.add(m); return m; };
  const torso = add(new THREE.CylinderGeometry(0.16, 0.24, 1.1, 8), 0, 1.55, 0);
  add(new THREE.CylinderGeometry(0.1, 0.12, 0.25, 6), 0, 2.2, 0);
  const head = add(new THREE.SphereGeometry(0.26, 12, 10), 0, 2.45, 0);
  head.scale.set(0.8, 1.35, 1.0);
  const earL = add(new THREE.SphereGeometry(0.12, 8, 6), -0.24, 2.45, 0); earL.scale.set(0.5, 1.6, 1.0);
  const earR = add(new THREE.SphereGeometry(0.12, 8, 6), 0.24, 2.45, 0); earR.scale.set(0.5, 1.6, 1.0);
  const limb = new THREE.CylinderGeometry(0.035, 0.05, 1.5, 5);
  limb.translate(0, -0.75, 0);
  const armL = add(limb, -0.28, 2.05, 0), armR = add(limb.clone(), 0.28, 2.05, 0);
  const leg = new THREE.CylinderGeometry(0.05, 0.07, 1.05, 5); leg.translate(0, -0.52, 0);
  const legL = add(leg, -0.1, 1.05, 0), legR = add(leg.clone(), 0.1, 1.05, 0);
  // Pale pin-prick "mouth" where a face should be - the only bright point.
  const mouth = new THREE.Mesh(new THREE.SphereGeometry(0.025, 6, 4), new THREE.MeshBasicMaterial({ color: 0xc8c0b0 }));
  mouth.position.set(0, 2.36, -0.2); root.add(mouth);

  let marker = null, line = null, shadow = false;
  let walk = 0;
  return {
    root,
    setShadow(on) { shadow = on; skin.opacity = on ? 0.55 : 1; mouth.visible = !on; },
    update(dt, brain, time) {
      root.visible = brain.visible;
      if (!brain.visible) return;
      root.position.set(brain.x, 0, brain.z);
      root.rotation.y = brain.yaw;
      const moving = brain.speed > 0.1 && brain.state !== 'manifest';
      walk += dt * (moving ? brain.speed * 2.2 : 0);
      const sw = Math.sin(walk) * (moving ? 0.45 : 0);
      legL.rotation.x = sw; legR.rotation.x = -sw;
      armL.rotation.x = -sw * 0.6 + Math.sin(time * 0.7) * 0.05; armR.rotation.x = sw * 0.6 + Math.sin(time * 0.9) * 0.05;
      armL.rotation.z = 0.08; armR.rotation.z = -0.08;
      // Jerky listening head tilt.
      const tilt = Math.sin(Math.floor(time * 3) * 12.9898) * 0.35;
      head.rotation.z += (tilt - head.rotation.z) * Math.min(1, dt * 18);
      torso.rotation.x = brain.state === 'chase' ? 0.25 : 0.08;
      if (shadow) skin.opacity = 0.35 + Math.random() * 0.25;
    },
    debug(on, brain, scene) {
      if (!on) { if (marker) marker.visible = false; if (line) line.visible = false; return; }
      if (!marker) {
        marker = new THREE.Mesh(new THREE.SphereGeometry(0.25, 8, 6), new THREE.MeshBasicMaterial({ color: 0xff00ff, wireframe: true }));
        line = new THREE.Line(new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(), new THREE.Vector3()]), new THREE.LineBasicMaterial({ color: 0x00ffff }));
        line.frustumCulled = false;
        scene.add(marker, line);
      }
      marker.visible = !!brain.lastKnown;
      if (brain.lastKnown) marker.position.set(brain.lastKnown.x, 0.3, brain.lastKnown.z);
      line.visible = !!brain.goal;
      if (brain.goal) {
        const a = line.geometry.attributes.position;
        a.setXYZ(0, brain.x, 0.2, brain.z); a.setXYZ(1, brain.goal.x, 0.2, brain.goal.z); a.needsUpdate = true;
      }
    },
  };
}
