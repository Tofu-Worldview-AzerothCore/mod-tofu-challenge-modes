#ifndef AZEROTHCORE_CHALLENGEMODES_H
#define AZEROTHCORE_CHALLENGEMODES_H

#include "ScriptMgr.h"
#include "Player.h"
#include "Config.h"
#include "Chat.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "GameObjectAI.h"
#include "Pet.h"
#include <array>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

// Player setting indexes under the "mod-challenge-modes" source. Never renumber: the values are stored per character in character_settings.
enum ChallengeModeSettings
{
    SETTING_HARDCORE           = 0,
    SETTING_SEMI_HARDCORE      = 1, // retired (SemiHardcore.Enable = 0)
    SETTING_SELF_CRAFTED       = 2, // shown in game as "Self-Made"
    SETTING_ITEM_QUALITY_LEVEL = 3, // shown in game as "Threadbare"
    SETTING_SLOW_XP_GAIN       = 4, // retired
    SETTING_VERY_SLOW_XP_GAIN  = 5, // retired
    SETTING_QUEST_XP_ONLY      = 6, // shown in game as "Wayfarer"
    SETTING_IRON_MAN           = 7, // retired
    HARDCORE_DEAD              = 8, // state flag, not a challenge: died on Hardcore (ChallengeModes::isFallen)
    SETTING_ONE_RATE           = 9, // shown in game as "The Long Road"
    SETTING_PROGRESSION        = 10, // read by mod-individual-progression (IndividualProgression.Tofu.ModeSettingIndex)
    SETTING_COMPLETED          = 11, // state flag: bitmask (1 << challenge index) of challenges finished at their DisableLevel, or, with Progression, when the final raid was beaten
    SETTING_REWARDS_PAID       = 12, // state flag: bitmask (1 << challenge index) of challenges that are still on after paying their last level's rewards (one held past level 80 by Progression, Progression itself)
    SETTING_FULL_RUN_CREDIT    = 13, // state flag: 0 none, 1 the achievement for a finished full run is owed (GM mode blocked it, retried at login), 2 given
    SETTING_EXILED             = 14  // no way onto GM Island
};

// The status buffs: permanent auras that say what a character is on and what it finished. They are independent, so a character can have several. Rows in spell_dbc and the client's Spell.dbc; mod-forever-journal's addon writes the list into the tooltips of CHALLENGE_BUFF_ACTIVE and CHALLENGE_BUFF_SOME, the others say everything in their own text.
enum ChallengeStatusBuff : uint32
{
    CHALLENGE_BUFF_NONE        = 0,
    CHALLENGE_BUFF_ACTIVE      = 900080, // Oathbound: at least one challenge, or Progression, is running
    CHALLENGE_BUFF_CHALLENGES  = 900081, // Exalted Oathkeeper: finished every challenge (has the master achievement, and none still runs)
    CHALLENGE_BUFF_PROGRESSION = 900082, // Witness of the Ages: finished Progression, taken at the start and played through the final raid
    CHALLENGE_BUFF_SOME        = 900084  // Oathkeeper: finished at least one challenge, not every one
};

constexpr std::array<ChallengeStatusBuff, 4> CHALLENGE_STATUS_BUFFS = { CHALLENGE_BUFF_ACTIVE, CHALLENGE_BUFF_CHALLENGES, CHALLENGE_BUFF_PROGRESSION, CHALLENGE_BUFF_SOME };

constexpr uint8 CHALLENGE_MODE_COUNT = 15; // indexes 0 to 14; the state flags (8 and 11 to 13) are skipped wherever modes are iterated (IsChallengeIndex); their definitions stay empty and disabled

enum AllowedProfessions
{
    RUNEFORGING    = 53428,
    POISONS        = 2842,
    BEAST_TRAINING = 5149
};

struct ChallengeItemReward
{
    uint32 itemId;
    uint32 count;
};

