#pragma once

enum class EnumCategory : uint16_t
{
    None = 0,
	Account		    = 1,
	User		    = 2,
    CraftJob        = 3,
    Party           = 4,        //  파티
    Squad           = 5,        //  스쿼드 (분대)

    Attraction      = 100,
        BattleRoyale,

    Field           = 1000,
        Zone,
        Portal,
        Arr, // arrival point
        Garden,
        Spawner,

    //  아이템
    Item            = 2000,
        Equip,
            Book,
            Orb,
            Toolbox,
            Drone,
            Feather,
            Core,
        Avatar      = 2100,
            Top,
            Bottom,
            Shoes,
            Head,
            Back,
            Earring,
            Face1,
            Face2,
            Ring,
        Food        = 2200,
        Alchemy     = 2300,
            Potion,
        Tool        = 2400,
            Sickle,
            Axe,
            Pickaxe,
            Spear,
            Fishingrod,
            Shovel,
            Icepick,
            Scissors,
        Material    = 2500,
            Herb,
            Wood,
            Stone,
            Ice,
            Wool,
            Fish,
            Bait,                   //  미끼
            DyeAvatar,                    //  염색
            DyeMount,
        Furniture   = 2600,
        ItemMount   = 2700,
        Pet         = 2800,
    Item_End,

    //  재화
    Currency        = 3000,         //  range marker
        Credit,                     //  무료
        Lumenstone,                 //  유료
        Gem,
        Mileage,
        GuildToken,
        FamePoint,
        EventCoin,
        GameCenterCoin,
    Currency_End,

    Subject         = 4000,
        Npc,
        Gatherable,                  //  채집대상
            Grass,
            Tree,
            Rock,
            Ground,
            IceRock,
            Icestatue,
            Beast,
            Sheep,
            Animal,
        Gatherable_End,
        PettableObject,
        Shop,
        FishEntity,                  //  낚시 할 때 물 속에 있는 물고기
    Subject_End,

    Monster         = 5000,
    Monster_End,

    //  마운트 
    Mount           = 6000,
        Riding,                 //  지상탈것
        Flying,                 //  공중탈것
        Surfing,                //  수면탈것
        Diving,                 //  수중탈것
        Gliding,                //  활공 
        Grapple,                //  갈고리 
    Mount_End,

    Pin             = 6500,
    UserProfile,
    Nameplate,
    Mission,
    // 능력치
    Stat            = 7000,
        UserLv,
        Exp,
        HP,
        Stamina,
    Stat_End,

    Mail            = 10000,
        MailNotice,         //  공지: 이벤트 소식, 구매성공, 획득성공
        MailSystem,         //  시스템 우편
        MailOperators,      //  운영자 우편
        MailUser,           //  유저간 우편
        MailTrade,          //  거래소 우편
        MailSpecialEvent,   //  특별 이벤트 우편
    Mail_End,

    Notice = 11000,
    System,
    Operators,
    Trade,

    Observer        = 12000,
        TrackedActor,       //  관찰대상 (User, Npc,...)        

    Scenario        = 13000,
        Condition,
        Quest,
        Trigger,
        Reward,
        Dialog,
    Scenario_End,

    TimedTask       = 20000,
    Manager,
    Scheduler,
    MatchProvider,

    MAXIMUM
    //  미션 완료타입
};

//	magic_enum MAXIUM (Base.h 에 전역설정 존재)
template <>
struct core::enum_range<EnumCategory>
{
	static constexpr int min = 0;
	static constexpr int max = static_cast<int>(EnumCategory::MAXIMUM);
	// (max - min) must be less than UINT16_MAX.
};


