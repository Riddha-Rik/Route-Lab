#pragma once
// On-screen HUD that stays visible while rendering is skipped.
#include "mod/level_slice.hpp"
#include "mod/takeover.hpp"         // the human takeover's line under the badge
#include "mod/replay_panel.hpp"     // GD's record of the deepest verified attempt, in the free corner

using namespace p1;

#include "mod/touch_controls.hpp"   // Android: the on-screen buttons that stand in for the keys
#include "mod/progress_bars.hpp"    // the solve session's bars, drawn as GD's own level bar

// ---- On-screen HUD: keeps progress visible even in fast mode (render skip) ----
// Attached to the game layer's parent (the scene), so even when PlayLayer::visit skips rendering
// it is drawn independently by the scene's visit. Progress text sits on top of the black screen.
// Note: the label is not cached as a raw pointer; it is looked up by tag every time. Touching a
// raw pointer after a scene rebuild has freed the old label is UB (access violation inside
// update -> freeze)
constexpr int HUD_TAG = 0x51D50;
constexpr int KEYS_TAG = 0x51D52;
constexpr int BADGE_TAG = 0x51D53;
constexpr int ITERMAP_TAG = 0x51D54;
constexpr int TAKEOVER_TAG = 0x51D55;
constexpr int STATUS_CARD_TAG = 0x51D56;

// Every overlay is one column down the LEFT edge, laid out top to bottom in a single pass.
//
// [2026-08-23] It used to say here that the right and bottom of getWinSize() are not reliably on
// screen: measured in a "1706x960 worker window", a label at design y=10 did not appear at all
// and one at design x=559 was clipped. [2026-08-28] THAT WAS THE INSTRUMENT. The display is at
// 144 DPI, GD is DPI-aware and the capture tool was not, so the window's real client area is
// 2560x1440 and every screenshot was cropped to the top-left 1706x960 of it. The labels were on
// screen; they were outside the picture. Asking Windows the same question with and without DPI
// awareness settles it, and py/gdtas/window.py now declares awareness.
//
// The column stays at the top-left, which is a good place for it and where everything already
// expects to find it -- but a corner is now a corner (the iteration map's strip uses the
// bottom-right), and nothing here should be justified by that retracted measurement again.
struct OverlayCursor { float y; };

// Fetch or create one overlay label and put it at the cursor. The cursor is NOT moved here: the
// caller fills the label first and then calls overlayAdvance, so the row below is placed under the
// text this frame draws. Measuring before the fill placed it under the PREVIOUS text -- nothing at
// all on a label just created, so on a fresh scene (a level swapped in, the next level of a one-
// session run) the bars and the keys were laid out over the session text, and a level that sat
// paused after that first frame (no update, so no second layout) kept two blocks drawn on top of
// each other.
// `id` is the Geode node ID: the lookup is still by tag, but these hang off a layer the game
// owns, so other mods need a name for them.
inline geode::Label* overlayLabel(cocos2d::CCNode* parent, int tag,
                                            const std::string& id, const char* font,
                                            float scale, bool visible, OverlayCursor& cur) {
    using namespace cocos2d;
    auto* lbl = static_cast<geode::Label*>(parent->getChildByTag(tag));
    if (!visible) {
        if (lbl) lbl->setVisible(false);
        return nullptr;
    }
    if (!lbl) {
        lbl = geode::Label::create(std::string(), geode::ZStringView(font));
        if (!lbl) return nullptr;
        lbl->setTag(tag);
        lbl->setID(id);
        lbl->setAnchorPoint({0.f, 1.f});
        lbl->setScale(scale);
        lbl->setZOrder(1 << 20);
        parent->addChild(lbl);
    }
    lbl->setVisible(true);
    lbl->setPositionX(10.f);
    lbl->setPositionY(cur.y);
    return lbl;
}

// Move the cursor past a label overlayLabel placed and the caller has filled.
inline void overlayAdvance(geode::Label* lbl, OverlayCursor& cur) {
    if (lbl) cur.y -= lbl->getContentSize().height * lbl->getScaleY() + 3.f;
}

// How the game is being advanced right now, in the words the keys use.
// "FAST" means the fast loop owns the frames (the spectating notch does nothing there); anything
// else is the notch the arrow keys set. Slow motion is a separate divider on dt, so it is
// reported separately rather than folded into the multiplier.
inline void speedText(char* out, size_t n) {
    const bool fastLoop = g_started && !g_sessionOver && g_cfg.fastdt > 0 && !g_realtimeOverride;
    char slow[24] = "";
    if (g_slowmo > 1.f) snprintf(slow, sizeof(slow), "  slowmo 1/%.0f", (double)g_slowmo);
    if (fastLoop)
        snprintf(out, n, "FAST (%d loops/frame)%s", g_cfg.fastloops, slow);
    else
        snprintf(out, n, "%gx%s", (double)g_watchSpeed, slow);
}