// A new character's answer to whether it takes challenges, player setting mod-tofu-challenge-choice, index 0 (ChallengeModes.FirstLoginChoice.Enable). Never renumber.
enum ChallengeChoice : uint32
{
    CHALLENGE_CHOICE_NONE = 0, // never asked: a character from before the choice, or a bot
    CHALLENGE_CHOICE_OPEN = 1, // asked, not answered
    CHALLENGE_CHOICE_NO   = 2, // never wants challenges
    CHALLENGE_CHOICE_YES  = 3  // took what it wanted
};

// Where a character stands under the rule for groups. Whoever runs a challenge groups with others that run or finished one; whoever finished one and runs none groups with everybody; whoever never took one groups with others like it and with those that finished one.
enum ChallengeSide : uint8
{
    CHALLENGE_SIDE_FREE         = 0, // runs none, finished none; every random and class bot
    CHALLENGE_SIDE_RUNNING      = 1, // at least one challenge other than Progression is on
    CHALLENGE_SIDE_FINISHED     = 2, // runs none, finished at least one
    CHALLENGE_SIDE_UNDECIDED    = 3, // a new character that has not answered the first-login question: no group at all
    CHALLENGE_SIDE_NEVER_PLAYED = 4  // never logged in, so the question was never asked: no group at all
};

// A line of a challenge's short rules.
enum ChallengeRuleKind : char
{
    CHALLENGE_RULE_FACT  = 'W', // how it ends, and with whom you may deal
    CHALLENGE_RULE_LIMIT = 'R', // what you may not do
    CHALLENGE_RULE_NOTE  = 'G'  // what the line above it means
};

struct ChallengeRule
{
    ChallengeRuleKind kind;
    std::string text;
};

// Everything the conf file says about one challenge. Keys are "<ConfName>.<Option>", for example "Hardcore.TitleRewards".
struct ChallengeDefinition
{
    std::string confName;
    std::string displayName;
    bool enable = false;
    uint32 disableLevel = 0;
    float xpMultiplier = 1.0f;
    uint32 itemRewardAmount = 1;
    std::map<uint8, std::vector<uint32>> titleRewards;
    std::map<uint8, uint32> talentRewards;
    std::map<uint8, std::vector<ChallengeItemReward>> itemRewards;
    std::map<uint8, uint32> goldRewards;
    std::map<uint8, std::vector<uint32>> achievementRewards;
    std::map<uint8, std::vector<std::string>> tcgCodeRewards; // mod-tcg-vendors reward_group keys, one code each
    std::string rewardMailSubject; // placeholders {MODE} and {LEVEL}
    std::string rewardMailBody; // placeholders {MODE}, {LEVEL}, and {CODES}
};

class ChallengeModes
{
public:
    static ChallengeModes* instance();

