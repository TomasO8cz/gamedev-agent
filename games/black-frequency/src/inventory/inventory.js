import { ITEMS, itemDef } from './items.js';

// Slot-limited inventory. Each slot holds one item id up to its stack size.
export class Inventory {
  constructor(capacity = 8) {
    this.capacity = capacity;
    this.slots = []; // [{id, count}]
  }
  count(id) { return this.slots.filter((s) => s.id === id).reduce((n, s) => n + s.count, 0); }
  has(id) { return this.count(id) > 0; }
  // How many of `id` would fit right now.
  room(id) {
    const def = itemDef(id);
    let room = 0;
    for (const s of this.slots) if (s.id === id) room += def.stack - s.count;
    room += (this.capacity - this.slots.length) * def.stack;
    return room;
  }
  // Adds as many as fit; returns the number added.
  add(id, n = 1) {
    const def = itemDef(id);
    let left = n;
    for (const s of this.slots) {
      if (left <= 0) break;
      if (s.id !== id) continue;
      const put = Math.min(def.stack - s.count, left);
      s.count += put; left -= put;
    }
    while (left > 0 && this.slots.length < this.capacity) {
      const put = Math.min(def.stack, left);
      this.slots.push({ id, count: put });
      left -= put;
    }
    return n - left;
  }
  remove(id, n = 1) {
    let left = n;
    for (let i = this.slots.length - 1; i >= 0 && left > 0; i--) {
      const s = this.slots[i];
      if (s.id !== id) continue;
      const take = Math.min(s.count, left);
      s.count -= take; left -= take;
      if (s.count === 0) this.slots.splice(i, 1);
    }
    return n - left;
  }
  toJSON() { return this.slots.map((s) => ({ id: s.id, count: s.count })); }
  load(arr) {
    this.slots = [];
    for (const s of arr || []) if (ITEMS[s.id]) this.add(s.id, s.count | 0);
  }
}