// Compact controls legend below the run status. Touch buttons carry their own labels.
inline void fillKeysHud(geode::Label* lbl) {
    if (!lbl) return;
#ifdef GEODE_IS_WINDOWS
    static auto last = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - last < std::chrono::milliseconds(200) && *lbl->getString()) return;
    last = now;
    const bool solving = showingSolve();
    std::string text = fmt::format("{} Pause   {} Restart   {} Exit",
                                   keyName(Key::Pause), keyName(Key::Replay), keyName(Key::Quit));
    if (solving) {
        text += fmt::format("\n{} Render   {} Preview   {} Map",
                            keyName(Key::Render), keyName(Key::ReplayPanel), keyName(Key::Itermap));
    } else {
        text += fmt::format("\n{} / {} Seek   {} / {} Speed   {} Map",
                            keyName(Key::SeekBack), keyName(Key::SeekForward),
                            keyName(Key::Slower), keyName(Key::Faster), keyName(Key::Itermap));
    }
    text += fmt::format("\n{} / {} Step   {} Hitboxes   {} HUD",
                        keyName(Key::Step1), keyName(Key::Step10),
                        keyName(Key::Hitboxes), keyName(Key::Overlay));
    if (text != lbl->getString()) lbl->setString(text.c_str());
#else
    (void)lbl;
#endif
}

// The bot badge. Shown whenever the mod is driving, and NOT hidden by F1 or by cfg `hud=0`:
// spec §9 asks that a replay be visibly a replay, so this one is not the user's to turn off.
// It is the only overlay with that property, and it is the only place the product name appears
// (the session HUD under it used to repeat it).
// The level is deliberately NOT in it: at this font size the badge was wide enough to sit on
// top of the progress bar underneath, and the level is already in the window title and in the
// session block. What the badge is for is saying that this run is a bot's -- and which version
// of the mod's: a screenshot or a recording then says what produced the run. The version is the
// mod's own (mod.json, as the play menu reads it), never a literal.
inline void fillBotBadge(geode::Label* lbl) {
    if (!lbl) return;
    static int s_wasMode = -1;
    static const std::string s_version = geode::Mod::get()->getVersion().toVString();
    // The whole solve session, not only the moments the search thread is running. The loop
    // alternates searching with replaying its own candidates, and a badge driven by the narrow
    // predicate flipped to REPLAY and back on every iteration -- which reads as the mod changing
    // mode a dozen times rather than getting on with one job.
    // A person playing through a takeover (mod/takeover.hpp) is still a bot session -- nothing it
    // does is recorded -- and the badge says whose input it is.
    const int mode = showingSolve() ? 1 : takeover::personDriving() ? 2 : 0;
    if (!*lbl->getString() || mode != s_wasMode) {
        s_wasMode = mode;
        const std::string text = "ROUTE LAB " + s_version
                               + (mode == 1 ? " - SEARCHING" : mode == 2 ? " - HUMAN INPUT" : " - BOT REPLAY");
        lbl->setString(text.c_str());
    }
}

// The badge's size: 0.28 of bigFont, and smaller where GD's own progress bar would reach it. That
// bar sits at the top centre, 210 pt wide, on the badge's line, and a window's width in points
// follows its aspect ratio, so the room left of it does too. Measured with the badge at 0.35
// (x 10.0 to 197.4): the bar starts at x 179.5 in a 16:9 window, 151.0 at 16:10 and 135.0 at 4:3,
// so 0.35 sat on the bar at every ratio and 0.28 (right edge at 160) still does at 16:10 and 4:3.
// The bar's left edge is the window's centre less 105 at all three, so it is taken from the window
// size alone, and no game node is read here: an overlay has no business computing world transforms
// on the game's own nodes. One window always gets one size, shown bar or not.
constexpr float kBadgeScale = 0.28f;
constexpr float kBadgeMinScale = 0.15f;
constexpr float kGdBarHalfWidth = 105.f;
inline void fitBotBadge(geode::Label* lbl) {
    using namespace cocos2d;
    if (!lbl) return;
    float s = kBadgeScale;
    const float w = lbl->getContentSize().width;
    if (w > 0.f) {
        const float barLeft = CCDirector::sharedDirector()->getWinSize().width * 0.5f - kGdBarHalfWidth;
        const float room = barLeft - 6.f - lbl->getPositionX();
        if (room < w * s) s = std::max(kBadgeMinScale, room / w);
    }
    if (lbl->getScale() != s) lbl->setScale(s);
}