    bool challengesEnabled = false;
    bool groupRestriction = true;
    bool tradeRestriction = false; // ChallengeModes.TradeRestriction
    bool mailRestriction = false; // ChallengeModes.MailRestriction
    std::unordered_set<uint32> mailExemptItems; // ChallengeModes.MailRestriction.ExemptItems: sent and taken freely between characters of one account
    bool auctionRestriction = false; // ChallengeModes.AuctionRestriction
    bool enforceEquipmentEnabled = true;
    bool fullRunEnabled = true; // ChallengeModes.FullRun.Enable: challenges on a character with Progression stay on past level 80 until the final raid is beaten
    bool blockDeathKnightSkip = true; // ChallengeModes.BlockDeathKnightSkip: challenge characters cannot use mod-skip-dk-starting-area's skip at the Lich King
    bool statusBuffEnabled = false; // ChallengeModes.StatusBuff.Enable
    uint32 challengeGuildId = 0; // ChallengeModes.Guild.Id: guild a character joins when it takes its first challenge (0 = off); always a challenge guild
    bool guildRestriction = false; // ChallengeModes.Guild.Restriction: challenge guilds and other guilds do not mix (ChallengeModes_GuildRules)
    std::unordered_set<uint32> openGuildIds; // StarterGuild.Alliance and .Horde (mod-starter-guild): never a challenge guild, whoever leads it, because every new character joins it
    bool firstLoginChoice = false; // ChallengeModes.FirstLoginChoice.Enable: a new character says first whether it takes challenges
    bool progressionGroupsByExpansion = false; // IndividualProgression.Tofu.GroupByExpansion.Enable: mod-individual-progression keeps the rule, this module only describes it
    uint32 itemQualityMax = ITEM_QUALITY_UNCOMMON;
    uint32 outlandItemLevel = 85; // ItemQualityLevel.Rare.OutlandItemLevel: blue gear from this item level on is Outland's
    uint32 northrendItemLevel = 135; // ItemQualityLevel.Rare.NorthrendItemLevel: blue gear from this item level on is Northrend's
    float exploreXpMultiplier = 3.0f; // QuestXpOnly.ExploreXPMultiplier: Wayfarer's experience from exploration
    bool tcgCodesConfigured = false; // ChallengeModes.TcgCodes.Enable
    bool tcgCodesAvailable = false; // the codes table was found at startup
    std::string tcgCodesTable = "account_tcg_codes";
    uint32 rewardMailSender = 16128; // ChallengeModes.RewardMail.Sender: creature entry the reward mails come from (16128 Rhonin); 0 = the player, on GM stationery
    uint32 masterAchievementId = 0; // ChallengeModes.Master.AchievementId: completing it sends the master reward mail (0 = off)
    std::vector<std::string> masterTcgCodeRewards; // ChallengeModes.Master.TcgCodeRewards: reward_group keys, one code each
    std::vector<ChallengeItemReward> masterItemRewards; // ChallengeModes.Master.ItemRewards
    uint32 masterGoldReward = 0; // ChallengeModes.Master.GoldReward: copper in the master reward mail
    std::string masterMailSubject;
    std::string masterMailBody; // placeholder {CODES}
    std::array<ChallengeDefinition, CHALLENGE_MODE_COUNT> definitions;
    std::unordered_set<uint32> hardcoreBlockedSpells;
    std::unordered_set<uint32> selfCraftedExtraExemptItems; // SelfCrafted.ExemptItems
    std::unordered_set<uint32> itemQualityExtraExemptItems; // ItemQualityLevel.ExemptItems
    std::unordered_set<uint32> questNeededItems; // filled at startup from quest_template
    std::unordered_set<uint32> startingGearItems; // filled at startup from CharStartOutfit.dbc, playercreateinfo_item, and the pre-3.3 starting kits
    std::unordered_set<uint32> professionToolItems; // filled at startup from the Totem fields of every spell

    [[nodiscard]] bool enabled() const { return challengesEnabled; }
    [[nodiscard]] bool challengeEnabled(ChallengeModeSettings setting) const;
    [[nodiscard]] uint32 getDisableLevel(ChallengeModeSettings setting) const;
    [[nodiscard]] float getXpBonusForChallenge(ChallengeModeSettings setting) const;
    bool challengeEnabledForPlayer(ChallengeModeSettings setting, Player* player) const;
    [[nodiscard]] ChallengeDefinition const* getDefinition(ChallengeModeSettings setting) const;
    [[nodiscard]] std::string const& getDisplayName(ChallengeModeSettings setting) const;

