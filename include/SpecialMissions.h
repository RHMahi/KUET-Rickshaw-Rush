#ifndef SPECIAL_MISSIONS_H
#define SPECIAL_MISSIONS_H

#include "Autopilot.h"
#include "Missions.h"
#include "Passenger.h"
#include "RickshawArt.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace KUET {

    // The six special rides. They open when all five story missions are done, and
    // each plays by rules of its own. Every ride earns one to three stars.
    enum class SpecialRide { Exam, Tea, Rain, Race, Night, Vip };
    constexpr int SpecialRideCount = 6;
    // The unlocked-mission number of a player who has finished all five
    constexpr int SpecialsUnlockedAt = 6;

    // What the menu and the panel before the ride say about it
    struct SpecialInfo {
        const char* name;
        const char* pitch;                      // one line
        struct Tip { Art::Icon icon; const char* words; };
        std::array<Tip, 3> tips;
        const char* stars;                      // how to get all three
        int fare, seconds;                      // the most it can pay, and the clock
    };
    const SpecialInfo& specialInfo(SpecialRide ride);

    // A place to stop during a ride
    struct RideStop { std::string name; sf::Vector2f at; bool done = false; };

    // The number that matters most on this ride, for the panel in the corner
    struct RideMeter { Art::Icon icon; std::string label, value; float share; };

    class SpecialMission : public PassengerMission {
    public:
        // Things to be heard, in the order they happen
        enum class Cue { Good, Bad, Bell, Photo, Thunder };

        const SpecialRide ride;

        void Start(void* rickshaw) final;       // also parks the rickshaw where the ride begins
        void Update(float dt, void* rickshaw) final;

        // What happens to the rickshaw
        void bumped(const CampusHazard& hazard);
        void knocked();                         // ran into a wall

        // What to show
        Passenger& person() { return waiting; }
        // Everyone standing around, the passenger first
        virtual std::vector<Passenger*> people() { return {&waiting}; }
        int stars() const { return starCount; }
        virtual RideMeter meter() const = 0;
        virtual bool isDropping() const { return isPassengerPicked(); }    // or on the way to a passenger?
        virtual std::string task() const;
        virtual bool hasStop() const { return true; }       // is there somewhere to go right now?
        virtual const char* stopWords() const { return "Drop here"; }
        virtual bool isHeld() const { return false; }       // the rickshaw may not start yet
        virtual float rain() const { return 0.f; }
        virtual float darkness() const { return 0.f; }
        const std::vector<CampusHazard>& hazards() const { return extras; }
        const std::string& words() const { return speech; }        // someone talking; empty = nobody
        virtual sf::Vector2f speaker() const;               // where those words come from
        const std::string& banner() const { return headline; }     // big letters over the ride
        std::vector<Cue> takeCues();
        float time() const { return clock; }                // since the ride was opened

        // Slower than this, a speed breaker does no harm
        static constexpr float GentleSpeed = 95.f;
        // Losing this much speed at once is a crash into a wall
        static constexpr float HardKnock = 90.f;

    protected:
        SpecialMission(SpecialRide ride, const char* person, const char* place, sf::Vector2f from, sf::Vector2f to,
                       sf::Vector2f start, float heading);

        virtual void reset() {}
        virtual void board() {}                 // the passenger has just got on
        virtual void drive(float dt, Rickshaw& rickshaw) = 0;       // every frame from then on
        virtual void onBump(const CampusHazard&) {}
        virtual void onKnock() {}
        virtual const char* tooLate() const { return "Time's up!"; }

        void say(const std::string& line, float seconds = 3.2f);
        void announce(const std::string& line, float seconds);
        void cue(Cue sound) { cues.push_back(sound); }
        void goTo(const RideStop& stop);
        void finish(int fare, int stars);
        void fail(const std::string& reason);
        float distanceTo(sf::Vector2f place) const;
        bool isStoppedAt(sf::Vector2f place) const;
        float timeShare() const { return timeLimit / initialTimeLimit; }

        std::vector<CampusHazard> extras;       // on top of the ones that are always there
        Passenger waiting;

    private:
        sf::Vector2f startAt;
        float startHeading;
        bool aboard = false;
        int starCount = 0;
        float clock = 0.f;
        std::string speech, headline;
        float speechLeft = 0.f, headlineLeft = 0.f;
        std::vector<Cue> cues;
    };

    // 1. The gate of the exam hall closes, and the admit card is somewhere else
    class ExamRide : public SpecialMission {
    public:
        ExamRide();
        RideMeter meter() const override;
        std::string task() const override;
        const char* stopWords() const override { return stage == Stage::ToFriend ? "Admit card" : "Exam hall"; }
        float gateOpen() const;                 // 1 = wide open, 0 = shut
        sf::Vector2f gate() const;
        bool friendIsWaiting() const { return stage == Stage::ToFriend; }
        sf::Vector2f friendAt() const;
        std::vector<Passenger*> people() override { return {&waiting, &rafi}; }
    protected:
        void reset() override;
        void board() override;
        void drive(float dt, Rickshaw& rickshaw) override;
        const char* tooLate() const override { return "The exam gate is shut!"; }
    private:
        enum class Stage { ToHall, ToFriend, Back } stage = Stage::ToHall;
        float riding = 0.f;
        Passenger rafi;
    };

    // 2. A full glass on the seat. It swings with every start, turn and stop.
    class TeaRide : public SpecialMission {
    public:
        TeaRide();
        RideMeter meter() const override;
        std::string task() const override;
        float tea() const { return level; }                 // left in the glass, 0 to 1
        sf::Vector2f swing() const { return slosh; }        // 1 = up to the rim
        sf::Vector2f stall() const;
    protected:
        void reset() override;
        void board() override;
        void drive(float dt, Rickshaw& rickshaw) override;
        void onBump(const CampusHazard& hazard) override;
        void onKnock() override;
        const char* tooLate() const override { return "The tea went cold!"; }
    private:
        float level = 1.f;
        sf::Vector2f slosh, sloshSpeed, lastVelocity;
        int warned = 0;
        void spill(float share);
    };

    // 3. Wet roads, and every pothole looks like a puddle
    class RainRide : public SpecialMission {
    public:
        RainRide();
        RideMeter meter() const override;
        std::string task() const override;
        float rain() const override { return 1.f; }
        float lightning() const { return flash; }           // 0 to 1
    protected:
        void reset() override;
        void board() override;
        void drive(float dt, Rickshaw& rickshaw) override;
        void onBump(const CampusHazard& hazard) override;
    private:
        int hits = 0;
        float flash = 0.f, nextFlash = 0.f;
        static constexpr int HitsAllowed = 3;
    };

    // 4. Another rickshaw wants the same passengers. First to three wins.
    class RaceRide : public SpecialMission {
    public:
        explicit RaceRide(int playerPaint);
        RideMeter meter() const override;
        std::string task() const override;
        bool isDropping() const override { return false; }
        bool hasStop() const override { return caller >= 0; }
        bool isHeld() const override { return countdown > 0.f; }
        sf::Vector2f speaker() const override;
        Rickshaw& rival() { return other; }
        const Rickshaw& rival() const { return other; }
        int won() const { return mine; }
        int lost() const { return theirs; }
        static constexpr int Goal = 3;
        static const char* rivalName() { return "Kuddus Mama"; }
    protected:
        void reset() override;
        void drive(float dt, Rickshaw& rickshaw) override;
    private:
        Rickshaw other;
        Autopilot pilot;
        std::vector<RideStop> callers;
        std::vector<sf::FloatRect> walls;
        int mine = 0, theirs = 0, caller = -1;
        float countdown = 0.f, nextCall = 0.f, sinceBump = 0.f, stuck = 0.f;
        void call(const Rickshaw& rickshaw);
        void taken(bool byPlayer);
    };

    // 5. Three students, three halls, and no light but the headlight
    class NightRide : public SpecialMission {
    public:
        NightRide();
        RideMeter meter() const override;
        std::string task() const override;
        float darkness() const override { return 1.f; }
        float lamps() const;                    // 1 = lit, 0 = load shedding
        const std::vector<RideStop>& halls() const { return stops; }
        std::vector<Passenger*> people() override { return {&waiting, &others[0], &others[1]}; }
    protected:
        void reset() override;
        void board() override;
        void drive(float dt, Rickshaw& rickshaw) override;
        void onBump(const CampusHazard& hazard) override;
        const char* tooLate() const override { return "The hall gates are locked!"; }
    private:
        std::vector<RideStop> stops;
        std::vector<Passenger> others;
        int bumps = 0;
        float riding = 0.f;
        int left() const;
        void nearest();
    };

    // 6. The chief guest sees the campus. Three photo stops, and not one jolt.
    class VipRide : public SpecialMission {
    public:
        VipRide();
        RideMeter meter() const override;
        std::string task() const override;
        const char* stopWords() const override { return "Photo here"; }
        float flash() const { return light; }               // of the camera, 0 to 1
        float posing() const { return hold / PoseTime; }     // 0 to 1 while standing still at a stop
        const std::vector<RideStop>& sights() const { return stops; }
    protected:
        void reset() override;
        void board() override;
        void drive(float dt, Rickshaw& rickshaw) override;
        void onBump(const CampusHazard& hazard) override;
        void onKnock() override;
        const char* tooLate() const override { return "The ceremony started without the guest!"; }
    private:
        static constexpr float PoseTime = 1.5f;
        std::vector<RideStop> stops;
        float hold = 0.f, light = 0.f;
    };

    std::unique_ptr<SpecialMission> makeSpecial(SpecialRide ride, int playerPaint);

    // The hazard under the wheels, if it is one that can be felt at this speed
    const CampusHazard* hazardUnder(const Rickshaw& rickshaw, const std::vector<CampusHazard>& hazards, float gentleSpeed);
}

#endif
