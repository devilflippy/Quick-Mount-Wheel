// Parts that do not go together, second page of the wheel (struct Pair, regles.hpp). The game itself accepts any mix.
// Sources: which part needs which, from the Kerosene catalogue (MIT), and lengths measured on photos of every part.
inline constexpr Pair kPairs[] = {
    // Duke 556: the 7" barrel ends inside every handguard but the pistol one
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0xD4AFB193},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0xF83A78A8},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0x8A8D1D4B},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0xE5185264},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0x2910C2CC},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0x2F384F1F},
    {0x298D4E30, 0x0D9EE64F, 0x15CEBAD3, 0x4482F9B0},
    // Duke 556: 10.5" barrel, shorter than these handguards
    {0x298D4E30, 0x3BF0C2F2, 0x15CEBAD3, 0x8A8D1D4B},
    {0x298D4E30, 0x3BF0C2F2, 0x15CEBAD3, 0x2F384F1F},
    {0x298D4E30, 0x3BF0C2F2, 0x15CEBAD3, 0x4482F9B0},
    // Duke 556: 14.5" barrel, shorter than the long handguard
    {0x298D4E30, 0xEDA1A655, 0x15CEBAD3, 0x2F384F1F},
    // AdB FRA: the tactical handguard does not exist in the short length of the 10.5" barrel
    {0xD20C3144, 0xCE2CC1FE, 0x4469D777, 0x77A8AA12},
    // Vom Feuer VF-G1: the 7" barrel ends inside these handguards
    {0xA13BCF8E, 0xCBD9D028, 0xEFF157AB, 0xCFCD58D8},
    {0xA13BCF8E, 0xCBD9D028, 0xEFF157AB, 0xB4F613BD},
    // Vom Feuer VF-G1: the 11" muzzle is level with the end of the long handguard, nothing can be fitted to it
    {0xA13BCF8E, 0x9B083A9C, 0xEFF157AB, 0xB4F613BD},
    // Assault Rifle, story version: the 7" barrel ends inside these handguards
    {0xB371B958, 0xCBD9D028, 0xEFF157AB, 0xCFCD58D8},
    {0xB371B958, 0xCBD9D028, 0xEFF157AB, 0xB4F613BD},
    // Assault Rifle, story version: the 11" muzzle is level with the end of the long handguard, nothing can be fitted to it
    {0xB371B958, 0x9B083A9C, 0xEFF157AB, 0xB4F613BD},
    // Gorse 425: these stocks leave the hand nothing to hold without a pistol grip
    {0x73C0E6BD, 0xD3A5B7C4, 0x8DC06053, 0x00000000},
    // Gorse 425: the other stocks have their own grip
    {0x73C0E6BD, 0x9102221D, 0x8DC06053, 0xA657BDAF},
    {0x73C0E6BD, 0x9102221D, 0x8DC06053, 0x8AA88651},
    {0x73C0E6BD, 0xFD9C4B8E, 0x8DC06053, 0xA657BDAF},
    {0x73C0E6BD, 0xFD9C4B8E, 0x8DC06053, 0x8AA88651},
    // Moreland 850: these stocks leave the hand nothing to hold without a pistol grip
    {0xF238661C, 0x0FC49ED1, 0x8DC06053, 0x00000000},
    {0xF238661C, 0x533C104D, 0x8DC06053, 0x00000000},
    // Moreland 850: the other stocks have their own grip
    {0xF238661C, 0xFB6607A7, 0x8DC06053, 0xA657BDAF},
    {0xF238661C, 0xFB6607A7, 0x8DC06053, 0x8AA88651},
    {0xF238661C, 0xB2C3A5F2, 0x8DC06053, 0xA657BDAF},
    {0xF238661C, 0xB2C3A5F2, 0x8DC06053, 0x8AA88651},
    {0xF238661C, 0x9C827970, 0x8DC06053, 0xA657BDAF},
    {0xF238661C, 0x9C827970, 0x8DC06053, 0x8AA88651},
    {0xF238661C, 0xA5B75C47, 0x8DC06053, 0xA657BDAF},
    {0xF238661C, 0xA5B75C47, 0x8DC06053, 0x8AA88651},
    // Mediator: these stocks leave the hand nothing to hold without a pistol grip
    {0xE685E32F, 0x7C9FF641, 0x637963D4, 0x00000000},
    {0xE685E32F, 0x4F6A9BD7, 0x637963D4, 0x00000000},
    // Mediator: the other stocks have their own grip
    {0xE685E32F, 0x4894C49F, 0x637963D4, 0xB3EB9A47},
    {0xE685E32F, 0x4894C49F, 0x637963D4, 0x34D51C0C},
    // Boomer: these stocks leave the hand nothing to hold without a pistol grip
    {0x9A605B86, 0x65B51DE1, 0x43062157, 0x00000000},
    {0x9A605B86, 0x6EFC306F, 0x43062157, 0x00000000},
    // Boomer: the other stocks have their own grip
    {0x9A605B86, 0x9A68249D, 0x43062157, 0xC16D5888},
    {0x9A605B86, 0x9A68249D, 0x43062157, 0xE3951CCB},
    {0x9A605B86, 0x87A41DEA, 0x43062157, 0xC16D5888},
    {0x9A605B86, 0x87A41DEA, 0x43062157, 0xE3951CCB},
    // Moreland 850: the 10-round tube needs the long barrel
    {0xF238661C, 0x64C8511F, 0xC52DA6A6, 0xC470AE9D},
    // Wortham W-10: the long barrel takes no suppressor
    {0x241C85A2, 0xABE5BE21, 0xBDD96FBD, 0x8DF9C969},
    {0x241C85A2, 0xB6C0D3D7, 0xBDD96FBD, 0x8DF9C969},
    // Scorpio Nipper 38: the tactical slide is cut for an optic
    {0xA0F6D6A7, 0x42259A07, 0x72B78039, 0x00000000},
    // Schlamm DW-9: this foregrip reaches past the muzzle of every barrel but the 9" ones
    {0x42A2194A, 0x4194B149, 0x55F8E085, 0x644E96CB},
    {0x42A2194A, 0x4194B149, 0x55F8E085, 0x9745D31D},
};