    // Rules shared by several scripts
    bool hasRestrictingChallenge(Player* player) const; // any active challenge other than Progression
    // Any challenge together with Progression (really applied): it does not end at its DisableLevel but when Progression is finished, with the final raid.
    bool isHeldByProgression(Player* player) const;
    // A full run: all six challenges and Progression (really applied) on, at any level, and none of the six finished before. Only this earns Making the Impossible Possible.
    bool isFullRun(Player* player) const;
    // Fallen (Oathfallen, ChallengeModes_Fallen.cpp): on Hardcore, and it has died. Only a GM pardon ends it.
    bool isFallen(Player* player) const;
    // Two characters may share a group when both or neither are restricted, or when the one that is not has finished a challenge: it is still a challenge character, and may deal with both sides.
    bool canGroupTogether(Player* first, Player* second) const;
    // The same rule for characters that may be offline. A group needs every pair to fit, so one that finished a challenge never brings the two sides together. mod-tofubots-adjustments and mod-autonomous-altbots go by these.
    ChallengeSide sideOf(Player* player) const;
    ChallengeSide sideOf(ObjectGuid character) const; // reads an offline character's settings from the database
    ChallengeSide sideFromSaved(std::vector<PlayerSetting> const& challenges, std::vector<PlayerSetting> const& choice, uint8 level, uint8 classId, uint32 atLogin) const; // from rows the caller has read: character_settings of the sources mod-challenge-modes and mod-tofu-challenge-choice, and characters
    static bool sidesFit(ChallengeSide first, ChallengeSide second);
    ObjectGuid misfitInGroup(ObjectGuid character, Group const* group) const; // the first other member, offline ones too, that it does not fit; empty when it fits all of them
    static std::string whyApart(std::string const& name, ChallengeSide side, std::string const& other, ChallengeSide otherSide); // why the first cannot join the other, for a third person to read
    // The same rule for goods, when the other character may be offline: whether `player` may take from, or sell to, that character. GMs are free on both sides.
    bool canDealWith(Player* player, ObjectGuid other) const;
    // Ends the challenges when a character with Progression beat the final raid, or when Progression does not hold a character past their DisableLevel (any more), then gives the full run's achievement if it is owed. Call it through scheduleFullRunCheck.
    void settleFullRun(Player* player) const;
    void creditFullRun(Player* player) const;
    void scheduleFullRunCheck(Player* player, bool reachedLevel = false, Milliseconds delay = 100ms) const; // settleFullRun on the player's next update; reachedLevel also tells a held character what level 80 means for it
    void endChallenge(Player* player, ChallengeModeSettings setting) const; // clears the setting and records it as completed
    bool rewardsPaid(Player* player, ChallengeModeSettings setting) const;
    void setRewardsPaid(Player* player, ChallengeModeSettings setting, bool paid) const;
    [[nodiscard]] uint8 lastRewardLevel(ChallengeModeSettings setting) const; // the DisableLevel, or the highest level with a reward for a challenge without one
    std::string activeChallengeList(Player* player) const;
    // Taking challenges, for the Journal's pages (the shrine only gives directions). A refusal comes with its reason, a sentence for the player.
    bool canTakeChallenges(Player const* player, std::string* reason = nullptr) const; // challenges are on, and the character is level 1, or a death knight up to level 55
    // A new character that has not said yet whether it takes challenges. Until it does it cannot group, trade, take player mail, bid at auction, or use the guild bank, so that nothing reaches it before its challenges start. Ends without an answer when it passes the level for challenges.
    bool isUndecided(Player const* player) const;
    // Its answer, for good: these challenges (Progression included), or none for never. False, with the reason, when it is not undecided or none of them could be taken; it stays undecided then.
    bool decide(Player* player, std::vector<ChallengeModeSettings> const& settings, std::string* reason = nullptr) const;
    bool isOfferable(Player* player, ChallengeModeSettings setting) const; // the mode is on, not held, and does not exclude one that is held
    bool takeChallenge(Player* player, ChallengeModeSettings setting, std::string* reason = nullptr, bool anyLevel = false) const; // checks everything, then turns the challenge on for good; anyLevel (GM command .challenge add) leaves out the level rule
    // The status buffs. statusLines is what a buff's tooltip lists under its own text. CHALLENGE_BUFF_ACTIVE: each active challenge, then "Progression: <next goal> (stage N)". CHALLENGE_BUFF_SOME: each finished challenge. Empty for the others, and for a buff the character does not have.
    bool isProgressionRunning(Player* player) const; // taken, applied, and the final raid not beaten
    bool isProgressionFinished(Player* player) const; // taken, applied, and the final raid beaten; false for a character that never took it
    bool hasStatusBuff(Player* player, ChallengeStatusBuff buff) const; // whether the character should have it
    std::vector<std::string> statusLines(Player* player, ChallengeStatusBuff buff) const;
    void updateStatusBuff(Player* player) const; // puts on the buffs the character should have and takes the others off
    bool isSelfCraftedExempt(ItemTemplate const* proto) const;
    // The shrine's rules text ("Hardcore: if you die, ..."), and its grouping sentence (empty for Progression). mod-forever-journal shows the same text.
    std::string describe(ChallengeModeSettings setting) const;
    std::string describeGroupRule(ChallengeModeSettings setting) const;
    std::vector<ChallengeRule> shortRules(ChallengeModeSettings setting) const; // the same rules as a few short lines, for mod-forever-journal's tooltips
    [[nodiscard]] static std::string codeItemName(std::string const& group); // the item a mod-tcg-vendors reward_group key stands for; an unknown key is given back as it is
    std::string exemptItemNames(ChallengeModeSettings setting) const; // names of the items in <Mode>.ExemptItems (Self-Made, Threadbare) as an Oxford-comma list; empty when none
    bool isEquipAllowed(Player* player, Item* item, std::string* reason = nullptr) const;
    // Threadbare: whether a blue (Rare) item may be worn, because the character is on Progression and has reached the level cap of the item's expansion.
    bool isRareGearAllowed(Player* player, ItemTemplate const* proto) const;
    // Self-Made and Threadbare: whether this heirloom may be worn now (with Progression, at the level cap).
    bool isHeirloomAllowed(Player* player, ItemTemplate const* proto) const;
    // Takes heirlooms off once they are no longer allowed; called every 5 seconds.
    void checkHeirlooms(Player* player) const;
    // Wayfarer flies the ordinary way: turns the core's instant flight off for the character. True when it was on.
    bool turnOffInstantFlight(Player* player) const;
    // Exiled: whether the character is kept off GM Island, and whether a place is on it.
    bool isExiled(Player* player) const;
    static bool isOnGMIsland(uint32 mapId, float x, float y, float z);
    void enforceExile(Player* player) const; // every 5 seconds: moves a hearthstone bound on the island, and sends home whoever is there without leave
    void enforceEquipment(Player* player) const;
    // Whether a character's status makes the guild it leads a challenge guild: it is on a challenge other than Progression, or has finished one. The character may be offline.
    bool leadsChallengeGuild(ObjectGuid character) const;
    bool isChallengeGuild(Guild const* guild) const; // by its guild master, except the guild of ChallengeModes.Guild.Id (always) and the starter guild (never)
    // Whether a character may join a guild of that kind: on a challenge only a challenge guild, never on one only another guild, and one that finished its challenges either. GMs may join any. The character may be offline.
    bool canJoinGuildKind(ObjectGuid character, bool challengeGuild) const;
    // The guild of ChallengeModes.Guild.Id. canJoinChallengeGuild is false, with the reason, when the guild is missing or the character leads another kind of guild that has other members.
    bool canJoinChallengeGuild(Player* player, std::string* reason = nullptr) const;
    void moveToChallengeGuild(Player* player) const; // leaves a guild that is no challenge guild (as /gquit does) and joins the guild of ChallengeModes.Guild.Id at its lowest rank; a character in a challenge guild stays there
    void scheduleEquipmentCheck(Player* player) const;
    bool isCompleted(Player* player, ChallengeModeSettings setting) const;
    void markCompleted(Player* player, ChallengeModeSettings setting) const;
    void grantLevelRewards(Player* player, ChallengeModeSettings setting, uint8 level) const;
    void grantMasterReward(Player* player) const; // once per character, when masterAchievementId completes
    // One reward mail (more only when the items need more than 12 slots): gold, items, and fresh TCG codes in the body. Returns true when a mail was sent.
    bool sendRewardMail(Player* player, std::string const& subject, std::string body, uint32 gold, std::vector<ChallengeItemReward> const& items, std::vector<std::string> const& tcgGroups, std::string const& context) const;
    void validateRewardMail(); // startup and config reload: checks the sender creature and the master achievement
    void buildStartupData();
    [[nodiscard]] bool tcgCodesActive() const { return tcgCodesConfigured && tcgCodesAvailable; }
    void checkTcgCodesTable(); // startup only: looks for the codes table in the characters database
    void validateTcgCodeRewards() const; // startup and config reload: logs malformed or unknown reward_group keys
};

#define sChallengeModes ChallengeModes::instance()

#endif //AZEROTHCORE_CHALLENGEMODES_H
