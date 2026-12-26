#ifndef HUD_H
#define HUD_H

#include "Auth.h"
#include "SpecialMissions.h"
#include <optional>
#include <string>
#include <vector>

namespace KUET {

    // What is drawn over the game during a mission: the ride's progress, the
    // arrow to the next stop, and the pause, help and result panels. Each function
    // sets the view it needs and tells the screen, so clicks land on its buttons.
    // `zoom` enlarges the panels on large or far-away screens.
    namespace Hud {

        struct Rule { Art::Icon icon; std::string words; bool broken; };

        struct RideStatus {
            std::string heading;        // "Mission 2 of 5"
            std::string passenger, destination;
            bool aboard = false;        // the passenger is on the rickshaw
            int score = 0, fare = 0;
            float distance = 0.f;       // to the next stop
            float fuel = 1.f, body = 1.f;       // 0 to 1
            float timeLeft = 0.f, timeLimit = 1.f;
            std::vector<Rule> rules;
            bool noFuel = false;
            // Special rides only
            std::string task;           // what to do now, instead of the usual words
            std::string corner;         // instead of the score
            bool running = false;       // the clock is, even without a passenger aboard
            bool waiting = false;       // is there a passenger to pick up?
            bool hasStop = true;        // is there somewhere to point to?
            std::string stopWords = "Drop here";
            std::optional<RideMeter> meter;     // instead of the body gauge
            std::string words, banner;
            sf::Vector2f speaker;       // who says the words, in window coordinates
            std::optional<sf::Vector2f> glass;  // how far the tea leans, 1 = to the rim
            sf::Vector2f stop;          // the next stop, in window coordinates
        };

        struct SpecialResult {
            bool done = false;
            SpecialRide ride;
            std::string reason;         // why it failed
            int fare = 0, stars = 0;
            float seconds = 0.f;
            bool record = false;        // more stars than ever before
        };

        struct RideResult {
            bool done = false;          // delivered, or failed?
            bool custom = false;
            std::string reason;         // why it failed
            int fare = 0, score = 0, finished = 0;      // rides finished, of 5
            float seconds = 0.f;        // how long the ride took
            std::string next;           // the next ride, empty after the last one
            bool canRetry = false;
            bool opensSpecials = false; // the last story mission: the special rides are open now
        };

        void ride(sf::RenderTarget& target, PlayingScreen& screen, const RideStatus& status, float zoom, float time,
                  bool pauseButton);
        void paused(sf::RenderTarget& target, PlayingScreen& screen, float zoom);
        void help(sf::RenderTarget& target, PlayingScreen& screen, float zoom);
        // Before a special ride: what it is about
        void briefing(sf::RenderTarget& target, PlayingScreen& screen, SpecialRide ride, int bestStars, float zoom, float time);
        // `time` counts from the moment the ride ended
        void result(sf::RenderTarget& target, PlayingScreen& screen, const RideResult& result, float zoom, float time);
        void result(sf::RenderTarget& target, PlayingScreen& screen, const SpecialResult& result, float zoom, float time);
    }
}

#endif
