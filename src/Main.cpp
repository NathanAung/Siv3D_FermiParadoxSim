# include <Siv3D.hpp> // Siv3D v0.6.15 or later
#include <algorithm> // add this include at the top

struct Civilization {
    Vec2 position;
    double radius;
    double aggression;
    double perception;
    double concealment;
    ColorF color;
    double direction; // +1 or -1 (for expanding or shrinking)
    bool alive = true;
};

Civilization createCivilization() {
    Civilization civ;

    // Random galactic position
    double distance = Random(0.0, 550.0);
    double theta = Random(0.0, Math::Pi * 2);
    civ.position = Vec2(Cos(theta) * distance, Sin(theta) * distance);

    // Stats (0–1)
    civ.aggression  = Random(0.0, 1.0);
    civ.perception  = Random(0.0, 1.0);
    civ.concealment = Random(0.0, 1.0);

    // Color from RGB of stats
    civ.color = ColorF(civ.aggression, civ.perception, civ.concealment);

    // Start radius small, random direction
    civ.radius = Random(2.0, 6.0);
    civ.direction = RandomBool() ? 1.0 : -1.0;

    return civ;
}

void Main() {
    Window::Resize(1200, 900);
    Scene::SetBackground(ColorF(0.05, 0.05, 0.1));

    Array<Civilization> civs;
    const int32 maxCivs = 100000;

    Stopwatch spawnTimer{ StartImmediately::Yes };

    while (System::Update()) {
        double dt = Scene::DeltaTime();
        Vec2 center = Scene::Center();

        // SPAWNING
        if (spawnTimer.sF() >= 1.0 && civs.size() < maxCivs) {
            civs << createCivilization();
            spawnTimer.restart();
        }

        // UPDATE RADIUS
        for (auto& civ : civs) {
            if (!civ.alive) continue;

            civ.radius += dt * civ.direction * 10.0; // growth rate

            // Clamp radius
            if (civ.radius < 0.0) {
                civ.radius = 0.0;
                civ.alive = false;
            }
        }

        // INTERACTIONS
        for (size_t i = 0; i < civs.size(); ++i) {
            if (!civs[i].alive) continue;
            for (size_t j = i + 1; j < civs.size(); ++j) {
                if (!civs[j].alive) continue;

                double distance = civs[i].position.distanceFrom(civs[j].position);
                double overlapDist = civs[i].radius + civs[j].radius;

                // Only interact if close
                if (distance > overlapDist + 2.0)
                    continue;

                Civilization& a = civs[i];
                Civilization& b = civs[j];

                // If concealed
                if (a.concealment > b.perception && b.concealment > a.perception)
                    continue;

                // Compute Attack Chance
                auto computeAttackChance = [&](const Civilization& attacker, const Civilization& defender) {
                    double chance = 0.0;
                    if (attacker.radius > defender.radius) chance += 25.0;
                    if (attacker.aggression > defender.aggression) chance += 25.0;

                    // Add closeness bonus (closer → more bonus)
                    double closeness = (1.0 - (distance / (overlapDist + 1.0)));
                    closeness = Clamp(closeness, 0.0, 1.0);
                    chance += closeness * 25.0;

                    // Add aggression factor
                    chance += attacker.aggression * 100.0;
                    return chance;
                };

                double chanceA = computeAttackChance(a, b);
                double chanceB = computeAttackChance(b, a);

                auto tryAttack = [&](Civilization& attacker, Civilization& defender, double chance) {
                    if (chance >= 100.0 || chance >= Random(0.0, 100.0)) {
                        defender.radius = 0.0;
                        defender.alive = false;
                        attacker.radius += defender.radius; // gain radius
                    }
                };

                tryAttack(a, b, chanceA);
                tryAttack(b, a, chanceB);
            }
        }

        // DRAW
        Circle(center, 550).drawFrame(1, Palette::Gray);
        Circle(center, 5).draw(Palette::White);

        for (const auto& civ : civs) {
            if (!civ.alive || civ.radius <= 0.0) continue;
            Circle(center + civ.position, civ.radius).draw(civ.color);
        }

        // STATS
        // SimpleGUI::Headline(U"Civilizations: {}/{}", Vec2(20, 20), civs.size(), maxCivs);
		// SimpleGUI::Headline(
		// 	U"Alive: {}", 
		// 	Vec2(20, 50),
		// 	std::count_if(civs.begin(), civs.end(), [](const Civilization& c) { return c.alive; })
		// );
    }
}
