// Laedt die CC0-Texturen und -Modelle von polyhaven.com nach assets/ (vorhandene Dateien werden uebersprungen).
import fs from 'node:fs'; import path from 'node:path'; import crypto from 'node:crypto';
const root = path.resolve(import.meta.dirname, '../assets'), H = { headers: { 'User-Agent': 'asset-fetch' } };
export const TEX = ['worn_asphalt','worn_corrugated_iron','concrete_wall_006','red_bricks_04','weathered_planks','rusty_metal_02','damaged_plaster','decrepit_wallpaper','wood_floor_worn','weathered_plank_siding','grey_roof_tiles','green_metal_rust','brown_mud_leaves_01','worn_plaster_wall','wood_peeling_paint_weathered','damaged_concrete_floor'];
export const MODELS = ['service_pistol','bolt_action_rifle_7_62','ammo_box','concrete_road_barrier','covered_car','old_tyre','Barrel_01','barrel_03','wooden_crate_01','wooden_crate_02','old_military_crate','Sofa_01','painted_wooden_table','painted_wooden_chair_01','old_bed_frame','painted_wooden_cabinet','Television_01','electric_stove','trashbag','metal_trash_can','street_lamp_01','modular_chainlink_fence','dead_tree_trunk','portable_generator','medical_box','wooden_bookshelf_worn','vintage_radio_transceiver','metal_jerrycan','fire_hydrant','utility_box_01','wheelchair_01','cardboard_box_01','grass_medium_01','rollershutter_door','painted_wooden_nightstand','machete','stick_grenade','ArmChair_01'];
const jobs = [], md5 = b => crypto.createHash('md5').update(b).digest('hex');
const add = (f, to) => jobs.push({ url: f.url, md5: f.md5, to });
const files = async n => (await fetch(`https://api.polyhaven.com/files/${n}`, H)).json();
await Promise.all(TEX.map(async n => { const f = await files(n); for (const [k, s] of [['Diffuse', 'diff'], ['nor_gl', 'nor'], ['arm', 'arm']]) if (f[k]) add(f[k]['1k'].jpg, `tex/${n}_${s}.jpg`); else console.log('fehlt', n, k); }));
await Promise.all(MODELS.map(async n => { const f = await files(n); const g = f.gltf?.['1k']?.gltf; if (!g) return console.log('fehlt', n); add(g, `models/${n}/${n}.gltf`); for (const [p, x] of Object.entries(g.include)) add(x, `models/${n}/${p}`); }));
let i = 0, bytes = 0, neu = 0, bad = 0;
await Promise.all(Array.from({ length: 10 }, async () => { while (i < jobs.length) { const j = jobs[i++], t = path.join(root, j.to); if (!t.startsWith(root)) throw Error(j.to);
  if (fs.existsSync(t)) { bytes += fs.statSync(t).size; continue; } let b; for (let k = 0; k < 3; k++) try { b = Buffer.from(await (await fetch(j.url, H)).arrayBuffer()); if (md5(b) === j.md5) break; b = null; } catch { b = null; }
  if (!b) { bad++; console.log('Pruefsumme/Download fehlgeschlagen', j.to); continue; } fs.mkdirSync(path.dirname(t), { recursive: true }); fs.writeFileSync(t, b); bytes += b.length; neu++; } }));
console.log(`${jobs.length} Dateien, ${neu} neu, ${bad} Fehler, ${(bytes / 1e6).toFixed(0)} MB`);
