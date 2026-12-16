#include "Gui.h"

static const char* GOODS[4] = { "Food", "Wood", "Stone", "Iron" };

static string plural(int n, const string& word) { return to_string(n) + " " + word + (n == 1 ? "" : "s"); }

static string withSign(int n) { return (n > 0 ? "+" : "") + to_string(n); }

static Color signColor(int n) { return n > 0 ? GOOD : n < 0 ? BAD : MUTED; }

static void divider(Rectangle a, float y) { DrawRectangleRec(Rectangle{ a.x, y, a.width, 1 }, EDGE); }

// A big number with a small label under it
static void figure(Ui& ui, float x, float y, const string& value, const string& label, Color c = TEXT) {
    ui.text(value, x, y, 30, c, Ui::BOLD);
    ui.text(label, x, y + 31, 16, MUTED);
}

static int goodsOf(Resources* r, int i) {
    return i == 0 ? r->getFood() : i == 1 ? r->getWood() : i == 2 ? r->getStone() : r->getIron();
}

// ============================== Crown ==============================

static const string POLICIES[3] = { "Peace", "War", "Trade" };
static const char* POLICY_EFFECTS[3] = {
    "People like peace: +3 approval every turn.",
    "+15% strength when you attack, but -2 approval a turn.",
    "Merchants pay for protection: +60 gold every turn."
};

void CrownPanel::startTurn(Game& game, int self) {
    Leadership* l = game.getPlayer(self).leadership;
    leader = "";
    policy = 0;
    for (int i = 0; i < 3; i++) {
        if (l->getPolicy() == POLICIES[i]) policy = i;
    }
}

void CrownPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Player& me = game.getPlayer(self);
    Leadership* l = me.leadership;
    Forecast f = game.forecast(self);
    ui.text(l->getLeader(), a.x, a.y, 34, TEXT, Ui::TITLE);
    ui.text("Rules with a policy of " + l->getPolicy(), a.x, a.y + 40, 18, MUTED);
    int approval = l->getApproval();
    ui.meter(a.x, a.y + 72, a.width, "Approval", approval, 100, approval < 40 ? GULES : playerColor(2));
    ui.text(withSign(f.approval) + " at the end of this turn", a.x, a.y + 110, 17, signColor(f.approval), Ui::BOLD);

    divider(a, a.y + 142);
    ui.text("Policy", a.x, a.y + 154, 18, TEXT, Ui::BOLD);
    ui.choice(Rectangle{ a.x, a.y + 180, a.width, 42 }, POLICIES, 3, policy);
    ui.text(POLICY_EFFECTS[policy], a.x, a.y + 229, 17, MUTED);
    bool differs = POLICIES[policy] != l->getPolicy();
    if (ui.button(Rectangle{ a.x, a.y + 256, a.width, 40 }, me.policyChanged ? "Already changed this turn" : "Change policy", Ui::NORMAL, differs && !me.policyChanged)) {
        game.changePolicy(self, POLICIES[policy]);
    }

    divider(a, a.y + 314);
    ui.text("Crown a new leader", a.x, a.y + 326, 18, TEXT, Ui::BOLD);
    ui.text("The celebration adds 15 approval. Once per turn.", a.x, a.y + 349, 17, MUTED);
    ui.field(Rectangle{ a.x, a.y + 377, a.width, 42 }, leader, 20, "Name of the new leader");
    if (ui.button(Rectangle{ a.x, a.y + 429, a.width, 40 }, "Crown for " + to_string(Leadership::CROWN_COST) + " gold", Ui::NORMAL, !leader.empty() && game.canCrown(self))) {
        game.crown(self, leader);
        leader = "";
    }
}

// ============================== People ==============================

void PeoplePanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Population* p = game.getPlayer(self).population;
    Society* s = game.getPlayer(self).society;
    Forecast f = game.forecast(self);
    ui.text("Your people", a.x, a.y, 34, TEXT, Ui::TITLE);
    figure(ui, a.x, a.y + 46, to_string(p->getTotal()), "Living here");
    figure(ui, a.x + 160, a.y + 46, to_string(p->getSick()), "Sick", p->getSick() > 0 ? OR_GOLD : TEXT);
    figure(ui, a.x + 300, a.y + 46, to_string(p->getRebels()), "Rebels", p->getRebels() > 0 ? BAD : TEXT);

    int food = p->getFoodLevel(), shelter = p->getShelterLevel();
    ui.slider(a.x, a.y + 112, a.width, "Food (uses " + to_string(f.peopleFood) + " food a turn)", food, 0, 100, 5, "%");
    ui.slider(a.x, a.y + 168, a.width, "Shelter (uses " + to_string(f.shelterWood) + " wood a turn)", shelter, 0, 100, 5, "%");
    p->setLevels(food, shelter);

    divider(a, a.y + 230);
    ui.text("By the end of this turn", a.x, a.y + 240, 18, TEXT, Ui::BOLD);
    figure(ui, a.x, a.y + 264, withSign(f.births), "Born", f.births > 0 ? GOOD : TEXT);
    figure(ui, a.x + 110, a.y + 264, withSign(-f.deaths), "Die", f.deaths > 0 ? BAD : TEXT);
    figure(ui, a.x + 220, a.y + 264, withSign(f.newSick), "Sick", signColor(-f.newSick));
    figure(ui, a.x + 330, a.y + 264, withSign(f.newRebels), "Rebels", signColor(-f.newRebels));
    string advice;
    if (f.foodLevel < food || f.shelterLevel < shelter) advice = "Your stores can't cover this, so people will get less.";
    else if (food < 50) advice = "Below 50% food, people fall sick and approval drops fast.";
    else if (shelter < 50) advice = "Below 50% shelter, people fall sick.";
    else if (p->getRebels() > 0) advice = "Rebels pay no taxes. If half of your people rebel, you fall.";
    else advice = "More food and shelter means more children.";
    ui.paragraph(advice, a.x, a.y + 324, a.width, 17, MUTED);

    divider(a, a.y + 362);
    const int counts[3] = { s->getPeasants(), s->getMerchants(), s->getNobles() };
    const char* names[3] = { "Peasants", "Merchants", "Nobles" };
    const Color colors[3] = { playerColor(2), playerColor(1), OR_GOLD };
    float all = (float)max(1, counts[0] + counts[1] + counts[2]), x = a.x;
    for (int i = 0; i < 3; i++) {
        float w = (a.width - 6) * counts[i] / all;
        DrawRectangleRec(Rectangle{ x, a.y + 376, w, 14 }, colors[i]);
        x += w + 3;
        float cx = a.x + i * a.width / 3;
        DrawRectangleRec(Rectangle{ cx, a.y + 405, 10, 10 }, colors[i]);
        ui.text(to_string(counts[i]) + " " + names[i], cx + 17, a.y + 400, 17);
    }
    ui.text("Peasants gather goods. Merchants earn from trade treaties.", a.x, a.y + 428, 17, MUTED);
}

// ============================== Army ==============================

void ArmyPanel::startTurn(Game&, int) { recruits = 10; rations = 50; target = -1; }

// What the scouts say about a rival
static string scoutReport(Game& game, int self, int rival) {
    int mine = game.getConflict()->attackStrength(game.getPlayer(self)) * 100;
    int theirs = max(1, game.getConflict()->defenceStrength(rival, self, game.getPlayers(), game.getNumPlayers(), game.getDiplomacy(), game.getMap()));
    if (game.getDiplomacy()->atPeace(self, rival)) mine = mine * 85 / 100; // betrayal would cost us morale
    int ratio = mine / theirs;
    return ratio > 150 ? "Much weaker than you" : ratio > 110 ? "Weaker than you" : ratio > 90 ? "An even match" : ratio > 65 ? "Stronger than you" : "Much stronger than you";
}

void ArmyPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Player& me = game.getPlayer(self);
    Army* army = me.army;
    Forecast f = game.forecast(self);
    ui.text("Your army", a.x, a.y, 34, TEXT, Ui::TITLE);
    ui.textRight("Strength " + to_string(army->strength()), a.x + a.width, a.y + 12, 20, OR_GOLD, Ui::BOLD);
    figure(ui, a.x, a.y + 44, to_string(army->getSoldiers()), "Soldiers");
    figure(ui, a.x + 115, a.y + 44, to_string(army->getTrained()), "Trained, x3");
    figure(ui, a.x + 225, a.y + 44, to_string(army->getMorale()), "Morale " + withSign(f.morale), army->getMorale() < 50 ? OR_GOLD : TEXT);
    figure(ui, a.x + 330, a.y + 44, to_string(army->getFood()), "Food, eats " + to_string(army->mealsNeeded()), army->getFood() < army->mealsNeeded() ? BAD : TEXT);

    divider(a, a.y + 108);
    float w = a.width - 140, bx = a.x + a.width - 120;
    ui.slider(a.x, a.y + 118, w, "Recruit, " + to_string(Game::RECRUIT_COST) + " gold each", recruits, 0, game.maxRecruits(self), 5);
    if (ui.button(Rectangle{ bx, a.y + 130, 120, 38 }, "Recruit", Ui::NORMAL, recruits > 0)) game.recruit(self, recruits);
    ui.slider(a.x, a.y + 176, w, "Send food: +" + to_string(rations / 10) + " morale", rations, 0, min(300, me.resources->getFood()), 10);
    if (ui.button(Rectangle{ bx, a.y + 188, 120, 38 }, "Send", Ui::NORMAL, rations > 0)) game.feedArmy(self, rations);
    ui.text("Train 10 soldiers", a.x, a.y + 238, 18);
    ui.text("Uses 50 army food and 20 iron", a.x, a.y + 259, 16, MUTED);
    if (ui.button(Rectangle{ bx, a.y + 234, 120, 38 }, "Train", Ui::NORMAL, game.canTrain(self))) game.train(self);

    divider(a, a.y + 288);
    ui.text("Attack", a.x, a.y + 298, 18, TEXT, Ui::BOLD);
    string rule = game.isTruce() ? "There is a truce until round " + to_string(Game::TRUCE_ROUNDS + 1) : me.attacked ? "You have attacked this turn" : "One attack per turn";
    ui.textRight(rule, a.x + a.width, a.y + 299, 17, MUTED);
    float y = a.y + 328;
    for (int i = 0; i < game.getNumPlayers(); i++) {
        if (i == self) continue;
        bool alive = game.getPlayer(i).alive;
        drawShield(a.x + 15, y + 18, 26, i);
        ui.text(game.getPlayer(i).name, a.x + 38, y, 18, alive ? TEXT : MUTED, Ui::BOLD);
        string status = !alive ? "Their kingdom has fallen" : scoutReport(game, self, i);
        if (alive && game.getDiplomacy()->atPeace(self, i)) status += ", at peace with you";
        else if (alive && !game.getMap()->areAdjacent(self, i)) status += ", too far away";
        else if (alive && game.getPlayer(i).defended) status = "Was attacked already this round";
        ui.text(status, a.x + 38, y + 20, 16, MUTED);
        if (alive && ui.button(Rectangle{ bx, y + 1, 120, 34 }, "Attack", Ui::DANGER, game.canAttack(self, i))) target = i;
        y += 46;
    }
}

// ============================== Stores ==============================

StoresPanel::StoresPanel() { for (int i = 0; i < 4; i++) amount[i] = 0; }

void StoresPanel::startTurn(Game&, int) { for (int i = 0; i < 4; i++) amount[i] = 0; }

void StoresPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Player& me = game.getPlayer(self);
    Resources* r = me.resources;
    Goods land = game.getMap()->landYield(self);
    const int fromLand[4] = { land.food, land.wood, land.stone, land.iron };
    int workers = game.workersLeft(self), sum = 0;
    for (int i = 0; i < 4; i++) sum += amount[i];

    ui.text("Your stores", a.x, a.y, 34, TEXT, Ui::TITLE);
    ui.text(workers == 0 ? "Your peasants have done their work for this turn." : to_string(workers - sum) + " of " + plural(workers, "peasant") + " still free to gather.", a.x, a.y + 38, 18, MUTED);
    for (int i = 0; i < 4; i++) {
        float y = a.y + 70 + i * 56;
        drawIcon((Icon)(ICON_FOOD + i), a.x + 20, y + 24, 36, TEXT);
        string label = string(GOODS[i]) + ": " + to_string(goodsOf(r, i));
        if (fromLand[i] > 0) label += ", +" + to_string(fromLand[i]) + " a turn from land";
        int others = sum - amount[i];
        ui.slider(a.x + 52, y, a.width - 52, label, amount[i], 0, workers, 10);
        amount[i] = min(amount[i], workers - others); // no more than there are people to do it
        sum = others + amount[i];
    }
    if (ui.button(Rectangle{ a.x, a.y + 300, a.width, 40 }, "Gather", Ui::NORMAL, sum > 0)) {
        game.gather(self, amount[0], amount[1], amount[2], amount[3]);
        startTurn(game, self);
    }

    divider(a, a.y + 356);
    Castle* castle = me.castle;
    Goods cost = castle->upgradeCost();
    ui.text("Castle level " + to_string(castle->getLevel()) + " of " + to_string(Castle::MAX_LEVEL), a.x, a.y + 366, 20, TEXT, Ui::BOLD);
    ui.text("Each level adds 15% to your defence. Now: +" + to_string(castle->defenceBonus()) + "%", a.x, a.y + 390, 17, MUTED);
    if (castle->getLevel() < Castle::MAX_LEVEL) {
        const int price[3] = { cost.wood, cost.stone, cost.gold };
        const bool enough[3] = { r->getWood() >= cost.wood, r->getStone() >= cost.stone, me.bank->getTreasury() >= cost.gold };
        const Icon icons[3] = { ICON_WOOD, ICON_STONE, ICON_COIN };
        for (int i = 0; i < 3; i++) {
            float x = a.x + i * 88;
            drawIcon(icons[i], x + 12, a.y + 437, 24, OR_GOLD);
            ui.text(to_string(price[i]), x + 30, a.y + 427, 18, enough[i] ? TEXT : BAD, Ui::BOLD);
        }
        if (ui.button(Rectangle{ a.x + a.width - 160, a.y + 418, 160, 40 }, "Build level " + to_string(castle->getLevel() + 1), Ui::NORMAL, game.canUpgrade(self))) game.upgradeCastle(self);
    }
    else ui.text("It can't get any stronger.", a.x, a.y + 416, 17, MUTED);
}

// ============================== Bank ==============================

void BankPanel::startTurn(Game&, int) { loan = 500; feast = 200; }

static void ledgerLine(Ui& ui, float x, float y, const string& label, int amount) {
    ui.text(label, x, y, 17, MUTED);
    ui.textRight(withSign(amount), x + 205, y, 17, signColor(amount), Ui::BOLD);
}

void BankPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Player& me = game.getPlayer(self);
    Bank* bank = me.bank;
    Forecast f = game.forecast(self);
    int treasury = (int)bank->getTreasury(), debt = (int)bank->getLoanDebt();
    ui.text("The bank", a.x, a.y, 34, TEXT, Ui::TITLE);
    figure(ui, a.x, a.y + 44, to_string(treasury), "Treasury", OR_GOLD);
    figure(ui, a.x + 160, a.y + 44, to_string(debt), "Debt");
    figure(ui, a.x + 300, a.y + 44, to_string((int)(bank->getInterestRate() * 100 + 0.5f)) + "%", "Interest a turn");
    ui.slider(a.x, a.y + 106, a.width, "Loan", loan, 0, 2000, 50);
    float half = (a.width - 12) / 2;
    if (ui.button(Rectangle{ a.x, a.y + 162, half, 38 }, "Borrow", Ui::NORMAL, loan > 0 && loan <= game.maxLoan(self))) bank->takeLoan((float)loan);
    if (ui.button(Rectangle{ a.x + half + 12, a.y + 162, half, 38 }, "Repay", Ui::NORMAL, loan > 0 && loan <= debt && loan <= treasury)) bank->repayLoan((float)loan);

    divider(a, a.y + 214);
    ui.text("Income each turn", a.x, a.y + 224, 18, TEXT, Ui::BOLD);
    ui.textRight(withSign(f.goldChange()) + " gold", a.x + a.width, a.y + 222, 21, signColor(f.goldChange()), Ui::BOLD);
    float right = a.x + 235;
    ledgerLine(ui, a.x, a.y + 250, "Taxes", f.taxes);
    ledgerLine(ui, right, a.y + 250, "Soldiers' wages", -f.wages);
    ledgerLine(ui, a.x, a.y + 272, "Villages", f.land.gold);
    ledgerLine(ui, right, a.y + 272, "Interest", -f.interest);
    ledgerLine(ui, a.x, a.y + 294, "Trade treaties", f.tradeGold);
    if (f.policyGold > 0) ledgerLine(ui, right, a.y + 294, "Trade policy", f.policyGold);

    int tax = (int)(me.economy->getTaxRate() * 100 + 0.5f);
    ui.slider(a.x, a.y + 324, a.width, "Tax rate (above 10% costs approval)", tax, 0, 40, 5, "%");
    me.economy->setTaxRate(tax / 100.0f);

    divider(a, a.y + 386);
    float w = a.width - 140;
    ui.slider(a.x, a.y + 398, w, "Feast: +" + to_string(feast / 50) + " approval", feast, 0, min(1000, treasury), 50, " gold");
    if (ui.button(Rectangle{ a.x + a.width - 120, a.y + 410, 120, 38 }, "Hold feast", Ui::NORMAL, feast >= 50 && me.leadership->getApproval() < 100)) game.feast(self, feast);
}

