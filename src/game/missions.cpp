// Kampagne: sechs Auftraege, Gegnerdruck, Gegenstaende, Laden und Spielstand.
#include "game.h"

const ShopItem SHOP[SHOP_N] = {{L"FALKE 9", L"Dienstpistole. Munition geht nie aus.", 0}, {L"WESPE MP", L"Kurz und schnell. Stark in Häusern.", 600}, {L"MARDER 556", L"Durchschlägt zwei Körper. Präzise bis 100 m.", 1300}, {L"BRANDUNG 12", L"Neun Kugeln je Schuss. Räumt Türen und Flure.", 850}, {L"RAMMBOCK", L"Rakete mit 8 m Wirkung. Sprengt Sperren.", 2200},
    {L"Munition auffüllen", L"Alle Waffen, volle Reserve", 150}, {L"Waffe verbessern", L"+25 % Schaden", 350}, {L"Verband", L"Leben sofort voll", 100}, {L"Schutzweste", L"Fängt 60 % der Treffer ab", 300}, {L"2 Granaten", L"Taste G", 160}, {L"Geschützturm", L"Steht, wo du stehst. 260 Schuss", 700}};

int Game::price(int k) const { return SHOP[k].cost + (k == 6 ? wp_[cur_].level * 300 : 0); }
bool Game::has(int k) const {
    if (k < W_COUNT) return wp_[k].owned; if (k == 5) { for (auto& w : wp_) if (w.owned && (w.reserve < w.reserveMax || w.ammo < w.mag)) return false; return true; }
    return (k == 6 && wp_[cur_].level >= 5) || (k == 7 && hp_ >= hpMax_) || (k == 8 && armor_ >= 100) || (k == 9 && grenades_ >= 8);
}
void Game::buy(int k) {
    int c = price(k); if (has(k) || scrap_ < c) { au_->play2D(sDry_, .5f); return; } scrap_ -= c; au_->play2D(sPick_, .6f);
    if (k < W_COUNT) { auto& w = wp_[k]; w.owned = true; w.ammo = w.mag; w.reserve = w.reserveMax / 2; cur_ = k; next_ = -1; swapT_ = 1; reload_ = -1; } if (k == 5) for (auto& w : wp_) { w.reserve = w.reserveMax; w.ammo = w.mag; } if (k == 6) wp_[cur_].level++; if (k == 7) hp_ = hpMax_; if (k == 8) armor_ = 100; if (k == 9) grenades_ = std::min(8, grenades_ + 2); if (k == 10) tur_.push_back({pos_, yaw_, 0, 0, 260});
}
void Game::buildMissions() {
    using O = Objective; auto one = [](World::Place p) { return std::vector<World::Place>{p}; }; auto& w = world_; std::vector<World::Place> gen{{w.generator, 0}};
    missions_ = {
        {L"ANKUNFT", L"Hier Küstenwache. Pier 9 ist abgeriegelt, der Funk im Reihenhaus ist tot. Such drei Bauteile in den Häusern. Und sei leise.", 1, 1, 14, 300, {{O::Collect, L"Funkteile in den Häusern finden", w.radioParts, 3, 0, L"Funkteil nehmen"}, {O::Hold, L"Funkgerät reparieren", one(w.radio), 1, 4, L"Funkgerät reparieren"}}},
        {L"FUNKSTILLE", L"Signal schwach. Dreh auf volle Leistung. Der Lärm lockt sie an, also halte durch, bis wir dich geortet haben.", .8f, 2, 22, 400, {{O::Hold, L"Notsignal senden", one(w.radio), 1, 3, L"Notsignal senden"}, {O::Survive, L"Stellung halten, bis die Ortung steht", {}, 1, 75}}},
        {L"VORRÄTE", L"Wir haben dich. Der Sturm hält das Boot fest, das dauert bis morgen. Sammle Verbandszeug und bring es in die Werkstatt.", .45f, 3, 24, 500, {{O::Collect, L"Verbandskästen suchen", w.meds, 4, 0, L"Verbandskasten nehmen"}, {O::Hold, L"Vorräte in die Werkstatt bringen", one(w.bench), 1, 3, L"Vorräte ablegen"}, {O::Hunt, L"Den Koloss töten", {}, 1}}},
        {L"STROM", L"Ohne Licht findet das Boot die Einfahrt nicht. Im Hafen steht ein Generator. Er braucht Sprit.", 0, 4, 26, 600, {{O::Collect, L"Benzinkanister im Hafen finden", w.cans, 3, 0, L"Kanister nehmen"}, {O::Hold, L"Generator betanken", gen, 1, 5, L"Generator betanken"}, {O::Survive, L"Generator verteidigen", {}, 1, 60}}},
        {L"SPRENGUNG", L"Drei Fass-Sperren blockieren den Kai. In der Werkstatt liegt ein RAMMBOCK. Halte Abstand, wenn die Fässer hochgehen.", 0, 5, 26, 800, {{O::Hold, L"RAMMBOCK aus der Werkstatt holen", one(w.bench), 1, 1, L"RAMMBOCK nehmen"}, {O::Destroy, L"Fass-Sperren am Kai sprengen", w.barricades, 3}, {O::Hunt, L"Beide Kolosse töten", {}, 2}}},
        {L"ABHOLUNG", L"Das Boot ist unterwegs. Schalte am Kai das Leuchtfeuer ein und halte zwei Minuten durch. Wir kommen.", 0, 6, 30, 1500, {{O::Hold, L"Leuchtfeuer am Kai einschalten", one(w.console), 1, 4, L"Leuchtfeuer einschalten"}, {O::Survive, L"Durchhalten, bis das Boot anlegt", {}, 1, 120}, {O::Reach, L"Zum Boot!", one(w.boat)}}}};
}
void Game::saveProgress() { set.scrap = scrap_; set.armor = (int)armor_; set.owned = 1; for (int i = 0; i < W_COUNT; i++) { if (wp_[i].owned) set.owned |= 1 << i; set.levels[i] = wp_[i].level; } set.save(); }
void Game::startMission(int m, bool fresh) {
    mi_ = m; goal_ = 0; auto& M = missions_[m]; for (auto& g : M.goals) { g.got.assign(g.spots.size(), 0); g.have = 0; g.t = 0; }
    if (fresh) { resetRun(); scrap_ = set.scrap; armor_ = (float)set.armor; for (int i = 0; i < W_COUNT; i++) { auto& w = wp_[i]; w.owned = i == 0 || (set.owned >> i & 1); w.level = set.levels[i]; w.ammo = w.mag; w.reserve = i == W_LAUNCHER ? 3 : w.reserveMax * 3 / 4; } cur_ = 0; for (int k : {2, 1, 3}) if (wp_[k].owned) { cur_ = k; break; }
        const vec3 st[6] = {world_.start.pos, world_.radio.pos + vec3(0, 0, 2.2f), {-6, 0, -24}, {18, 0, -8.5f}, {28, 0, -22}, {0, 0, 8}}; const float yw[6] = {world_.start.yaw, 0, -PI / 2, PI, -PI / 2, PI}; pos_ = st[m]; yaw_ = yw[m]; }
    set.mission = m; saveProgress(); grenades_ = std::max(grenades_, 2); ammoGot_.assign(world_.ammo.size(), 0); breakM_ = 0; boatA_ = 0; boatPos_ = {60, -.55f, 130}; power_ = m >= 4; light_ = M.day < .6f; huntLeft_ = 0; hold_ = 0; spawnM_ = 6; droneOn_ = crateOn_ = false; au_->stop(vDrone_); vDrone_ = 0; for (int i = 0; i < 3; i++) { barr_[i] = m == 4; world_.block(i, barr_[i]); }
    world_.flowTo(pos_); wander(M.crowd, M.level); setState(State::Play); say(M.name, fmt(L"Auftrag %d von 6", m + 1), 5); radio(M.radio); au_->play2D(sRadio_, .5f);
}
void Game::wander(int n, int level) { // Schlendernde Infizierte in Strasse, Haeusern und Hafen
    for (int i = 0, t = 0; i < n && t < 600; t++) { vec3 p; if (rng_.f() < .22f) { auto& r = world_.rooms[rng_.next() % world_.rooms.size()]; p = {rnd(r.first.x + .6f, r.second.x - .6f), .15f, rnd(r.first.z + .6f, r.second.z - .6f)}; } else p = {rnd(-41, 41), 0, rng_.f() < .6f ? rnd(-28, -18) : rnd(-7, 40)};
        if (length(p - pos_) < 17) continue; vec3 q = p; world_.push(q, .4f, 1.7f, .35f, false); if (length(q - p) > .02f || length(world_.flow(p)) < .1f) continue; zombies.spawn(p, level >= 4 && rng_.f() < .05f ? Kind::Howler : Kind::Runner, level, rng_, .12f + level * .04f); auto& z = zombies.list.back(); z.pos = p; z.idle = true; z.yaw = rnd(0, 2 * PI); i++; }
}
bool Game::inReach(vec3 p) const { if (length(p - world_.generator) < .1f) return true; vec3 e = pos_ + vec3(0, 1.6f, 0); return world_.sight(e, p + vec3(0, .35f, 0)) || world_.sight(e, p + vec3(0, 1.45f, 0)); } // nicht durch Waende greifen
bool Game::useKey(vec3 p, float r, const std::wstring& txt, float hold, float dt) {
    if (!prompt_.empty()) return false; vec3 d = p - pos_; float dy = fabsf(d.y); d.y = 0; if (length(d) > r || dy > 2 || (length(d) > 1.1f && dot(normalize(d), fwdOf(yaw_, 0)) < .25f)) return false; if (!inReach(p)) return false;
    Input& in = pf_->in; prompt_ = txt; if (hold <= 0) { if (in.pressed['E']) { in.pressed['E'] = false; return true; } return false; }
    if (in.down['E']) { if (hold_ == 0) own(sClick_, .5f, .8f); float o = hold_; hold_ += dt; if ((int)(o * 1.6f) != (int)(hold_ * 1.6f)) own(sDry_, .3f, rnd(.8f, 1.4f)); } else hold_ = std::max(0.f, hold_ - dt * 2); promptHold_ = hold_ / hold; if (hold_ >= hold) { hold_ = 0; promptHold_ = 0; return true; } return false;
}
void Game::nextGoal() {
    auto& M = missions_[mi_]; goal_++; score_ += 250; hold_ = 0; au_->play2D(sPick_, .7f); spawnM_ = 1.5f;
    if (mi_ == 3 && goal_ == 2) { power_ = true; PlayParams q; q.gain = 1.4f; q.refDist = 20; q.maxDist = 300; au_->play(sHorn_, world_.generator + vec3(0, 1, 0), {}, q); radio(L"Licht! Wir sehen den Hafen. Leider sehen sie ihn auch."); }
    if (mi_ == 4 && goal_ == 1) { auto& w = wp_[W_LAUNCHER]; w.owned = true; w.ammo = 1; w.reserve = std::max(w.reserve, 5); next_ = W_LAUNCHER; radio(L"Eine Rakete je Sperre. Ziel gut, und geh nicht näher als acht Meter ran."); }
    if (goal_ >= (int)M.goals.size()) { finishMission(); return; } auto& g = M.goals[goal_];
    if (g.type == Objective::Hunt) { huntLeft_ = g.need; for (int i = 0; i < g.need; i++) { int n0 = (int)zombies.list.size(); spawnGroup(3, M.level, .3f, 26); vec3 s = (int)zombies.list.size() > n0 ? zombies.list[n0].pos : world_.spawns[0]; zombies.spawn(s, Kind::Brute, M.level, rng_); } say(g.need > 1 ? L"KOLOSSE" : L"KOLOSS", L"Ziel auf den Kopf und bleib in Bewegung", 4); zombies.alert(pos_, 25); if (zombies.list.size()) sfx(sScream_, zombies.list.back().pos + vec3(0, 2, 0), 1.6f, .6f, 9, 7); }
    if (g.type == Objective::Survive) { say(L"SIE KOMMEN", g.text, 4); if (mi_ == 3 || mi_ == 5) { droneOn_ = true; crateOn_ = false; droneT_ = mi_ == 5 ? -35.f : -12.f; } zombies.alert(pos_, 200); PlayParams q; q.gain = 2; q.refDist = 24; q.maxDist = 300; q.priority = 7; au_->play(sHorn_, world_.beacon, {}, q); }
    if (g.type == Objective::Reach) { radio(L"Leinen sind klar. Spring auf, sofort!"); PlayParams q; q.gain = 2; q.refDist = 20; q.maxDist = 300; q.priority = 7; au_->play(sHorn_, boatPos_, {}, q); }
}
void Game::finishMission() {
    auto& M = missions_[mi_]; scrap_ += M.reward; score_ += 1000; if (mi_ == 5) { set.done = 1; set.mission = 0; if (score_ > set.best) { set.best = score_; newBest_ = true; } saveProgress(); st_ = State::Win; pf_->captureMouse(false); zombies.list.clear(); fade_ = 1; return; }
    set.mission = mi_ + 1; saveProgress(); breakM_ = 45; say(L"AUFTRAG ERFÜLLT", fmt(L"+%d Schrott", M.reward), 5); radio(L"Gute Arbeit. In der Werkstatt findest du Waffen und Munition.");
}
void Game::updateMission(float dt) {
    if (breakM_ > 0) { breakM_ -= dt; if (breakM_ <= 0 || pf_->in.pressed[VK_RETURN]) startMission(mi_ + 1, false); return; }
    auto& M = missions_[mi_]; auto& g = M.goals[goal_]; int al = 0; for (auto& z : zombies.list) al += !z.dead && !z.idle; spawnM_ -= dt; bool surv = g.type == Objective::Survive;
    if (spawnM_ <= 0) { // Nachschub: in ruhigen Phasen einzelne Gruppen, beim Halten eine Horde
        if (surv && al < 14 + M.level * 4 && g.t < g.time - 6) { spawnGroup(3 + (int)(rng_.next() % (2 + M.level)), M.level, std::min(.6f, .15f + M.level * .06f), 20); spawnM_ = rnd(1.6f, 3.0f) * (1.25f - M.level * .10f) * (g.t < 30 ? 1.5f : 1.f); } else if (!surv && al < 5 + M.level * 2) { spawnGroup(1 + (int)(rng_.next() % (1 + M.level / 2 + 1)), M.level, .1f + M.level * .05f, 24); spawnM_ = rnd(9, 16) - M.level; } else spawnM_ = 1; }
    switch (g.type) {
    case Objective::Collect: for (size_t i = 0; i < g.spots.size(); i++) if (!g.got[i] && useKey(g.spots[i].pos, 2.1f, g.action, 0, dt)) { g.got[i] = 1; g.have++; useA_ = .6f; prompt_.clear(); au_->play2D(sPick_, .6f); pops_.push_back({fmt(L"%d / %d", g.have, g.need), 2}); zombies.alert(pos_, 7); if (g.have >= g.need) { nextGoal(); return; } } break;
    case Objective::Hold: if (useKey(g.spots[0].pos, 2.7f, g.action, g.time, dt)) { g.got[0] = 1; g.have = 1; nextGoal(); return; } break;
    case Objective::Survive: g.t += dt; if (mi_ == 5) { boatA_ = sat(g.t / g.time); float u = 1 - boatA_; vec3 a = boatPos_; boatPos_ = {2 + 26 * smooth(.1f, 1, u), -.55f, 47.4f + 95 * u * (.35f + .65f * u)}; if (!au_->playing(vBoat_)) { PlayParams q; q.loop = true; q.gain = 1.2f; q.refDist = 7; q.maxDist = 220; q.pitch = .5f; q.priority = 6; vBoat_ = au_->play(sHum_, boatPos_, {}, q); } au_->move(vBoat_, boatPos_, length(boatPos_ - a) < 3 ? (boatPos_ - a) / std::max(dt, 1e-4f) : vec3()); } if (g.t >= g.time) { nextGoal(); return; } break;
    case Objective::Hunt: if (huntLeft_ <= 0) { nextGoal(); return; } break;
    case Objective::Destroy: if (g.have >= g.need) { nextGoal(); return; } if (wp_[W_LAUNCHER].ammo + wp_[W_LAUNCHER].reserve == 0 && rock_.empty()) { wp_[W_LAUNCHER].reserve = 2; pops_.push_back({L"2 ERSATZRAKETEN", 3}); } break;
    case Objective::Reach: if (length(pos_ - g.spots[0].pos) < 2.6f) { au_->stop(vBoat_); vBoat_ = 0; nextGoal(); return; } break;
    }
}
void Game::updatePickups() {
    for (size_t i = 0; i < world_.ammo.size() && i < ammoGot_.size(); i++) if (!ammoGot_[i] && length(world_.ammo[i].pos - pos_) < 1.5f) { bool any = false; for (int k = 1; k < W_LAUNCHER; k++) if (wp_[k].owned && wp_[k].reserve < wp_[k].reserveMax) { wp_[k].reserve = std::min(wp_[k].reserveMax, wp_[k].reserve + wp_[k].mag * 2); any = true; } if (!any && grenades_ >= 4) continue; if (!any) grenades_++; ammoGot_[i] = 1; au_->play2D(sPick_, .55f, .9f); pops_.push_back({any ? L"MUNITION" : L"+1 GRANATE", 2}); }
    if (useKey(world_.bench.pos, 2.7f, L"Werkstatt öffnen", 0, 0)) { shopSel_ = cur_; setState(State::Shop); pf_->captureMouse(false); au_->play2D(sPick_, .5f); prompt_.clear(); } if (prompt_.empty()) hold_ = 0;
}