inline void fillSessionHud(geode::Label* hud) {
    if (!hud) return;
    static auto last = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - last < std::chrono::milliseconds(200) && *hud->getString()) return;
    last = now;

    auto* level = PlayLayer::get();
    char speed[64];
    speedText(speed, sizeof(speed));
    const bool paused = g_paused || probe::g_pause;
    std::string text;
    if (showingSolve()) {
        const char* method = g_cfg.dpSearch == "beam" ? "Beam"
                           : g_cfg.dpSearch == "montecarlo" ? "Monte Carlo" : "Layer DP";
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            now - solver::g_solveStart).count();
        text = fmt::format("{}   Round {}   {}s", method, g_hudIter, seconds);
        if (g_sessionOver) text += "\nSearch ended";
        else text += fmt::format("\n{}   {}",
                                 renderingOn() ? "Render on" : "Render off", speed);
    } else {
        const double progress = level ? std::clamp((double)level->getCurrentPercent(), 0.0, 100.0) : 0.0;
        text = fmt::format("{:.1f}%   {}   {}", progress, speed,
                           g_sessionOver ? "Ended" : paused ? "Paused" : "Playing");
    }
    if (g_cfg.coinMode && !solver::g_coins.empty()) {
        const auto count = solver::coinsThisAttempt();
        text += fmt::format("\nCoins {}/{}", count, solver::g_coins.size());
        if (showingSolve()) text += fmt::format("   Best {}", std::max(count, solver::g_coinBest));
    }
    if (text != hud->getString()) hud->setString(text.c_str());
}

// One layout pass over every overlay: a single column down the top-left, in draw order.
// Called once per frame from the game layer's update.
inline void updateOverlays(cocos2d::CCNode* gameLayer) {
    using namespace cocos2d;
    CCNode* parent = gameLayer ? gameLayer->getParent() : nullptr;
    if (!parent) return;
    OverlayCursor cur{CCDirector::sharedDirector()->getWinSize().height - 8.f};
    const float top = cur.y;
    // 1. the bot badge -- neither F1 nor cfg hud=0 reaches it (spec 9)
    auto* badge = overlayLabel(parent, BADGE_TAG, "bot-badge"_spr, "bigFont.fnt", kBadgeScale,
                               botDriving(), cur);
    fillBotBadge(badge);
    if (badge) badge->setColor({123, 239, 217});
    fitBotBadge(badge);
    overlayAdvance(badge, cur);
    // 1b. the human takeover: whose input it is and how to end it. Like the badge, not the
    //     user's to hide -- it is the only place the end key is named while a person plays.
    {
        const std::string tk = botDriving() ? takeover::hudText() : std::string();
        auto* lbl = overlayLabel(parent, TAKEOVER_TAG, "takeover-hud"_spr, "chatFont.fnt", 0.6f,
                                 !tk.empty(), cur);
        if (lbl) {
            if (tk != lbl->getString()) lbl->setString(tk.c_str());
            overlayAdvance(lbl, cur);
        }
    }
    const bool show = g_hudOn && !g_overlayHidden;
    const bool showStatus = show && botDriving();
    auto* status = overlayLabel(parent, HUD_TAG, "session-hud"_spr, "chatFont.fnt", .56f,
                                showStatus, cur);
    fillSessionHud(status);
    overlayAdvance(status, cur);
    progressbars::updateBars(parent, showStatus, cur.y);
#ifdef GEODE_IS_WINDOWS
    auto* keys = overlayLabel(parent, KEYS_TAG, "keys-hud"_spr, "chatFont.fnt", .46f,
                              showStatus, cur);
    fillKeysHud(keys);
    if (keys) keys->setColor({174, 196, 210});
    overlayAdvance(keys, cur);
#endif
    auto* card = static_cast<CCLayerColor*>(parent->getChildByTag(STATUS_CARD_TAG));
    if (showStatus && !card) {
        card = CCLayerColor::create({13, 28, 42, 218}, 1.f, 1.f);
        if (card) {
            card->setTag(STATUS_CARD_TAG);
            card->setID("status-card"_spr);
            parent->addChild(card, (1 << 20) - 1);
        }
    }
    if (card) {
        card->setVisible(showStatus);
        if (showStatus) {
            float width = showingSolve() && g_cfg.dpSolve ? progressbars::kBarW : 0.f;
            for (int tag : {BADGE_TAG, TAKEOVER_TAG, HUD_TAG, KEYS_TAG}) {
                auto* row = parent->getChildByTag(tag);
                if (row && row->isVisible())
                    width = std::max(width, row->getScaledContentSize().width);
            }
            card->setPosition({5.f, cur.y});
            card->setContentSize({width + 10.f, top - cur.y + 4.f});
        }
    }
    // 4. the iteration map (F10). It owns its own corner rather than joining this column: the
    //    strip is a timeline of the whole level and the column reaches the middle of the screen,
    //    where a timeline sits on top of the thing it is a timeline OF. It takes no part in the
    //    cursor above, so turning it on cannot move any of the lines already there.
    itermap::draw(parent, PlayLayer::get());
    // The preview reserves the top-right area beside the status card.
    replaypanel::update(parent, show, {STATUS_CARD_TAG});
#ifndef GEODE_IS_WINDOWS
    // 5. the buttons standing in for the keys. Not hidden by the HUD button (it would hide
    //    itself), only folded by their own top button.
    touchpad::update(parent);
#endif
}