// ============================== Letters ==============================

int LettersPanel::getBadge(Game& game, int self) {
    if (opened) return 0; // already looked at this turn
    int n = 0;
    Communication* c = game.getCommunication();
    for (int i = 0; i < c->getCount(); i++) {
        if (c->getMessage(i).active && c->getMessage(i).recipientId == self) n++;
    }
    return n;
}

void LettersPanel::startTurn(Game&, int) { message = ""; recipient = -1; scroll = 0; opened = false; }

void LettersPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Communication* c = game.getCommunication();
    opened = true;
    ui.text("Letters", a.x, a.y, 34, TEXT, Ui::TITLE);
    Rectangle view = { a.x, a.y + 46, a.width, 186 };
    float y = view.y - scroll, top = y;
    ui.beginClip(view);
    for (int i = c->getCount() - 1; i >= 0; i--) { // newest first
        const Message& m = c->getMessage(i);
        if (!m.active || m.recipientId != self) continue;
        float h = ui.paragraph(m.content, 0, 0, a.width - 64, 18, TEXT, false) + 40;
        ui.box(Rectangle{ a.x, y, a.width, h }, RAISED);
        drawShield(a.x + 24, y + 26, 26, m.senderId);
        ui.text(game.getPlayer(m.senderId).name, a.x + 48, y + 8, 16, MUTED, Ui::BOLD);
        ui.paragraph(m.content, a.x + 48, y + 28, a.width - 64, 18);
        y += h + 8;
    }
    ui.endClip();
    if (y == top) ui.text("No letters yet. Write the first one.", a.x, view.y + 6, 18, MUTED);
    ui.scrollBar(view, y - top, scroll);

    divider(a, a.y + 246);
    ui.text("Write to", a.x, a.y + 258, 18, TEXT, Ui::BOLD);
    ui.playerPicker(a.x, a.y + 286, game, self, recipient);
    ui.field(Rectangle{ a.x, a.y + 338, a.width, 78 }, message, 140, "Promise, bargain or threaten", true);
    if (ui.button(Rectangle{ a.x, a.y + 426, a.width, 40 }, "Send letter", Ui::NORMAL, recipient >= 0 && !message.empty())) {
        c->sendMessage(self, recipient, message);
        message = "";
    }
}

// ============================== Pacts ==============================

static const string TREATY_TYPES[3] = { "Alliance", "Non-Aggression", "Trade" };
static const char* TREATY_EFFECTS[3] = {
    "No attacks, and you defend each other when side by side.",
    "You may not seize each other's land. Attacks cost approval.",
    "Each of your merchants earns 1 gold a turn. No customs."
};

// Treaties waiting for this player's answer
int PactsPanel::getBadge(Game& game, int self) {
    int n = 0;
    Diplomacy* d = game.getDiplomacy();
    for (int i = 0; i < d->getCount(); i++) {
        const Treaty& t = d->getTreaty(i);
        if (t.active && !t.accepted && t.player2Id == self) n++;
    }
    return n;
}

void PactsPanel::startTurn(Game&, int) { other = -1; type = 0; duration = 5; scroll = 0; }

void PactsPanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    Diplomacy* d = game.getDiplomacy();
    ui.text("Treaties", a.x, a.y, 34, TEXT, Ui::TITLE);
    Rectangle view = { a.x, a.y + 44, a.width, 168 };
    float y = view.y - scroll, top = y;
    int accept = -1, refuse = -1;
    ui.beginClip(view);
    for (int group = 0; group < 3; group++) { // questions for me, then treaties in force, then my own proposals
        for (int i = 0; i < d->getCount(); i++) {
            const Treaty& t = d->getTreaty(i);
            if (!t.active || (t.player1Id != self && t.player2Id != self)) continue;
            int itsGroup = t.accepted ? 1 : t.player2Id == self ? 0 : 2;
            if (itsGroup != group) continue;
            int partner = t.player1Id == self ? t.player2Id : t.player1Id;
            ui.box(Rectangle{ a.x, y, a.width, 48 }, RAISED);
            drawShield(a.x + 24, y + 24, 26, partner);
            ui.text(t.type, a.x + 48, y + 5, 18, TEXT, Ui::BOLD);
            ui.text((group == 0 ? "offered by " : group == 1 ? "with " : "offered to ") + game.getPlayer(partner).name, a.x + 48, y + 26, 16, MUTED);
            if (group == 0) {
                if (ui.button(Rectangle{ a.x + a.width - 172, y + 8, 82, 32 }, "Accept", Ui::PRIMARY)) accept = i;
                if (ui.button(Rectangle{ a.x + a.width - 84, y + 8, 76, 32 }, "Refuse")) refuse = i;
            }
            else ui.textRight(group == 1 ? plural(t.duration, "round") + " left" : "No answer yet", a.x + a.width - 14, y + 15, 17, MUTED);
            y += 56;
        }
    }
    ui.endClip();
    if (y == top) ui.text("You have no treaties.", a.x, view.y + 6, 18, MUTED);
    ui.scrollBar(view, y - top, scroll);
    if (accept >= 0) d->answerTreaty(accept, true);
    if (refuse >= 0) d->answerTreaty(refuse, false);

    divider(a, a.y + 222);
    ui.text("Offer a treaty to", a.x, a.y + 232, 18, TEXT, Ui::BOLD);
    ui.playerPicker(a.x, a.y + 258, game, self, other);
    ui.choice(Rectangle{ a.x, a.y + 308, a.width, 40 }, TREATY_TYPES, 3, type);
    ui.text(TREATY_EFFECTS[type], a.x, a.y + 354, 17, MUTED);
    ui.slider(a.x, a.y + 380, a.width, "Lasts for", duration, 1, 10, 1, duration == 1 ? " round" : " rounds");
    bool already = other >= 0 && d->exists(self, other, TREATY_TYPES[type]);
    if (ui.button(Rectangle{ a.x, a.y + 434, a.width, 36 }, already ? "You already have or offered this" : "Send proposal", Ui::NORMAL, other >= 0 && !already)) {
        d->proposeTreaty(self, other, TREATY_TYPES[type], duration);
    }
}

// ============================== Trade ==============================

TradePanel::TradePanel() : page(0), recipient(-1), smuggling(false), scroll(0) {
    for (int i = 0; i < 4; i++) give[i] = want[i] = 0;
}

int TradePanel::getBadge(Game& game, int self) {
    int n = 0;
    Market* m = game.getMarket();
    for (int i = 0; i < m->getCount(); i++) {
        if (m->getOffer(i).active && m->getOffer(i).recipientId == self) n++;
    }
    return n;
}

void TradePanel::startTurn(Game& game, int self) {
    page = getBadge(game, self) > 0 ? 0 : 1;
    recipient = -1;
    smuggling = false;
    scroll = 0;
    for (int i = 0; i < 4; i++) give[i] = want[i] = 0;
}

void TradePanel::draw(Ui& ui, Game& game, int self, Rectangle a) {
    int waiting = getBadge(game, self);
    const string pages[2] = { "Offers to you (" + to_string(waiting) + ")", "Make an offer" };
    ui.choice(Rectangle{ a.x, a.y, a.width, 42 }, pages, 2, page);
    Rectangle rest = { a.x, a.y + 54, a.width, a.height - 54 };
    if (page == 0) drawOffers(ui, game, self, rest);
    else drawNewOffer(ui, game, self, rest);
}

// Draws the goods that are not zero in a row
static void goodsRow(Ui& ui, float x, float y, int f, int w, int s, int i) {
    const int n[4] = { f, w, s, i };
    bool any = false;
    for (int k = 0; k < 4; k++) {
        if (n[k] == 0) continue;
        drawIcon((Icon)(ICON_FOOD + k), x + 11, y + 11, 22, TEXT);
        ui.text(to_string(n[k]), x + 27, y + 1, 18, TEXT, Ui::BOLD);
        x += 36 + ui.textWidth(to_string(n[k]), 18, Ui::BOLD) + 8;
        any = true;
    }
    if (!any) ui.text("Nothing", x, y + 1, 18, MUTED);
}

