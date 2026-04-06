#if SERVER_DEFINED
#pragma once
#endif

// ======================= EnumTier =======================
#if SERVER_DEFINED //cpp
enum class EnumTier : UInt32
#else //csharp
namespace REIW
{
    public enum EnumTier : uint
#endif
    {
        None = 0,
        Normal = 1,
        Rare = 2,
        SuperRare = 3,
        UltraRare = 4,
        Legendary = 5,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif


// ======================= EnumGender =======================
#if SERVER_DEFINED //cpp
enum class EnumGender : UInt32
#else //csharp
namespace REIW
{
    public enum EnumGender : uint
#endif
    {
        None = 0,
        All = 1,
        Male = 2,
        Female = 3,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif


// ======================= EnumCategorization =======================
#if SERVER_DEFINED //cpp
enum class EnumCategorization : UInt32
#else //csharp
namespace REIW
{
    public enum EnumCategorization : uint
#endif
    {
        None = 0,
        Equip = 1,
        Avatar = 2,
        Food = 3,
        Alchemy = 4,
        Tool = 5,
        Material = 6,
        Furniture = 7,
        Mount = 8,
        Pet = 9,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif


// ======================= EnumRace =======================
#if SERVER_DEFINED //cpp
enum class EnumRace : UInt32
#else //csharp
namespace REIW
{
    public enum EnumRace : uint
#endif
    {
        None = 0,
        All = 1,
        Cynox = 2,
        Lunetis = 3,
        Skinner = 4,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= ColorTier =======================
#if SERVER_DEFINED //cpp
enum class EnumColorTier : UInt32
#else //csharp
namespace REIW
{
    public enum EnumColorTier : uint
#endif
    {
        None = 0,
        Basic = 1,
        Palette = 2,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= EnumMissionTarget =======================
#if SERVER_DEFINED //cpp
enum class EnumMissionTarget : UInt32
#else //csharp
namespace REIW
{
    public enum EnumMissionTarget : uint
#endif
    {
        None = 0,
        Contains = 1,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= EnumSubjectBehaviorType =======================
#if SERVER_DEFINED //cpp
enum class EnumSubjectBehaviorType : UInt32
#else //csharp
namespace REIW
{
    public enum EnumSubjectBehaviorType : uint
#endif
    {
        None = 0,
        Marmot,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= EnumSubjectBehaviorState =======================
#if SERVER_DEFINED //cpp
enum class EnumSubjectBehaviorState : UInt32
#else //csharp
namespace REIW
{
    public enum EnumSubjectBehaviorState : uint
#endif
    {
        None = 0,
        Idle,
        Explore,
        Eat,
        Interfere,
        Fight,
        Escape,
        Sleep,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= EnumSubjectStat =======================
#if SERVER_DEFINED //cpp
enum class EnumSubjectStat : UInt32
#else //csharp
namespace REIW
{
    public enum EnumSubjectStat : uint
#endif
    {
        Energy = 0,
        Hunger,
        Satitation,
        Stamina,
        Aggression,
        Curiosity,
        Fear,
        SocialDrive,
        TemperatureComfort,
        ThreatLevel,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

// ======================= EnumParts =======================
#if SERVER_DEFINED //cpp
enum class EnumParts : UInt16
#else //csharp
namespace REIW
{
    public enum EnumParts : ushort
#endif
    {
        None = 0,
        Book = 1,
        Orb = 2,
        Toolbox = 3,
        Drone = 4,
        Feather = 5,
        Core = 6,
        Sickle = 7,
        Axe = 8,
        Pickaxe = 9,
        Spear = 10,
        Fishingrod = 11,
        Shovel = 12,
        Icepick = 13,
        Scissors = 14,
        Head = 15,
        Top = 16,
        Bottom = 17,
        Shoes = 18,
        Back = 19,
        Earring = 20,
        Face1 = 21,
        Face2 = 22,

        MAXIMUM,
#if SERVER_DEFINED //cpp
};
#else //csharp
    }
};
#endif

#if SERVER_DEFINED
//  magic_enum MAXIUM (Base.h 에 전역설정 존재)
template <>
struct core::enum_range<EnumTier>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumTier::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};

template <>
struct core::enum_range<EnumGender>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumGender::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};

template <>
struct core::enum_range<EnumRace>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumRace::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};

template <>
struct core::enum_range<EnumCategorization>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumCategorization::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};

template <>
struct core::enum_range<EnumMissionTarget>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumMissionTarget::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};

template <>
struct core::enum_range<EnumSubjectStat>
{
    static constexpr int min = 0;
    static constexpr int max = static_cast<int>(EnumSubjectStat::MAXIMUM);
    // (max - min) must be less than UINT16_MAX.
};
#endif