void TradePanel::drawOffers(Ui& ui, Game& game, int self, Rectangle a) {
    Market* market = game.getMarket();
    Resources* mine = game.getPlayer(self).resources;
    float y = a.y - scroll, top = y;
    int accept = -1, decline = -1;
    ui.beginClip(a);
    for (int i = 0; i < market->getCount(); i++) {
        const TradeOffer& o = market->getOffer(i);
        if (!o.active || o.recipientId != self) continue;
        bool canPay = mine->hasResources(o.requestFood, o.requestWood, o.requestStone, o.requestIron);
        ui.box(Rectangle{ a.x, y, a.width, 152 }, RAISED);
        drawShield(a.x + 24, y + 24, 26, o.senderId);
        ui.text(game.getPlayer(o.senderId).name, a.x + 48, y + 13, 18, TEXT, Ui::BOLD);
        if (o.smuggling) ui.textRight("Smuggled: 30% risk", a.x + a.width - 14, y + 14, 17, OR_GOLD, Ui::BOLD);
        ui.text("You get", a.x + 14, y + 46, 17, MUTED);
        goodsRow(ui, a.x + 88, y + 45, o.offerFood, o.offerWood, o.offerStone, o.offerIron);
        ui.text("You give", a.x + 14, y + 74, 17, MUTED);
        goodsRow(ui, a.x + 88, y + 73, o.requestFood, o.requestWood, o.requestStone, o.requestIron);
        if (ui.button(Rectangle{ a.x + 14, y + 106, 250, 34 }, canPay ? "Accept" : "You can't afford this", Ui::PRIMARY, canPay)) accept = i;
        if (ui.button(Rectangle{ a.x + 276, y + 106, a.width - 290, 34 }, "Decline")) decline = i;
        y += 162;
    }
    ui.endClip();
    if (y == top) ui.paragraph("No offers right now. Make one yourself, or write a letter asking for what you need.", a.x, a.y + 8, a.width, 18, MUTED);
    ui.scrollBar(a, y - top, scroll);
    if (accept >= 0) market->acceptTrade(accept, game.getPlayers(), game.getDiplomacy());
    if (decline >= 0) market->declineTrade(decline);
}

void TradePanel::drawNewOffer(Ui& ui, Game& game, int self, Rectangle a) {
    Market* market = game.getMarket();
    Resources* mine = game.getPlayer(self).resources;
    ui.playerPicker(a.x, a.y, game, self, recipient);
    float col = (a.width - 28) / 2;
    ui.text("You give", a.x, a.y + 56, 18, TEXT, Ui::BOLD);
    ui.text("You want", a.x + col + 28, a.y + 56, 18, TEXT, Ui::BOLD);
    int sum = 0, used = 0;
    for (int i = 0; i < 4; i++) {
        float y = a.y + 84 + i * 57;
        ui.slider(a.x, y, col, GOODS[i], give[i], 0, min(500, goodsOf(mine, i)), 10);
        ui.slider(a.x + col + 28, y, col, GOODS[i], want[i], 0, 500, 10);
        sum += give[i] + want[i];
    }
    for (int i = 0; i < market->getCount(); i++) {
        if (market->getOffer(i).active) used++;
    }
    ui.toggle(a.x, a.y + 320, "Smuggle it", smuggling);
    bool partners = recipient >= 0 && game.getDiplomacy()->hasTreaty(self, recipient, "Trade");
    ui.text(smuggling ? "No customs, 30% risk of being caught" : partners ? "Treaty partners pay no customs" : "Customs keep 10% of the goods", a.x + 165, a.y + 323, 16, MUTED);
    if (ui.button(Rectangle{ a.x, a.y + 364, a.width, 42 }, used < 10 ? "Send offer" : "The market is full", Ui::NORMAL, recipient >= 0 && sum > 0 && used < 10)) {
        market->proposeTrade(self, recipient, give[0], give[1], give[2], give[3], want[0], want[1], want[2], want[3], smuggling);
        for (int i = 0; i < 4; i++) give[i] = want[i] = 0;
        smuggling = false;
    }
}
